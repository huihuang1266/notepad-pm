#include "codeeditor.hpp"

#include <QFontDatabase>
#include <QFontMetricsF>
#include <QKeyEvent>
#include <QPainter>
#include <QRegularExpression>
#include <QScrollBar>
#include <QSet>
#include <QTextBlock>
#include <algorithm>
#include <QTextCursor>
#include <QTextOption>
#include <QWheelEvent>

#include "highlighter.hpp"

namespace nppm {

class LineNumberArea final : public QWidget {
public:
    explicit LineNumberArea(CodeEditor* editor)
        : QWidget(editor), m_editor(editor) {}

    QSize sizeHint() const override {
        return QSize(m_editor->lineNumberAreaWidth(), 0);
    }

protected:
    void paintEvent(QPaintEvent* event) override {
        m_editor->lineNumberAreaPaintEvent(event);
    }

private:
    CodeEditor* m_editor;
};

CodeEditor::CodeEditor(QWidget* parent)
    : QPlainTextEdit(parent),
      m_lineNumberArea(new LineNumberArea(this)),
      m_highlighter(new CodeHighlighter(document())) {

    QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    font.setPointSize(11);
    setFont(font);

    setLineWrapMode(QPlainTextEdit::NoWrap);
    setTabWidthChars(4, true);

    connect(this, &QPlainTextEdit::blockCountChanged, this, &CodeEditor::updateLineNumberAreaWidth);
    connect(this, &QPlainTextEdit::updateRequest, this, &CodeEditor::updateLineNumberArea);
    connect(this, &QPlainTextEdit::cursorPositionChanged, this, &CodeEditor::highlightCurrentLine);
    connect(document(), &QTextDocument::modificationChanged, this, [this](bool) {
        emit dirtyStateChanged(isTabDirty());
    });
    connect(verticalScrollBar(), &QScrollBar::valueChanged, this, [this](int val) {
        emit scrollChanged(val, true);
    });
    connect(horizontalScrollBar(), &QScrollBar::valueChanged, this, [this](int val) {
        emit scrollChanged(val, false);
    });

    updateLineNumberAreaWidth(0);
    highlightCurrentLine();
}

int CodeEditor::lineNumberAreaWidth() const {
    if (!m_showLineNumbers) return 0;
    int digits = 1;
    int maxLines = qMax(1, blockCount());
    while (maxLines >= 10) {
        maxLines /= 10;
        ++digits;
    }
    digits = qMax(digits, 3);
    const int space = 12 + fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits;
    return space;
}

void CodeEditor::updateLineNumberAreaWidth(int /*newBlockCount*/) {
    setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
    m_lineNumberArea->setVisible(m_showLineNumbers);
}

void CodeEditor::updateLineNumberArea(const QRect& rect, int dy) {
    if (!m_showLineNumbers) return;
    if (dy != 0) {
        m_lineNumberArea->scroll(0, dy);
    } else {
        m_lineNumberArea->update(0, rect.y(), m_lineNumberArea->width(), rect.height());
    }
    if (rect.contains(viewport()->rect())) {
        updateLineNumberAreaWidth(0);
    }
}

void CodeEditor::resizeEvent(QResizeEvent* event) {
    QPlainTextEdit::resizeEvent(event);
    const QRect cr = contentsRect();
    m_lineNumberArea->setGeometry(QRect(cr.left(), cr.top(), lineNumberAreaWidth(), cr.height()));
}

void CodeEditor::lineNumberAreaPaintEvent(QPaintEvent* event) {
    if (!m_showLineNumbers) return;
    QPainter painter(m_lineNumberArea);
    const QColor bg = m_darkMode ? QColor(0x25, 0x25, 0x26) : QColor(0xE4, 0xE4, 0xE4);
    const QColor border = m_darkMode ? QColor(0x3C, 0x3C, 0x3C) : QColor(0xC0, 0xC0, 0xC0);
    const QColor fg = m_darkMode ? QColor(0x85, 0x85, 0x85) : QColor(0x80, 0x80, 0x80);
    const QColor activeBg = m_darkMode ? QColor(0x33, 0x33, 0x33) : QColor(0xD2, 0xD2, 0xE6);
    const QColor activeFg = m_darkMode ? QColor(0xE0, 0xE0, 0xE0) : QColor(0x00, 0x00, 0x00);

    painter.fillRect(event->rect(), bg);

    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    int bottom = top + qRound(blockBoundingRect(block).height());
    const int currentBlock = textCursor().blockNumber();

    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible() && bottom >= event->rect().top()) {
            const bool isCurrent = (blockNumber == currentBlock);
            if (isCurrent) {
                painter.fillRect(0, top, m_lineNumberArea->width(), fontMetrics().height(), activeBg);
            }
            painter.setPen(isCurrent ? activeFg : fg);
            QFont f = painter.font();
            f.setBold(isCurrent);
            painter.setFont(f);
            painter.drawText(
                0, top, m_lineNumberArea->width() - 6, fontMetrics().height(),
                Qt::AlignRight | Qt::AlignVCenter, QString::number(blockNumber + 1)
            );
        }
        block = block.next();
        top = bottom;
        bottom = top + qRound(blockBoundingRect(block).height());
        ++blockNumber;
    }

    painter.setPen(border);
    painter.drawLine(m_lineNumberArea->width() - 1, event->rect().top(),
                     m_lineNumberArea->width() - 1, event->rect().bottom());
}

