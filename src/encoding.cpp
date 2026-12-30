#include "encoding.hpp"

#include <algorithm>
#include <QStringDecoder>
#include <QStringEncoder>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#ifdef NOTEPADPM_HAS_CORE5COMPAT
#include <QTextCodec>
#endif

namespace nppm {

namespace {

const QByteArray kUtf8Bom("\xEF\xBB\xBF", 3);
const QByteArray kUtf16LeBom("\xFF\xFE", 2);
const QByteArray kUtf16BeBom("\xFE\xFF", 2);

#ifdef Q_OS_WIN
UINT windowsCodePageFor(EncodingId id) {
    switch (id) {
    case EncodingId::Gbk:
        return 936;
    case EncodingId::Gb18030:
        return 54936;
    case EncodingId::Big5:
        return 950;
    case EncodingId::ShiftJis:
        return 932;
    case EncodingId::EucJp:
        return 20932;
    case EncodingId::EucKr:
        return 949;
    case EncodingId::Windows1252:
        return 1252;
    case EncodingId::Iso8859_1:
        return 28591;
    case EncodingId::Windows1251:
        return 1251;
    case EncodingId::Koi8R:
        return 20866;
    case EncodingId::Windows1250:
        return 1250;
    case EncodingId::Iso8859_2:
        return 28592;
    case EncodingId::Windows1253:
        return 1253;
    case EncodingId::Windows1254:
        return 1254;
    case EncodingId::Windows1255:
        return 1255;
    case EncodingId::Windows1256:
        return 1256;
    case EncodingId::Windows1257:
        return 1257;
    case EncodingId::Windows1258:
        return 1258;
    case EncodingId::Windows874:
        return 874;
    default:
        return 0;
    }
}

QString decodeWithWin32(const QByteArray& bytes, UINT cp) {
    if (bytes.isEmpty() || cp == 0) return {};
    const int needed = MultiByteToWideChar(cp, 0, bytes.constData(), static_cast<int>(bytes.size()), nullptr, 0);
    if (needed <= 0) return QString::fromLatin1(bytes);
    QString out(needed, Qt::Uninitialized);
    MultiByteToWideChar(cp, 0, bytes.constData(), static_cast<int>(bytes.size()),
                        reinterpret_cast<LPWSTR>(out.data()), needed);
    return out;
}

QByteArray encodeWithWin32(const QString& text, UINT cp) {
    if (text.isEmpty() || cp == 0) return {};
    const int needed = WideCharToMultiByte(cp, 0, reinterpret_cast<LPCWCH>(text.utf16()),
                                           static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    if (needed <= 0) return text.toUtf8();
    QByteArray out(needed, Qt::Uninitialized);
    WideCharToMultiByte(cp, 0, reinterpret_cast<LPCWCH>(text.utf16()),
                        static_cast<int>(text.size()), out.data(), needed, nullptr, nullptr);
    return out;
}
#endif

bool isValidUtf16Range(const QByteArray& bytes, bool littleEndian) {
    if (bytes.size() < 4 || (bytes.size() % 2) != 0) {
        return false;
    }
    int nullsEven = 0;
    int nullsOdd = 0;
    const qsizetype sampleLen = std::min<qsizetype>(bytes.size(), 4096);
    for (qsizetype i = 0; i + 1 < sampleLen; i += 2) {
        if (bytes[i] == '\0') ++nullsEven;
        if (bytes[i + 1] == '\0') ++nullsOdd;
    }
    const qsizetype pairs = sampleLen / 2;
    if (littleEndian) {
        return nullsOdd > pairs / 3 && nullsEven < pairs / 8;
    }
    return nullsEven > pairs / 3 && nullsOdd < pairs / 8;
}

} // namespace

const QVector<EncodingInfo>& supportedEncodings() {
    static const QVector<EncodingInfo> kList = {
        {EncodingId::Utf8, QStringLiteral("UTF-8"), QStringLiteral("UTF-8"), {}, "UTF-8", false},
        {EncodingId::Utf8Bom, QStringLiteral("UTF-8-BOM"), QStringLiteral("UTF-8-BOM"), {}, "UTF-8", true},
        {EncodingId::Utf16Be, QStringLiteral("UTF-16 BE BOM"), QStringLiteral("UTF-16 BE BOM"), {}, "UTF-16BE", true},
        {EncodingId::Utf16Le, QStringLiteral("UTF-16 LE BOM"), QStringLiteral("UTF-16 LE BOM"), {}, "UTF-16LE", true},

        // 中文
        {EncodingId::Gbk, QStringLiteral("GB2312 / GBK (简体中文)"), QStringLiteral("GB2312 / GBK"), QStringLiteral("中文"), "GBK", false},
        {EncodingId::Gb18030, QStringLiteral("GB18030 (中文扩展)"), QStringLiteral("GB18030"), QStringLiteral("中文"), "GB18030", false},
        {EncodingId::Big5, QStringLiteral("Big5 (繁体中文)"), QStringLiteral("Big5"), QStringLiteral("中文"), "Big5", false},

        // 日文
        {EncodingId::ShiftJis, QStringLiteral("Shift_JIS"), QStringLiteral("Shift_JIS"), QStringLiteral("日文"), "Shift_JIS", false},
        {EncodingId::EucJp, QStringLiteral("EUC-JP"), QStringLiteral("EUC-JP"), QStringLiteral("日文"), "EUC-JP", false},

        // 韩文
        {EncodingId::EucKr, QStringLiteral("EUC-KR (韩文)"), QStringLiteral("EUC-KR"), QStringLiteral("韩文"), "EUC-KR", false},

        // 西欧语系
        {EncodingId::Windows1252, QStringLiteral("Windows-1252 (ANSI)"), QStringLiteral("ANSI"), QStringLiteral("西欧语系"), "Windows-1252", false},
        {EncodingId::Iso8859_1, QStringLiteral("ISO-8859-1 (Latin-1)"), QStringLiteral("ISO-8859-1"), QStringLiteral("西欧语系"), "ISO-8859-1", false},

        // 西里尔文
        {EncodingId::Windows1251, QStringLiteral("Windows-1251"), QStringLiteral("Windows-1251"), QStringLiteral("西里尔文"), "Windows-1251", false},
        {EncodingId::Koi8R, QStringLiteral("KOI8-R"), QStringLiteral("KOI8-R"), QStringLiteral("西里尔文"), "KOI8-R", false},

        // 中欧语系
        {EncodingId::Windows1250, QStringLiteral("Windows-1250"), QStringLiteral("Windows-1250"), QStringLiteral("中欧语系"), "Windows-1250", false},
        {EncodingId::Iso8859_2, QStringLiteral("ISO-8859-2"), QStringLiteral("ISO-8859-2"), QStringLiteral("中欧语系"), "ISO-8859-2", false},

        // 其他常见区域编码
        {EncodingId::Windows1253, QStringLiteral("Windows-1253"), QStringLiteral("Windows-1253"), QStringLiteral("希腊文"), "Windows-1253", false},
        {EncodingId::Windows1254, QStringLiteral("Windows-1254"), QStringLiteral("Windows-1254"), QStringLiteral("土耳其语"), "Windows-1254", false},
        {EncodingId::Windows1255, QStringLiteral("Windows-1255"), QStringLiteral("Windows-1255"), QStringLiteral("希伯来文"), "Windows-1255", false},
        {EncodingId::Windows1256, QStringLiteral("Windows-1256"), QStringLiteral("Windows-1256"), QStringLiteral("阿拉伯文"), "Windows-1256", false},
        {EncodingId::Windows1257, QStringLiteral("Windows-1257"), QStringLiteral("Windows-1257"), QStringLiteral("波罗的语"), "Windows-1257", false},
        {EncodingId::Windows1258, QStringLiteral("Windows-1258"), QStringLiteral("Windows-1258"), QStringLiteral("越南文"), "Windows-1258", false},
        {EncodingId::Windows874, QStringLiteral("Windows-874"), QStringLiteral("Windows-874"), QStringLiteral("泰文"), "Windows-874", false},
    };
    return kList;
}

const EncodingInfo& encodingInfo(EncodingId id) {
    const auto& list = supportedEncodings();
    for (const auto& info : list) {
        if (info.id == id) return info;
    }
    return list.first();
}

QString eolLabel(EolType eol) {
    switch (eol) {
    case EolType::CRLF:
        return QStringLiteral("Windows (CR LF)");
    case EolType::LF:
        return QStringLiteral("Unix (LF)");
    case EolType::CR:
        return QStringLiteral("Macintosh (CR)");
    }
    return QStringLiteral("Unix (LF)");
}

bool isCodecAvailable(EncodingId id) {
    switch (id) {
    case EncodingId::Utf8:
    case EncodingId::Utf8Bom:
    case EncodingId::Utf16Le:
    case EncodingId::Utf16Be:
    case EncodingId::Iso8859_1:
        return true;
    default:
#ifdef Q_OS_WIN
        if (windowsCodePageFor(id) != 0) return true;
#endif
#ifdef NOTEPADPM_HAS_CORE5COMPAT
        return QTextCodec::codecForName(encodingInfo(id).codecName) != nullptr;
#else
        return false;
#endif
    }
}

bool isValidUtf8(const QByteArray& bytes) {
    const auto* data = reinterpret_cast<const unsigned char*>(bytes.constData());
    const bool truncated = bytes.size() > 1024 * 1024;
    const qsizetype len = std::min<qsizetype>(bytes.size(), 1024 * 1024);
    qsizetype i = 0;
    while (i < len) {
        const unsigned char b = data[i];
        if (b <= 0x7F) {
            ++i;
        } else if (b >= 0xC2 && b <= 0xDF) {
            if (i + 1 >= len) return truncated;
            if ((data[i + 1] & 0xC0) != 0x80) return false;
            i += 2;
        } else if (b >= 0xE0 && b <= 0xEF) {
            if (i + 2 >= len) return truncated;
            const unsigned char b1 = data[i + 1];
            const unsigned char b2 = data[i + 2];
            if ((b1 & 0xC0) != 0x80 || (b2 & 0xC0) != 0x80) return false;
            if (b == 0xE0 && b1 < 0xA0) return false;
            if (b == 0xED && b1 >= 0xA0) return false;
            i += 3;
        } else if (b >= 0xF0 && b <= 0xF4) {
            if (i + 3 >= len) return truncated;
            const unsigned char b1 = data[i + 1];
            const unsigned char b2 = data[i + 2];
            const unsigned char b3 = data[i + 3];
            if ((b1 & 0xC0) != 0x80 || (b2 & 0xC0) != 0x80 || (b3 & 0xC0) != 0x80) return false;
            if (b == 0xF0 && b1 < 0x90) return false;
            if (b == 0xF4 && b1 >= 0x90) return false;
            i += 4;
        } else {
            return false;
        }
    }
    return true;
}

bool isValidGbk(const QByteArray& bytes) {
    const auto* data = reinterpret_cast<const unsigned char*>(bytes.constData());
    const bool truncated = bytes.size() > 256 * 1024;
    const qsizetype len = std::min<qsizetype>(bytes.size(), 256 * 1024);
    qsizetype i = 0;
    qsizetype pairs = 0;
    while (i < len) {
        const unsigned char b = data[i];
        if (b <= 0x7F) {
            ++i;
        } else if (b >= 0x81 && b <= 0xFE) {
            // Only treat a dangling lead byte as invalid at true EOF, never at a sample-size cutoff!
            if (i + 1 >= len) return truncated && pairs > 0;
            const unsigned char b2 = data[i + 1];
            if ((b2 >= 0x40 && b2 <= 0x7E) || (b2 >= 0x80 && b2 <= 0xFE)) {
                ++pairs;
                i += 2;
            } else {
                return false;
            }
        } else {
            return false;
        }
    }
    return pairs > 0;
}

EncodingId detectEncoding(const QByteArray& bytes) {
    if (bytes.startsWith(kUtf8Bom)) return EncodingId::Utf8Bom;
    if (bytes.startsWith(kUtf16LeBom)) return EncodingId::Utf16Le;
    if (bytes.startsWith(kUtf16BeBom)) return EncodingId::Utf16Be;
    if (bytes.isEmpty()) return EncodingId::Utf8;

    if (isValidUtf16Range(bytes, true)) return EncodingId::Utf16Le;
    if (isValidUtf16Range(bytes, false)) return EncodingId::Utf16Be;
    if (isValidUtf8(bytes)) return EncodingId::Utf8;

    if (isCodecAvailable(EncodingId::Gbk) && isValidGbk(bytes)) return EncodingId::Gbk;
    if (isCodecAvailable(EncodingId::Windows1252)) return EncodingId::Windows1252;
    return EncodingId::Iso8859_1;
}

QString decodeBytes(const QByteArray& bytes, EncodingId encoding) {
    switch (encoding) {
    case EncodingId::Utf8:
        return QString::fromUtf8(bytes);
    case EncodingId::Utf8Bom: {
        const QByteArray slice = bytes.startsWith(kUtf8Bom) ? bytes.mid(3) : bytes;
        return QString::fromUtf8(slice);
    }
    case EncodingId::Utf16Le: {
        const QByteArray slice = bytes.startsWith(kUtf16LeBom) ? bytes.mid(2) : bytes;
        QStringDecoder decoder(QStringConverter::Utf16LE);
        return decoder(slice);
    }
    case EncodingId::Utf16Be: {
        const QByteArray slice = bytes.startsWith(kUtf16BeBom) ? bytes.mid(2) : bytes;
        QStringDecoder decoder(QStringConverter::Utf16BE);
        return decoder(slice);
    }
    case EncodingId::Iso8859_1:
        return QString::fromLatin1(bytes);
    default:
#ifdef Q_OS_WIN
        if (const UINT cp = windowsCodePageFor(encoding); cp != 0) {
            return decodeWithWin32(bytes, cp);
        }
#endif
#ifdef NOTEPADPM_HAS_CORE5COMPAT
        if (QTextCodec* codec = QTextCodec::codecForName(encodingInfo(encoding).codecName)) {
            return codec->toUnicode(bytes);
        }
#endif
        return QString::fromLatin1(bytes);
    }
}

QByteArray encodeString(const QString& text, EncodingId encoding) {
    switch (encoding) {
    case EncodingId::Utf8:
        return text.toUtf8();
    case EncodingId::Utf8Bom:
        return kUtf8Bom + text.toUtf8();
    case EncodingId::Utf16Le: {
        QStringEncoder encoder(QStringConverter::Utf16LE);
        const QByteArray encoded = encoder(text);
        return kUtf16LeBom + encoded;
    }
    case EncodingId::Utf16Be: {
        QStringEncoder encoder(QStringConverter::Utf16BE);
        const QByteArray encoded = encoder(text);
        return kUtf16BeBom + encoded;
    }
    case EncodingId::Iso8859_1:
        return text.toLatin1();
    default:
#ifdef Q_OS_WIN
        if (const UINT cp = windowsCodePageFor(encoding); cp != 0) {
            return encodeWithWin32(text, cp);
        }
#endif
#ifdef NOTEPADPM_HAS_CORE5COMPAT
        if (QTextCodec* codec = QTextCodec::codecForName(encodingInfo(encoding).codecName)) {
            return codec->fromUnicode(text);
        }
#endif
        return text.toUtf8();
    }
}

EolType detectEol(const QString& text) {
    qsizetype crlfCount = 0;
    qsizetype lfCount = 0;
    qsizetype crCount = 0;
    for (qsizetype i = 0; i < text.size(); ++i) {
        const QChar ch = text.at(i);
        if (ch == QLatin1Char('\r')) {
            if (i + 1 < text.size() && text.at(i + 1) == QLatin1Char('\n')) {
                ++crlfCount;
                ++i;
            } else {
                ++crCount;
            }
        } else if (ch == QLatin1Char('\n')) {
            ++lfCount;
        }
    }
    if (crlfCount == 0 && lfCount == 0 && crCount == 0) {
#ifdef Q_OS_WIN
        return EolType::CRLF;
#else
        return EolType::LF;
#endif
    }
    if (crlfCount >= lfCount && crlfCount >= crCount) return EolType::CRLF;
    if (lfCount >= crCount) return EolType::LF;
    return EolType::CR;
}

QString normalizeToLf(const QString& text) {
    QString out;
    out.reserve(text.size());
    for (qsizetype i = 0; i < text.size(); ++i) {
        const QChar ch = text.at(i);
        if (ch == QLatin1Char('\r')) {
            if (i + 1 < text.size() && text.at(i + 1) == QLatin1Char('\n')) {
                ++i;
            }
            out.append(QLatin1Char('\n'));
        } else {
            out.append(ch);
        }
    }
    return out;
}

QString applyEol(const QString& lfText, EolType eol) {
    if (eol == EolType::LF) return lfText;
    QString out = lfText;
    if (eol == EolType::CRLF) {
        out.replace(QLatin1Char('\n'), QStringLiteral("\r\n"));
    } else if (eol == EolType::CR) {
        out.replace(QLatin1Char('\n'), QLatin1Char('\r'));
    }
    return out;
}

} // namespace nppm
