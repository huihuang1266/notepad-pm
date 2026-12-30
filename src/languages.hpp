#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

namespace nppm {

enum class CommentStyle {
    None,
    CStyle,    // // and /* */
    Hash,      // #
    Sql,       // -- and /* */
    Xml,       // <!-- -->
    Ini,       // ; and #
};

struct LanguageSpec {
    QString id;
    QString label;
    QStringList extensions;
    QStringList exactNames;
    QStringList keywords;
    QStringList types;
    CommentStyle commentStyle = CommentStyle::None;
    bool hasPreprocessor = false;
    bool hasTags = false;
};

const QVector<LanguageSpec>& supportedLanguages();
const LanguageSpec& findLanguage(const QString& id);
QString detectLanguageId(const QString& fileName);

} // namespace nppm