void CodeEditor::highlightCurrentLine() {
    QList<QTextEdit::ExtraSelection> extraSelections;

    // Diff comparison line highlights (drawn underneath current-line highlight)
    if (!m_diffLines.isEmpty()) {
        const QColor diffBg = m_darkMode ? m_diffDarkColor : m_diffLightColor;
        for (const int lineNum : m_diffLines) {
            const QTextBlock blk = document()->findBlockByNumber(lineNum);
            if (!blk.isValid()) continue;
            QTextEdit::ExtraSelection sel;
            sel.format.setBackground(diffBg);
            sel.format.setProperty(QTextFormat::FullWidthSelection, true);
            QTextCursor dc(blk);
            sel.cursor = dc;
            extraSelections.append(sel);
        }
    }

    if (!isReadOnly()) {
        QTextEdit::ExtraSelection selection;
        const QColor lineColor = m_darkMode ? QColor(0x2A, 0x2D, 0x2E) : QColor(0xE8, 0xE8, 0xFF);
        selection.format.setBackground(lineColor);
        selection.format.setProperty(QTextFormat::FullWidthSelection, true);
        selection.cursor = textCursor();
        selection.cursor.clearSelection();
        extraSelections.append(selection);
    }

    // Highlight matching brackets () [] {}
    const QTextCursor cursor = textCursor();
    const QString docText = document()->toPlainText();
    const int pos = cursor.position();

    auto matchBracket = [&](int index) {
        if (index < 0 || index >= docText.size()) return;
        const QChar ch = docText.at(index);
        QChar pair;
        int dir = 0;
        if (ch == QLatin1Char('(')) { pair = QLatin1Char(')'); dir = 1; }
        else if (ch == QLatin1Char('[')) { pair = QLatin1Char(']'); dir = 1; }
        else if (ch == QLatin1Char('{')) { pair = QLatin1Char('}'); dir = 1; }
        else if (ch == QLatin1Char(')')) { pair = QLatin1Char('('); dir = -1; }
        else if (ch == QLatin1Char(']')) { pair = QLatin1Char('['); dir = -1; }
        else if (ch == QLatin1Char('}')) { pair = QLatin1Char('{'); dir = -1; }
        else return;

        int depth = 1;
        int i = index + dir;
        const int limit = qMin<int>(docText.size(), index + 50000);
        const int minLimit = qMax(0, index - 50000);
        while (i >= minLimit && i < limit) {
            const QChar c = docText.at(i);
            if (c == ch) ++depth;
            else if (c == pair) --depth;
            if (depth == 0) {
                auto addHL = [&](int p) {
                    QTextEdit::ExtraSelection sel;
                    sel.format.setBackground(m_darkMode ? QColor(0x0D, 0x3A, 0x58) : QColor(0xFF, 0xFF, 0x80));
                    sel.format.setForeground(m_darkMode ? QColor(0xFF, 0xFF, 0xFF) : QColor(0xFF, 0x00, 0x00));
                    sel.format.setFontWeight(QFont::Bold);
                    QTextCursor c2(document());
                    c2.setPosition(p);
                    c2.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor);
                    sel.cursor = c2;
                    extraSelections.append(sel);
                };
                addHL(index);
                addHL(i);
                return;
            }
            i += dir;
        }
    };

    if (docText.size() < 200000) {
        matchBracket(pos);
        if (pos > 0) {
            const QChar prev = docText.at(pos - 1);
            if (prev == QLatin1Char(')') || prev == QLatin1Char(']') || prev == QLatin1Char('}')) {
                matchBracket(pos - 1);
            }
        }
    }

    setExtraSelections(extraSelections);
    if (m_showLineNumbers) {
        m_lineNumberArea->update();
    }
}

void CodeEditor::setEncoding(EncodingId enc, bool markSavedFlag) {
    m_encoding = enc;
    if (markSavedFlag) m_savedEncoding = enc;
    emit dirtyStateChanged(isTabDirty());
}

void CodeEditor::setEol(EolType eol, bool markSavedFlag) {
    m_eol = eol;
    if (markSavedFlag) m_savedEol = eol;
    emit dirtyStateChanged(isTabDirty());
}

