#include "languages.hpp"

#include <QFileInfo>

namespace nppm {

const QVector<LanguageSpec>& supportedLanguages() {
    static const QVector<LanguageSpec> kLangs = {
        {
            QStringLiteral("plaintext"), QStringLiteral("普通文本 (Plain Text)"),
            {QStringLiteral("txt"), QStringLiteral("log"), QStringLiteral("text")}, {},
            {}, {}, CommentStyle::None, false, false
        },
        {
            QStringLiteral("cpp"), QStringLiteral("C / C++"),
            {QStringLiteral("c"), QStringLiteral("h"), QStringLiteral("cpp"), QStringLiteral("cc"),
             QStringLiteral("cxx"), QStringLiteral("hpp"), QStringLiteral("hh"), QStringLiteral("hxx")},
            {},
            {QStringLiteral("alignas"), QStringLiteral("auto"), QStringLiteral("break"), QStringLiteral("case"),
             QStringLiteral("catch"), QStringLiteral("class"), QStringLiteral("const"), QStringLiteral("constexpr"),
             QStringLiteral("consteval"), QStringLiteral("continue"), QStringLiteral("default"), QStringLiteral("delete"),
             QStringLiteral("do"), QStringLiteral("else"), QStringLiteral("enum"), QStringLiteral("explicit"),
             QStringLiteral("extern"), QStringLiteral("false"), QStringLiteral("final"), QStringLiteral("for"),
             QStringLiteral("friend"), QStringLiteral("goto"), QStringLiteral("if"), QStringLiteral("inline"),
             QStringLiteral("mutable"), QStringLiteral("namespace"), QStringLiteral("new"), QStringLiteral("noexcept"),
             QStringLiteral("nullptr"), QStringLiteral("operator"), QStringLiteral("override"), QStringLiteral("private"),
             QStringLiteral("protected"), QStringLiteral("public"), QStringLiteral("return"), QStringLiteral("sizeof"),
             QStringLiteral("static"), QStringLiteral("static_cast"), QStringLiteral("dynamic_cast"), QStringLiteral("reinterpret_cast"),
             QStringLiteral("struct"), QStringLiteral("switch"), QStringLiteral("template"), QStringLiteral("this"),
             QStringLiteral("throw"), QStringLiteral("true"), QStringLiteral("try"), QStringLiteral("typedef"),
             QStringLiteral("typename"), QStringLiteral("union"), QStringLiteral("using"), QStringLiteral("virtual"),
             QStringLiteral("volatile"), QStringLiteral("while")},
            {QStringLiteral("void"), QStringLiteral("bool"), QStringLiteral("char"), QStringLiteral("short"),
             QStringLiteral("int"), QStringLiteral("long"), QStringLiteral("float"), QStringLiteral("double"),
             QStringLiteral("signed"), QStringLiteral("unsigned"), QStringLiteral("size_t"), QStringLiteral("int8_t"),
             QStringLiteral("int16_t"), QStringLiteral("int32_t"), QStringLiteral("int64_t"), QStringLiteral("uint8_t"),
             QStringLiteral("uint16_t"), QStringLiteral("uint32_t"), QStringLiteral("uint64_t"), QStringLiteral("QString"),
             QStringLiteral("QVector"), QStringLiteral("QList"), QStringLiteral("QMap"), QStringLiteral("QWidget"),
             QStringLiteral("QObject"), QStringLiteral("std")},
            CommentStyle::CStyle, true, false
        },
        {
            QStringLiteral("csharp"), QStringLiteral("C#"),
            {QStringLiteral("cs")}, {},
            {QStringLiteral("abstract"), QStringLiteral("async"), QStringLiteral("await"), QStringLiteral("base"),
             QStringLiteral("break"), QStringLiteral("case"), QStringLiteral("catch"), QStringLiteral("class"),
             QStringLiteral("const"), QStringLiteral("continue"), QStringLiteral("default"), QStringLiteral("else"),
             QStringLiteral("enum"), QStringLiteral("false"), QStringLiteral("finally"), QStringLiteral("for"),
             QStringLiteral("foreach"), QStringLiteral("if"), QStringLiteral("in"), QStringLiteral("interface"),
             QStringLiteral("internal"), QStringLiteral("namespace"), QStringLiteral("new"), QStringLiteral("null"),
             QStringLiteral("override"), QStringLiteral("private"), QStringLiteral("protected"), QStringLiteral("public"),
             QStringLiteral("readonly"), QStringLiteral("return"), QStringLiteral("static"), QStringLiteral("struct"),
             QStringLiteral("switch"), QStringLiteral("this"), QStringLiteral("throw"), QStringLiteral("true"),
             QStringLiteral("try"), QStringLiteral("using"), QStringLiteral("var"), QStringLiteral("virtual"),
             QStringLiteral("while")},
            {QStringLiteral("void"), QStringLiteral("bool"), QStringLiteral("byte"), QStringLiteral("char"),
             QStringLiteral("int"), QStringLiteral("long"), QStringLiteral("float"), QStringLiteral("double"),
             QStringLiteral("decimal"), QStringLiteral("string"), QStringLiteral("object")},
            CommentStyle::CStyle, true, false
        },
        {
            QStringLiteral("java"), QStringLiteral("Java"),
            {QStringLiteral("java")}, {},
            {QStringLiteral("abstract"), QStringLiteral("boolean"), QStringLiteral("break"), QStringLiteral("case"),
             QStringLiteral("catch"), QStringLiteral("class"), QStringLiteral("continue"), QStringLiteral("default"),
             QStringLiteral("do"), QStringLiteral("else"), QStringLiteral("enum"), QStringLiteral("extends"),
             QStringLiteral("false"), QStringLiteral("final"), QStringLiteral("finally"), QStringLiteral("for"),
             QStringLiteral("if"), QStringLiteral("implements"), QStringLiteral("import"), QStringLiteral("instanceof"),
             QStringLiteral("interface"), QStringLiteral("new"), QStringLiteral("null"), QStringLiteral("package"),
             QStringLiteral("private"), QStringLiteral("protected"), QStringLiteral("public"), QStringLiteral("return"),
             QStringLiteral("static"), QStringLiteral("super"), QStringLiteral("switch"), QStringLiteral("this"),
             QStringLiteral("throw"), QStringLiteral("throws"), QStringLiteral("true"), QStringLiteral("try"),
             QStringLiteral("while")},
            {QStringLiteral("void"), QStringLiteral("byte"), QStringLiteral("char"), QStringLiteral("short"),
             QStringLiteral("int"), QStringLiteral("long"), QStringLiteral("float"), QStringLiteral("double"),
             QStringLiteral("String"), QStringLiteral("Object"), QStringLiteral("List"), QStringLiteral("Map")},
            CommentStyle::CStyle, false, false
        },
        {
            QStringLiteral("javascript"), QStringLiteral("JavaScript / TypeScript"),
            {QStringLiteral("js"), QStringLiteral("mjs"), QStringLiteral("cjs"), QStringLiteral("jsx"),
             QStringLiteral("ts"), QStringLiteral("mts"), QStringLiteral("cts"), QStringLiteral("tsx")},
            {},
            {QStringLiteral("async"), QStringLiteral("await"), QStringLiteral("break"), QStringLiteral("case"),
             QStringLiteral("catch"), QStringLiteral("class"), QStringLiteral("const"), QStringLiteral("continue"),
             QStringLiteral("default"), QStringLiteral("delete"), QStringLiteral("do"), QStringLiteral("else"),
             QStringLiteral("enum"), QStringLiteral("export"), QStringLiteral("extends"), QStringLiteral("false"),
             QStringLiteral("finally"), QStringLiteral("for"), QStringLiteral("from"), QStringLiteral("function"),
             QStringLiteral("if"), QStringLiteral("implements"), QStringLiteral("import"), QStringLiteral("in"),
             QStringLiteral("instanceof"), QStringLiteral("interface"), QStringLiteral("let"), QStringLiteral("new"),
             QStringLiteral("null"), QStringLiteral("of"), QStringLiteral("private"), QStringLiteral("protected"),
             QStringLiteral("public"), QStringLiteral("readonly"), QStringLiteral("return"), QStringLiteral("static"),
             QStringLiteral("super"), QStringLiteral("switch"), QStringLiteral("this"), QStringLiteral("throw"),
             QStringLiteral("true"), QStringLiteral("try"), QStringLiteral("type"), QStringLiteral("typeof"),
             QStringLiteral("undefined"), QStringLiteral("var"), QStringLiteral("void"), QStringLiteral("while"),
             QStringLiteral("yield")},
            {QStringLiteral("string"), QStringLiteral("number"), QStringLiteral("boolean"), QStringLiteral("any"),
             QStringLiteral("unknown"), QStringLiteral("never"), QStringLiteral("Promise"), QStringLiteral("Array"),
             QStringLiteral("Record"), QStringLiteral("Map"), QStringLiteral("Set")},
            CommentStyle::CStyle, false, false
        },
        {
            QStringLiteral("python"), QStringLiteral("Python"),
            {QStringLiteral("py"), QStringLiteral("pyw"), QStringLiteral("pyi")}, {},
            {QStringLiteral("and"), QStringLiteral("as"), QStringLiteral("assert"), QStringLiteral("async"),
             QStringLiteral("await"), QStringLiteral("break"), QStringLiteral("class"), QStringLiteral("continue"),
             QStringLiteral("def"), QStringLiteral("del"), QStringLiteral("elif"), QStringLiteral("else"),
             QStringLiteral("except"), QStringLiteral("False"), QStringLiteral("finally"), QStringLiteral("for"),
             QStringLiteral("from"), QStringLiteral("global"), QStringLiteral("if"), QStringLiteral("import"),
             QStringLiteral("in"), QStringLiteral("is"), QStringLiteral("lambda"), QStringLiteral("None"),
             QStringLiteral("nonlocal"), QStringLiteral("not"), QStringLiteral("or"), QStringLiteral("pass"),
             QStringLiteral("raise"), QStringLiteral("return"), QStringLiteral("True"), QStringLiteral("try"),
             QStringLiteral("while"), QStringLiteral("with"), QStringLiteral("yield")},
            {QStringLiteral("int"), QStringLiteral("float"), QStringLiteral("str"), QStringLiteral("bool"),
             QStringLiteral("list"), QStringLiteral("dict"), QStringLiteral("tuple"), QStringLiteral("set"),
             QStringLiteral("bytes"), QStringLiteral("object"), QStringLiteral("self")},
            CommentStyle::Hash, false, false
        },
        {
            QStringLiteral("rust"), QStringLiteral("Rust"),
            {QStringLiteral("rs")}, {},
            {QStringLiteral("as"), QStringLiteral("async"), QStringLiteral("await"), QStringLiteral("break"),
             QStringLiteral("const"), QStringLiteral("continue"), QStringLiteral("crate"), QStringLiteral("else"),
             QStringLiteral("enum"), QStringLiteral("extern"), QStringLiteral("false"), QStringLiteral("fn"),
             QStringLiteral("for"), QStringLiteral("if"), QStringLiteral("impl"), QStringLiteral("in"),
             QStringLiteral("let"), QStringLiteral("loop"), QStringLiteral("match"), QStringLiteral("mod"),
             QStringLiteral("move"), QStringLiteral("mut"), QStringLiteral("pub"), QStringLiteral("ref"),
             QStringLiteral("return"), QStringLiteral("self"), QStringLiteral("Self"), QStringLiteral("static"),
             QStringLiteral("struct"), QStringLiteral("super"), QStringLiteral("trait"), QStringLiteral("true"),
             QStringLiteral("type"), QStringLiteral("unsafe"), QStringLiteral("use"), QStringLiteral("where"),
             QStringLiteral("while")},
            {QStringLiteral("bool"), QStringLiteral("char"), QStringLiteral("str"), QStringLiteral("String"),
             QStringLiteral("Vec"), QStringLiteral("Option"), QStringLiteral("Result"), QStringLiteral("i32"),
             QStringLiteral("i64"), QStringLiteral("u32"), QStringLiteral("u64"), QStringLiteral("usize"),
             QStringLiteral("f32"), QStringLiteral("f64")},
            CommentStyle::CStyle, false, false
        },
        {
            QStringLiteral("go"), QStringLiteral("Go"),
            {QStringLiteral("go")}, {},
            {QStringLiteral("break"), QStringLiteral("case"), QStringLiteral("chan"), QStringLiteral("const"),
             QStringLiteral("continue"), QStringLiteral("default"), QStringLiteral("defer"), QStringLiteral("else"),
             QStringLiteral("fallthrough"), QStringLiteral("false"), QStringLiteral("for"), QStringLiteral("func"),
             QStringLiteral("go"), QStringLiteral("goto"), QStringLiteral("if"), QStringLiteral("import"),
             QStringLiteral("interface"), QStringLiteral("map"), QStringLiteral("nil"), QStringLiteral("package"),
             QStringLiteral("range"), QStringLiteral("return"), QStringLiteral("select"), QStringLiteral("struct"),
             QStringLiteral("switch"), QStringLiteral("true"), QStringLiteral("type"), QStringLiteral("var")},
            {QStringLiteral("bool"), QStringLiteral("byte"), QStringLiteral("error"), QStringLiteral("int"),
             QStringLiteral("int32"), QStringLiteral("int64"), QStringLiteral("rune"), QStringLiteral("string"),
             QStringLiteral("uint"), QStringLiteral("float32"), QStringLiteral("float64")},
            CommentStyle::CStyle, false, false
        },
        {
            QStringLiteral("html"), QStringLiteral("HTML / XML"),
            {QStringLiteral("html"), QStringLiteral("htm"), QStringLiteral("xml"), QStringLiteral("svg"),
             QStringLiteral("xhtml"), QStringLiteral("qrc"), QStringLiteral("plist"), QStringLiteral("vue")},
            {},
            {}, {}, CommentStyle::Xml, false, true
        },
        {
            QStringLiteral("css"), QStringLiteral("CSS / SCSS"),
            {QStringLiteral("css"), QStringLiteral("scss"), QStringLiteral("less"), QStringLiteral("qss")},
            {},
            {QStringLiteral("important"), QStringLiteral("solid"), QStringLiteral("none"), QStringLiteral("auto"),
             QStringLiteral("flex"), QStringLiteral("grid"), QStringLiteral("block"), QStringLiteral("inline"),
             QStringLiteral("absolute"), QStringLiteral("relative"), QStringLiteral("fixed")},
            {}, CommentStyle::CStyle, false, false
        },
        {
            QStringLiteral("json"), QStringLiteral("JSON"),
            {QStringLiteral("json"), QStringLiteral("jsonc")}, {},
            {QStringLiteral("true"), QStringLiteral("false"), QStringLiteral("null")},
            {}, CommentStyle::CStyle, false, false
        },
        {
            QStringLiteral("markdown"), QStringLiteral("Markdown"),
            {QStringLiteral("md"), QStringLiteral("markdown")}, {},
            {}, {}, CommentStyle::None, false, false
        },
        {
            QStringLiteral("sql"), QStringLiteral("SQL"),
            {QStringLiteral("sql"), QStringLiteral("ddl"), QStringLiteral("dml")}, {},
            {QStringLiteral("SELECT"), QStringLiteral("FROM"), QStringLiteral("WHERE"), QStringLiteral("INSERT"),
             QStringLiteral("INTO"), QStringLiteral("VALUES"), QStringLiteral("UPDATE"), QStringLiteral("SET"),
             QStringLiteral("DELETE"), QStringLiteral("CREATE"), QStringLiteral("TABLE"), QStringLiteral("DROP"),
             QStringLiteral("ALTER"), QStringLiteral("JOIN"), QStringLiteral("INNER"), QStringLiteral("LEFT"),
             QStringLiteral("RIGHT"), QStringLiteral("ON"), QStringLiteral("GROUP"), QStringLiteral("BY"),
             QStringLiteral("ORDER"), QStringLiteral("ASC"), QStringLiteral("DESC"), QStringLiteral("LIMIT"),
             QStringLiteral("AND"), QStringLiteral("OR"), QStringLiteral("NOT"), QStringLiteral("NULL"),
             QStringLiteral("AS"), QStringLiteral("DISTINCT"), QStringLiteral("PRIMARY"), QStringLiteral("KEY"),
             QStringLiteral("select"), QStringLiteral("from"), QStringLiteral("where"), QStringLiteral("insert"),
             QStringLiteral("into"), QStringLiteral("values"), QStringLiteral("update"), QStringLiteral("set"),
             QStringLiteral("delete"), QStringLiteral("create"), QStringLiteral("table"), QStringLiteral("join"),
             QStringLiteral("order"), QStringLiteral("group"), QStringLiteral("by"), QStringLiteral("limit")},
            {QStringLiteral("INT"), QStringLiteral("INTEGER"), QStringLiteral("VARCHAR"), QStringLiteral("TEXT"),
             QStringLiteral("BOOLEAN"), QStringLiteral("FLOAT"), QStringLiteral("DOUBLE"), QStringLiteral("DATE"),
             QStringLiteral("DATETIME")},
            CommentStyle::Sql, false, false
        },
        {
            QStringLiteral("yaml"), QStringLiteral("YAML"),
            {QStringLiteral("yaml"), QStringLiteral("yml")}, {},
            {QStringLiteral("true"), QStringLiteral("false"), QStringLiteral("null"), QStringLiteral("yes"), QStringLiteral("no")},
            {}, CommentStyle::Hash, false, false
        },
        {
            QStringLiteral("cmake"), QStringLiteral("CMake"),
            {QStringLiteral("cmake")}, {QStringLiteral("CMakeLists.txt")},
            {QStringLiteral("cmake_minimum_required"), QStringLiteral("project"), QStringLiteral("add_executable"),
             QStringLiteral("add_library"), QStringLiteral("target_link_libraries"), QStringLiteral("target_include_directories"),
             QStringLiteral("find_package"), QStringLiteral("set"), QStringLiteral("if"), QStringLiteral("else"),
             QStringLiteral("elseif"), QStringLiteral("endif"), QStringLiteral("foreach"), QStringLiteral("endforeach"),
             QStringLiteral("install"), QStringLiteral("include"), QStringLiteral("configure_file"), QStringLiteral("message")},
            {}, CommentStyle::Hash, false, false
        },
        {
            QStringLiteral("shell"), QStringLiteral("Shell (Bash)"),
            {QStringLiteral("sh"), QStringLiteral("bash"), QStringLiteral("zsh")},
            {QStringLiteral(".bashrc"), QStringLiteral(".zshrc"), QStringLiteral(".profile")},
            {QStringLiteral("if"), QStringLiteral("then"), QStringLiteral("else"), QStringLiteral("elif"),
             QStringLiteral("fi"), QStringLiteral("for"), QStringLiteral("in"), QStringLiteral("do"),
             QStringLiteral("done"), QStringLiteral("while"), QStringLiteral("case"), QStringLiteral("esac"),
             QStringLiteral("function"), QStringLiteral("return"), QStringLiteral("export"), QStringLiteral("local"),
             QStringLiteral("echo"), QStringLiteral("exit")},
            {}, CommentStyle::Hash, false, false
        },
        {
            QStringLiteral("powershell"), QStringLiteral("PowerShell"),
            {QStringLiteral("ps1"), QStringLiteral("psm1"), QStringLiteral("psd1")}, {},
            {QStringLiteral("if"), QStringLiteral("else"), QStringLiteral("elseif"), QStringLiteral("foreach"),
             QStringLiteral("for"), QStringLiteral("while"), QStringLiteral("switch"), QStringLiteral("function"),
             QStringLiteral("param"), QStringLiteral("return"), QStringLiteral("try"), QStringLiteral("catch"),
             QStringLiteral("finally"), QStringLiteral("true"), QStringLiteral("false")},
            {}, CommentStyle::Hash, false, false
        },
        {
            QStringLiteral("ini"), QStringLiteral("INI / Config"),
            {QStringLiteral("ini"), QStringLiteral("cfg"), QStringLiteral("conf"), QStringLiteral("toml"),
             QStringLiteral("properties"), QStringLiteral("env")},
            {QStringLiteral(".gitignore"), QStringLiteral(".editorconfig"), QStringLiteral(".env")},
            {QStringLiteral("true"), QStringLiteral("false")},
            {}, CommentStyle::Ini, false, false
        },
    };
    return kLangs;
}

const LanguageSpec& findLanguage(const QString& id) {
    const auto& list = supportedLanguages();
    for (const auto& lang : list) {
        if (lang.id == id) return lang;
    }
    return list.first();
}

QString detectLanguageId(const QString& fileName) {
    const QFileInfo fi(fileName);
    const QString base = fi.fileName();
    const QString ext = fi.suffix().toLower();

    const auto& list = supportedLanguages();
    for (const auto& lang : list) {
        for (const auto& exact : lang.exactNames) {
            if (base.compare(exact, Qt::CaseInsensitive) == 0) {
                return lang.id;
            }
        }
    }
    if (!ext.isEmpty()) {
        for (const auto& lang : list) {
            if (lang.extensions.contains(ext)) {
                return lang.id;
            }
        }
    }
    return QStringLiteral("plaintext");
}

} // namespace nppm
