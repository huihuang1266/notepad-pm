#pragma once

#include <QByteArray>
#include <QString>
#include <QVector>

namespace nppm {

enum class EncodingId {
    Utf8,
    Utf8Bom,
    Utf16Le,
    Utf16Be,
    Gbk,
    Gb18030,
    Big5,
    ShiftJis,
    Windows1252,
    Iso8859_1,
    // Extended regional character sets (appended to keep session.json compatibility)
    EucJp,
    EucKr,
    Windows1251,
    Koi8R,
    Windows1250,
    Iso8859_2,
    Windows1253,
    Windows1254,
    Windows1255,
    Windows1256,
    Windows1257,
    Windows1258,
    Windows874,
};

enum class EolType {
    CRLF,
    LF,
    CR,
};

struct EncodingInfo {
    EncodingId id;
    QString label;
    QString shortLabel;
    QString group; // Empty for top-level UTF/Unicode/ANSI entries
    const char* codecName;
    bool hasBom;
};

const QVector<EncodingInfo>& supportedEncodings();
const EncodingInfo& encodingInfo(EncodingId id);
QString eolLabel(EolType eol);

bool isValidUtf8(const QByteArray& bytes);
bool isValidGbk(const QByteArray& bytes);
EncodingId detectEncoding(const QByteArray& bytes);
QString decodeBytes(const QByteArray& bytes, EncodingId encoding);
QByteArray encodeString(const QString& text, EncodingId encoding);

EolType detectEol(const QString& text);
QString normalizeToLf(const QString& text);
QString applyEol(const QString& lfText, EolType eol);

bool isCodecAvailable(EncodingId id);

} // namespace nppm