void CodeEditor::setLanguageId(const QString& langId) {
    m_languageId = langId;
    m_highlighter->setLanguage(langId);
}

bool CodeEditor::isTabDirty() const {
    return document()->isModified() || m_encoding != m_savedEncoding || m_eol != m_savedEol;
}

void CodeEditor::markSaved() {
    m_savedEncoding = m_encoding;
    m_savedEol = m_eol;
    document()->setModified(false);
    emit dirtyStateChanged(false);
}

void CodeEditor::applyTheme(bool darkMode, int fontSize) {
    m_darkMode = darkMode;
    QFont f = font();
    f.setPointSize(qBound(7, fontSize, 32));
    setFont(f);
    setTabWidthChars(m_tabWidth, m_useSpaces);
    m_highlighter->setDarkMode(darkMode);
    highlightCurrentLine();
    updateLineNumberAreaWidth(0);
}

void CodeEditor::setShowLineNumbers(bool show) {
    m_showLineNumbers = show;
    updateLineNumberAreaWidth(0);
    update();
}

void CodeEditor::setShowWhitespace(bool show) {
    QTextOption opt = document()->defaultTextOption();
    QTextOption::Flags flags = opt.flags();
    if (show) {
        flags |= QTextOption::ShowTabsAndSpaces;
    } else {
        flags &= ~QTextOption::ShowTabsAndSpaces;
    }
    opt.setFlags(flags);
    document()->setDefaultTextOption(opt);
}

void CodeEditor::setTabWidthChars(int chars, bool useSpaces) {
    m_tabWidth = qBound(2, chars, 8);
    m_useSpaces = useSpaces;
    const QFontMetricsF fm(font());
    setTabStopDistance(fm.horizontalAdvance(QLatin1Char(' ')) * m_tabWidth);
}

void CodeEditor::setWordWrapEnabled(bool wrap) {
    setLineWrapMode(wrap ? QPlainTextEdit::WidgetWidth : QPlainTextEdit::NoWrap);
}

void CodeEditor::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Insert && event->modifiers() == Qt::NoModifier) {
        QPlainTextEdit::keyPressEvent(event);
        emit overwriteModeChanged(overwriteMode());
        return;
    }

    if (event->key() == Qt::Key_Tab && event->modifiers() == Qt::NoModifier && m_useSpaces) {
        insertPlainText(QString(m_tabWidth, QLatin1Char(' ')));
        return;
    }

    if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) &&
        event->modifiers() == Qt::NoModifier) {
        const QTextCursor cursor = textCursor();
        const QString line = cursor.block().text();
        QString indent;
        for (const QChar ch : line) {
            if (ch == QLatin1Char(' ') || ch == QLatin1Char('\t')) indent.append(ch);
            else break;
        }
        const QString trimmed = line.left(cursor.positionInBlock()).trimmed();
        if (trimmed.endsWith(QLatin1Char('{')) || trimmed.endsWith(QLatin1Char(':'))) {
            indent.append(m_useSpaces ? QString(m_tabWidth, QLatin1Char(' ')) : QStringLiteral("\t"));
        }
        QPlainTextEdit::keyPressEvent(event);
        insertPlainText(indent);
        return;
    }

    QPlainTextEdit::keyPressEvent(event);
}

void CodeEditor::wheelEvent(QWheelEvent* event) {
    if (event->modifiers() & Qt::ControlModifier) {
        const int delta = event->angleDelta().y() > 0 ? 1 : -1;
        emit zoomRequested(delta);
        event->accept();
        return;
    }
    QPlainTextEdit::wheelEvent(event);
}

EditorStats CodeEditor::stats() const {
    EditorStats s;
    const QTextCursor c = textCursor();
    s.line = c.blockNumber() + 1;
    s.col = c.positionInBlock() + 1;
    s.pos = c.position() + 1;
    s.lineCount = qMax(1, document()->blockCount());
    s.charLength = qMax(0, document()->characterCount() - 1);

    if (c.hasSelection()) {
        const int from = c.selectionStart();
        const int to = c.selectionEnd();
        s.selLength = to - from;
        const int startLine = document()->findBlock(from).blockNumber();
        const int endLine = document()->findBlock(to).blockNumber();
        s.selLines = endLine - startLine + 1;
    }
    return s;
}

void CodeEditor::goToLine(int lineNumber) {
    const int clamped = qBound(1, lineNumber, qMax(1, document()->blockCount()));
    const QTextBlock block = document()->findBlockByNumber(clamped - 1);
    QTextCursor c(block);
    setTextCursor(c);
    centerCursor();
    setFocus();
}

