#include "highlighter.hpp"

#include <QColor>
#include <QFont>

namespace nppm {

CodeHighlighter::CodeHighlighter(QTextDocument* parent)
    : QSyntaxHighlighter(parent) {
    rebuildRules();
}

void CodeHighlighter::setLanguage(const QString& languageId) {
    if (m_languageId == languageId) return;
    m_languageId = languageId;
    rebuildRules();
    rehighlight();
}

void CodeHighlighter::setDarkMode(bool dark) {
    if (m_darkMode == dark) return;
    m_darkMode = dark;
    rebuildRules();
    rehighlight();
}

void CodeHighlighter::rebuildRules() {
    m_rules.clear();
    m_blockCommentStart = QRegularExpression();
    m_blockCommentEnd = QRegularExpression();

    const LanguageSpec& spec = findLanguage(m_languageId);
    m_commentStyle = spec.commentStyle;

    // Classic Notepad++ Light vs Dark palette
    const QColor kwColor = m_darkMode ? QColor(0x56, 0x9C, 0xD6) : QColor(0x00, 0x00, 0xFF);
    const QColor typeColor = m_darkMode ? QColor(0x4E, 0xC9, 0xB0) : QColor(0x00, 0x80, 0xC0);
    const QColor numColor = m_darkMode ? QColor(0xB5, 0xCE, 0xA8) : QColor(0xFF, 0x80, 0x00);
    const QColor strColor = m_darkMode ? QColor(0xCE, 0x91, 0x78) : QColor(0x80, 0x80, 0x80);
    const QColor cmtColor = m_darkMode ? QColor(0x6A, 0x99, 0x55) : QColor(0x00, 0x80, 0x00);
    const QColor preColor = m_darkMode ? QColor(0xC5, 0x86, 0xC0) : QColor(0x80, 0x40, 0x00);
    const QColor fnColor = m_darkMode ? QColor(0xDC, 0xDC, 0xAA) : QColor(0x00, 0x00, 0x80);
    const QColor attrColor = m_darkMode ? QColor(0x9C, 0xDC, 0xFE) : QColor(0xFF, 0x00, 0x00);

    QTextCharFormat kwFmt;
    kwFmt.setForeground(kwColor);
    kwFmt.setFontWeight(QFont::Bold);

    QTextCharFormat typeFmt;
    typeFmt.setForeground(typeColor);
    typeFmt.setFontWeight(QFont::Bold);

    QTextCharFormat numFmt;
    numFmt.setForeground(numColor);

    QTextCharFormat strFmt;
    strFmt.setForeground(strColor);

    QTextCharFormat preFmt;
    preFmt.setForeground(preColor);

    QTextCharFormat fnFmt;
    fnFmt.setForeground(fnColor);

    QTextCharFormat attrFmt;
    attrFmt.setForeground(attrColor);

    m_commentFmt = QTextCharFormat();
    m_commentFmt.setForeground(cmtColor);
    m_commentFmt.setFontItalic(true);

    if (m_languageId == QStringLiteral("plaintext")) {
        return;
    }

    if (m_languageId == QStringLiteral("markdown")) {
        QTextCharFormat hFmt = kwFmt;
        m_rules.append({QRegularExpression(QStringLiteral("^#{1,6}\\s+.*$")), hFmt});
        m_rules.append({QRegularExpression(QStringLiteral("`[^`]+`")), preFmt});
        QTextCharFormat boldFmt;
        boldFmt.setFontWeight(QFont::Bold);
        m_rules.append({QRegularExpression(QStringLiteral("\\*\\*[^*]+\\*\\*")), boldFmt});
        QTextCharFormat italicFmt;
        italicFmt.setFontItalic(true);
        m_rules.append({QRegularExpression(QStringLiteral("(?<!\\*)\\*[^*\\n]+\\*(?!\\*)")), italicFmt});
        m_rules.append({QRegularExpression(QStringLiteral("\\[[^\\]]+\\]\\([^)]+\\)")), typeFmt});
        m_rules.append({QRegularExpression(QStringLiteral("^>.*$")), m_commentFmt});
        return;
    }

    // Keywords
    if (!spec.keywords.isEmpty()) {
        for (const QString& kw : spec.keywords) {
            m_rules.append({QRegularExpression(QStringLiteral("\\b%1\\b").arg(QRegularExpression::escape(kw))), kwFmt});
        }
    }

    // Types
    if (!spec.types.isEmpty()) {
        for (const QString& tp : spec.types) {
            m_rules.append({QRegularExpression(QStringLiteral("\\b%1\\b").arg(QRegularExpression::escape(tp))), typeFmt});
        }
    }

    // Functions
    if (!spec.hasTags && m_languageId != QStringLiteral("ini") && m_languageId != QStringLiteral("yaml") &&
        m_languageId != QStringLiteral("json")) {
        m_rules.append({QRegularExpression(QStringLiteral("\\b[A-Za-z_][A-Za-z0-9_]*(?=\\s*\\()")), fnFmt});
    }

    // Numbers
    m_rules.append({QRegularExpression(QStringLiteral("\\b0[xX][0-9a-fA-F]+\\b|\\b\\d+(?:\\.\\d+)?(?:[eE][+-]?\\d+)?\\b")), numFmt});

    // HTML/XML tags
    if (spec.hasTags) {
        m_rules.append({QRegularExpression(QStringLiteral("</?[A-Za-z][A-Za-z0-9_:-]*|/?>")), kwFmt});
        m_rules.append({QRegularExpression(QStringLiteral("\\b[A-Za-z_:][A-Za-z0-9_.:-]*(?=\\s*=)")), attrFmt});
    }

    // INI sections
    if (m_languageId == QStringLiteral("ini")) {
        m_rules.append({QRegularExpression(QStringLiteral("^\\s*\\[[^\\]]+\\]")), kwFmt});
        m_rules.append({QRegularExpression(QStringLiteral("^\\s*[A-Za-z0-9_.-]+(?=\\s*=)")), attrFmt});
    }

    // Preprocessor
    if (spec.hasPreprocessor) {
        m_rules.append({QRegularExpression(QStringLiteral("^\\s*#\\s*[A-Za-z_]+.*$")), preFmt});
    }

    // Strings (double, single, backtick)
    m_rules.append({QRegularExpression(QStringLiteral("\"(?:\\\\.|[^\"\\\\])*\"")), strFmt});
    m_rules.append({QRegularExpression(QStringLiteral("'(?:\\\\.|[^'\\\\])*'")), strFmt});
    if (m_languageId == QStringLiteral("javascript")) {
        m_rules.append({QRegularExpression(QStringLiteral("`(?:\\\\.|[^`\\\\])*`")), strFmt});
    }

    // Single-line and block comments
    switch (m_commentStyle) {
    case CommentStyle::CStyle:
        m_rules.append({QRegularExpression(QStringLiteral("//[^\\n]*")), m_commentFmt});
        m_blockCommentStart = QRegularExpression(QStringLiteral("/\\*"));
        m_blockCommentEnd = QRegularExpression(QStringLiteral("\\*/"));
        break;
    case CommentStyle::Hash:
        m_rules.append({QRegularExpression(QStringLiteral("#[^\\n]*")), m_commentFmt});
        break;
    case CommentStyle::Sql:
        m_rules.append({QRegularExpression(QStringLiteral("--[^\\n]*")), m_commentFmt});
        m_blockCommentStart = QRegularExpression(QStringLiteral("/\\*"));
        m_blockCommentEnd = QRegularExpression(QStringLiteral("\\*/"));
        break;
    case CommentStyle::Xml:
        m_blockCommentStart = QRegularExpression(QStringLiteral("<!--"));
        m_blockCommentEnd = QRegularExpression(QStringLiteral("-->"));
        break;
    case CommentStyle::Ini:
        m_rules.append({QRegularExpression(QStringLiteral("^\\s*[;#][^\\n]*")), m_commentFmt});
        break;
    case CommentStyle::None:
        break;
    }
}

void CodeHighlighter::highlightBlock(const QString& text) {
    for (const Rule& rule : m_rules) {
        QRegularExpressionMatchIterator it = rule.pattern.globalMatch(text);
        while (it.hasNext()) {
            const QRegularExpressionMatch m = it.next();
            setFormat(static_cast<int>(m.capturedStart()), static_cast<int>(m.capturedLength()), rule.format);
        }
    }

    if (!m_blockCommentStart.pattern().isEmpty()) {
        setCurrentBlockState(0);
        qsizetype startIndex = 0;
        if (previousBlockState() != 1) {
            startIndex = text.indexOf(m_blockCommentStart);
        }

        while (startIndex >= 0) {
            const QRegularExpressionMatch endMatch = m_blockCommentEnd.match(text, startIndex + 2);
            const qsizetype endIndex = endMatch.hasMatch() ? endMatch.capturedStart() : -1;
            qsizetype commentLen = 0;
            if (endIndex == -1) {
                setCurrentBlockState(1);
                commentLen = text.size() - startIndex;
            } else {
                commentLen = endIndex - startIndex + endMatch.capturedLength();
            }
            setFormat(static_cast<int>(startIndex), static_cast<int>(commentLen), m_commentFmt);
            startIndex = text.indexOf(m_blockCommentStart, startIndex + commentLen);
        }
    }
}

} // namespace nppm
