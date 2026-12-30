#pragma once

#include <QRegularExpression>
#include <QSyntaxHighlighter>
#include <QTextCharFormat>
#include <QVector>

#include "languages.hpp"

namespace nppm {

class CodeHighlighter : public QSyntaxHighlighter {
    Q_OBJECT

public:
    explicit CodeHighlighter(QTextDocument* parent = nullptr);

    void setLanguage(const QString& languageId);
    void setDarkMode(bool dark);

protected:
    void highlightBlock(const QString& text) override;

private:
    struct Rule {
        QRegularExpression pattern;
        QTextCharFormat format;
    };

    void rebuildRules();

    QString m_languageId = QStringLiteral("plaintext");
    bool m_darkMode = false;
    CommentStyle m_commentStyle = CommentStyle::None;
    QVector<Rule> m_rules;

    QTextCharFormat m_commentFmt;
    QRegularExpression m_blockCommentStart;
    QRegularExpression m_blockCommentEnd;
};

} // namespace nppm