void CodeEditor::duplicateCurrentLine() {
    QTextCursor c = textCursor();
    const int col = c.positionInBlock();
    const QString text = c.block().text();
    c.beginEditBlock();
    c.movePosition(QTextCursor::EndOfBlock);
    c.insertText(QLatin1Char('\n') + text);
    c.movePosition(QTextCursor::StartOfBlock);
    c.movePosition(QTextCursor::Right, QTextCursor::MoveAnchor, col);
    c.endEditBlock();
    setTextCursor(c);
}

void CodeEditor::deleteCurrentLine() {
    QTextCursor c = textCursor();
    c.beginEditBlock();
    c.select(QTextCursor::LineUnderCursor);
    c.removeSelectedText();
    if (!c.atEnd()) {
        c.deleteChar();
    } else if (!c.atStart()) {
        c.deletePreviousChar();
    }
    c.endEditBlock();
    setTextCursor(c);
}

void CodeEditor::transformSelectionCase(bool upper) {
    QTextCursor c = textCursor();
    if (!c.hasSelection()) return;
    const int from = c.selectionStart();
    QString sel = c.selectedText();
    sel.replace(QChar::ParagraphSeparator, QLatin1Char('\n'));
    const QString converted = upper ? sel.toUpper() : sel.toLower();
    c.insertText(converted);
    c.setPosition(from);
    c.setPosition(from + static_cast<int>(converted.size()), QTextCursor::KeepAnchor);
    setTextCursor(c);
}

void CodeEditor::trimTrailingWhitespace() {
    QTextCursor c(document());
    c.beginEditBlock();
    static const QRegularExpression re(QStringLiteral("[ \\t]+$"));
    QTextBlock block = document()->begin();
    while (block.isValid()) {
        const QString text = block.text();
        const QRegularExpressionMatch m = re.match(text);
        if (m.hasMatch()) {
            c.setPosition(block.position() + static_cast<int>(m.capturedStart()));
            c.setPosition(block.position() + static_cast<int>(text.size()), QTextCursor::KeepAnchor);
            c.removeSelectedText();
        }
        block = block.next();
    }
    c.endEditBlock();
}

void CodeEditor::setDiffHighlightLines(const QSet<int>& lines, const QColor& lightColor, const QColor& darkColor) {
    m_diffLines = lines;
    m_diffLightColor = lightColor;
    m_diffDarkColor = darkColor;
    highlightCurrentLine();
}

void CodeEditor::sortLines(bool ascending) {
    QTextCursor c = textCursor();
    const bool hasSel = c.hasSelection();
    int startBlock = 0;
    int endBlock = document()->blockCount() - 1;
    if (hasSel) {
        startBlock = document()->findBlock(c.selectionStart()).blockNumber();
        endBlock = document()->findBlock(c.selectionEnd()).blockNumber();
    }
    if (endBlock <= startBlock) return;

    QStringList lines;
    for (int i = startBlock; i <= endBlock; ++i) {
        lines.append(document()->findBlockByNumber(i).text());
    }
    std::sort(lines.begin(), lines.end(), [ascending](const QString& a, const QString& b) {
        const int cmp = QString::compare(a, b, Qt::CaseInsensitive);
        return ascending ? (cmp < 0) : (cmp > 0);
    });

    const QTextBlock first = document()->findBlockByNumber(startBlock);
    const QTextBlock last = document()->findBlockByNumber(endBlock);
    c.beginEditBlock();
    c.setPosition(first.position());
    c.setPosition(last.position() + last.length() - 1, QTextCursor::KeepAnchor);
    c.insertText(lines.join(QLatin1Char('\n')));
    c.endEditBlock();
    setTextCursor(c);
}

void CodeEditor::removeDuplicateLines() {
    QTextCursor c = textCursor();
    const bool hasSel = c.hasSelection();
    int startBlock = 0;
    int endBlock = document()->blockCount() - 1;
    if (hasSel) {
        startBlock = document()->findBlock(c.selectionStart()).blockNumber();
        endBlock = document()->findBlock(c.selectionEnd()).blockNumber();
    }
    if (endBlock <= startBlock) return;

    QSet<QString> seen;
    QStringList unique;
    for (int i = startBlock; i <= endBlock; ++i) {
        const QString line = document()->findBlockByNumber(i).text();
        if (!seen.contains(line)) {
            seen.insert(line);
            unique.append(line);
        }
    }
    if (unique.size() == (endBlock - startBlock + 1)) return;

    const QTextBlock first = document()->findBlockByNumber(startBlock);
    const QTextBlock last = document()->findBlockByNumber(endBlock);
    c.beginEditBlock();
    c.setPosition(first.position());
    c.setPosition(last.position() + last.length() - 1, QTextCursor::KeepAnchor);
    c.insertText(unique.join(QLatin1Char('\n')));
    c.endEditBlock();
    setTextCursor(c);
}

void CodeEditor::clearDiffHighlights() {
    if (m_diffLines.isEmpty()) return;
    m_diffLines.clear();
    highlightCurrentLine();
}

} // namespace nppm
