#include <QApplication>
#include <QCommandLineParser>
#include <QFileInfo>

#include "mainwindow.hpp"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("notepad+-"));
    app.setOrganizationName(QStringLiteral("notepad+-"));
    app.setApplicationDisplayName(QStringLiteral("notepad+-"));
    app.setApplicationVersion(QStringLiteral("0.2.1"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("notepad+-: Cross-platform native C++ text editor"));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument(QStringLiteral("files"), QStringLiteral("Files to open."), QStringLiteral("[files...]"));
    parser.process(app);

    QStringList initialFiles;
    for (const QString& arg : parser.positionalArguments()) {
        const QFileInfo fi(arg);
        if (fi.exists() && fi.isFile()) {
            initialFiles.append(fi.absoluteFilePath());
        }
    }

    nppm::MainWindow win(initialFiles);
    win.show();
    return app.exec();
}
