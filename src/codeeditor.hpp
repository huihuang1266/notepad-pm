#pragma once

#include <QColor>
#include <QPlainTextEdit>
#include <QSet>
#include <QString>

#include "encoding.hpp"

class QPaintEvent;
class QResizeEvent;
class QKeyEvent;
class QWheelEvent;

namespace nppm {

class CodeHighlighter;

struct EditorStats {
    int line = 1;
    int col = 1;
    int pos = 1;
    int selLength = 0;
    int selLines = 0;
    int lineCount = 1;
    int charLength = 0;
};

class CodeEditor : public QPlainTextEdit {
    Q_OBJECT

public:
    explicit CodeEditor(QWidget* parent = nullptr);

    void lineNumberAreaPaintEvent(QPaintEvent* event);
    int lineNumberAreaWidth() const;

    // Document metadata
    QString filePath() const { return m_filePath; }
    void setFilePath(const QString& path) { m_filePath = path; }

    QString displayTitle() const { return m_displayTitle; }
    void setDisplayTitle(const QString& title) { m_displayTitle = title; }

    EncodingId encoding() const { return m_encoding; }
    EncodingId savedEncoding() const { return m_savedEncoding; }
    void setEncoding(EncodingId enc, bool markSaved = false);

    EolType eol() const { return m_eol; }
    EolType savedEol() const { return m_savedEol; }
    void setEol(EolType eol, bool markSaved = false);

    QString languageId() const { return m_languageId; }
    void setLanguageId(const QString& langId);

    bool isPinned() const { return m_pinned; }
    void setPinned(bool pinned) { m_pinned = pinned; }

    QColor tabColor() const { return m_tabColor; }
    void setTabColor(const QColor& color) { m_tabColor = color; }

    bool isTabDirty() const;
    void markSaved();

    // Appearance & behavior
    void applyTheme(bool darkMode, int fontSize);
    void setShowLineNumbers(bool show);
    void setShowWhitespace(bool show);
    void setTabWidthChars(int chars, bool useSpaces);
    void setWordWrapEnabled(bool wrap);

    // Editing helpers
    EditorStats stats() const;
    void goToLine(int lineNumber);
    void duplicateCurrentLine();
    void deleteCurrentLine();
    void transformSelectionCase(bool upper);
    void trimTrailingWhitespace();
    void sortLines(bool ascending);
    void removeDuplicateLines();
    void setDiffHighlightLines(const QSet<int>& lines, const QColor& lightColor, const QColor& darkColor);
    void clearDiffHighlights();

signals:
    void dirtyStateChanged(bool dirty);
    void zoomRequested(int delta);
    void scrollChanged(int value, bool vertical);
    void overwriteModeChanged(bool overwrite);

protected:
    void resizeEvent(QResizeEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private slots:
    void updateLineNumberAreaWidth(int newBlockCount);
    void highlightCurrentLine();
    void updateLineNumberArea(const QRect& rect, int dy);

private:
    QWidget* m_lineNumberArea = nullptr;
    CodeHighlighter* m_highlighter = nullptr;

    QString m_filePath;
    QString m_displayTitle;
    EncodingId m_encoding = EncodingId::Utf8;
    EncodingId m_savedEncoding = EncodingId::Utf8;
#ifdef Q_OS_WIN
    EolType m_eol = EolType::CRLF;
    EolType m_savedEol = EolType::CRLF;
#else
    EolType m_eol = EolType::LF;
    EolType m_savedEol = EolType::LF;
#endif
    QString m_languageId = QStringLiteral("plaintext");

    bool m_darkMode = false;
    bool m_showLineNumbers = true;
    int m_tabWidth = 4;
    bool m_useSpaces = true;
    bool m_pinned = false;
    QColor m_tabColor;
    QSet<int> m_diffLines;
    QColor m_diffLightColor;
    QColor m_diffDarkColor;
};

} // namespace nppm
