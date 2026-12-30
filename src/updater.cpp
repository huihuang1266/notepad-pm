#include "updater.hpp"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProgressDialog>
#include <QPushButton>
#include <QStandardPaths>
#include <QTextBrowser>
#include <QUrl>
#include <QVBoxLayout>

namespace nppm {

namespace {

const char* kLatestReleaseApi = "https://api.github.com/repos/huihuang1266/notepad-pm/releases/latest";
const char* kReleasesPageUrl = "https://github.com/huihuang1266/notepad-pm/releases";

QString normalizeVersion(QString v) {
    v = v.trimmed();
    if (v.startsWith(QLatin1Char('v'), Qt::CaseInsensitive)) {
        v.remove(0, 1);
    }
    const qsizetype dash = v.indexOf(QLatin1Char('-'));
    if (dash >= 0) v = v.left(dash);
    return v;
}

QVector<int> parseVersionParts(const QString& raw) {
    QVector<int> parts;
    const QString norm = normalizeVersion(raw);
    for (const QString& seg : norm.split(QLatin1Char('.'), Qt::SkipEmptyParts)) {
        bool ok = false;
        const int n = seg.toInt(&ok);
        parts.append(ok ? n : 0);
    }
    return parts;
}

bool assetMatchesCurrentPlatform(const QString& name) {
    const QString lower = name.toLower();
#if defined(Q_OS_WIN)
    return lower.endsWith(QStringLiteral(".exe"));
#elif defined(Q_OS_MACOS)
    return lower.endsWith(QStringLiteral(".dmg"));
#else
    return lower.endsWith(QStringLiteral(".deb"));
#endif
}

} // namespace

Updater::Updater(QWidget* parentWidget, QObject* parent)
    : QObject(parent),
      m_parentWidget(parentWidget),
      m_nam(new QNetworkAccessManager(this)) {}

bool Updater::isNewerVersion(const QString& candidate, const QString& current) {
    const QVector<int> cParts = parseVersionParts(candidate);
    const QVector<int> curParts = parseVersionParts(current);
    const qsizetype maxLen = qMax(cParts.size(), curParts.size());
    for (qsizetype i = 0; i < maxLen; ++i) {
        const int cv = (i < cParts.size()) ? cParts.at(i) : 0;
        const int kv = (i < curParts.size()) ? curParts.at(i) : 0;
        if (cv != kv) return cv > kv;
    }
    return false;
}

void Updater::checkForUpdates(bool silent) {
    if (m_checking) return;
    m_checking = true;

    QNetworkRequest req(QUrl(QString::fromLatin1(kLatestReleaseApi)));
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    req.setRawHeader("Accept", "application/vnd.github+json");
    req.setRawHeader("User-Agent", ("notepad-pm/" + QCoreApplication::applicationVersion()).toUtf8());
    req.setTransferTimeout(12000);

    QNetworkReply* reply = m_nam->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, silent]() {
        handleReleaseReply(reply, silent);
    });
}

void Updater::handleReleaseReply(QNetworkReply* reply, bool silent) {
    m_checking = false;
    reply->deleteLater();

    const int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (reply->error() != QNetworkReply::NoError) {
        if (!silent) {
            if (statusCode == 404) {
                QMessageBox::information(
                    m_parentWidget,
                    QStringLiteral("检查更新"),
                    QStringLiteral("当前版本为 v%1，GitHub Releases 上暂时还没有发布正式版本。").arg(QCoreApplication::applicationVersion())
                );
            } else {
                const auto btn = QMessageBox::warning(
                    m_parentWidget,
                    QStringLiteral("检查更新失败"),
                    QStringLiteral("无法连接到 GitHub 检查更新：\n%1\n\n是否打开 Release 页面手动查看？").arg(reply->errorString()),
                    QMessageBox::Yes | QMessageBox::No,
                    QMessageBox::No
                );
                if (btn == QMessageBox::Yes) {
                    QDesktopServices::openUrl(QUrl(QString::fromLatin1(kReleasesPageUrl)));
                }
            }
        }
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
    if (!doc.isObject()) {
        if (!silent) {
            QMessageBox::warning(m_parentWidget, QStringLiteral("检查更新失败"), QStringLiteral("服务器返回的数据格式无效。"));
        }
        return;
    }

    const QJsonObject obj = doc.object();
    UpdateInfo info;
    info.latestVersion = normalizeVersion(obj.value(QStringLiteral("tag_name")).toString());
    info.releaseUrl = obj.value(QStringLiteral("html_url")).toString();
    if (info.releaseUrl.isEmpty()) info.releaseUrl = QString::fromLatin1(kReleasesPageUrl);
    info.releaseNotes = obj.value(QStringLiteral("body")).toString();

    const QJsonArray assets = obj.value(QStringLiteral("assets")).toArray();
    for (const QJsonValue& val : assets) {
        const QJsonObject a = val.toObject();
        const QString name = a.value(QStringLiteral("name")).toString();
        if (assetMatchesCurrentPlatform(name)) {
            info.assetName = name;
            info.assetDownloadUrl = a.value(QStringLiteral("browser_download_url")).toString();
            info.assetSize = a.value(QStringLiteral("size")).toInteger();
            break;
        }
    }

    const QString currentVersion = QCoreApplication::applicationVersion();
    if (!isNewerVersion(info.latestVersion, currentVersion)) {
        if (!silent) {
            QMessageBox::information(
                m_parentWidget,
                QStringLiteral("检查更新"),
                QStringLiteral("当前已是最新版本（v%1）！").arg(currentVersion)
            );
        }
        return;
    }

    promptAndDownload(info);
}

void Updater::promptAndDownload(const UpdateInfo& info) {
    QDialog dlg(m_parentWidget);
    dlg.setWindowTitle(QStringLiteral("发现新版本 - notepad+-"));
    dlg.resize(480, 320);

    auto* layout = new QVBoxLayout(&dlg);
    auto* header = new QLabel(
        QStringLiteral("<h3>发现新版本：v%1</h3><p>当前版本：v%2</p>")
            .arg(info.latestVersion, QCoreApplication::applicationVersion()),
        &dlg
    );
    layout->addWidget(header);

    auto* notes = new QTextBrowser(&dlg);
    notes->setPlainText(info.releaseNotes.isEmpty() ? QStringLiteral("（本次发布未填写更新说明）") : info.releaseNotes);
    layout->addWidget(notes, 1);

    if (!info.assetName.isEmpty()) {
        const double sizeMb = info.assetSize > 0 ? static_cast<double>(info.assetSize) / (1024.0 * 1024.0) : 0.0;
        auto* assetLbl = new QLabel(
            sizeMb > 0
                ? QStringLiteral("安装包：%1（%2 MB）").arg(info.assetName).arg(sizeMb, 0, 'f', 1)
                : QStringLiteral("安装包：%1").arg(info.assetName),
            &dlg
        );
        layout->addWidget(assetLbl);
    }

    auto* box = new QDialogButtonBox(&dlg);
    QPushButton* btnDownload = nullptr;
    if (!info.assetDownloadUrl.isEmpty()) {
        btnDownload = box->addButton(
#ifdef Q_OS_WIN
            QStringLiteral("下载并安装"),
#else
            QStringLiteral("下载安装包"),
#endif
            QDialogButtonBox::AcceptRole
        );
        btnDownload->setDefault(true);
    }
    QPushButton* btnOpenPage = box->addButton(QStringLiteral("打开下载页"), QDialogButtonBox::ActionRole);
    box->addButton(QStringLiteral("稍后"), QDialogButtonBox::RejectRole);
    layout->addWidget(box);

    bool wantDownload = false;
    connect(box, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    if (btnDownload) {
        connect(btnDownload, &QPushButton::clicked, &dlg, [&]() {
            wantDownload = true;
            dlg.accept();
        });
    }
    connect(btnOpenPage, &QPushButton::clicked, &dlg, [&]() {
        QDesktopServices::openUrl(QUrl(info.releaseUrl));
        dlg.reject();
    });

    dlg.exec();
    if (wantDownload) {
        startDownload(info);
    }
}

void Updater::startDownload(const UpdateInfo& info) {
    QString downloadDir = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    if (downloadDir.isEmpty() || !QDir(downloadDir).exists()) {
        downloadDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    }
    const QString destPath = downloadDir + QLatin1Char('/') + info.assetName;

    auto* outFile = new QFile(destPath, this);
    if (!outFile->open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        outFile->deleteLater();
        QMessageBox::critical(m_parentWidget, QStringLiteral("下载失败"),
                              QStringLiteral("无法写入文件：\n%1\n\n%2").arg(destPath, outFile->errorString()));
        return;
    }

    auto* progress = new QProgressDialog(
        QStringLiteral("正在下载 %1 ...").arg(info.assetName),
        QStringLiteral("取消"),
        0,
        100,
        m_parentWidget
    );
    progress->setWindowTitle(QStringLiteral("下载更新"));
    progress->setWindowModality(Qt::WindowModal);
    progress->setMinimumDuration(0);
    progress->setValue(0);

    QNetworkRequest req{QUrl(info.assetDownloadUrl)};
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    req.setRawHeader("User-Agent", ("notepad-pm/" + QCoreApplication::applicationVersion()).toUtf8());

    QNetworkReply* reply = m_nam->get(req);

    connect(progress, &QProgressDialog::canceled, reply, &QNetworkReply::abort);
    connect(reply, &QNetworkReply::readyRead, this, [reply, outFile]() {
        outFile->write(reply->readAll());
    });
    connect(reply, &QNetworkReply::downloadProgress, this, [progress](qint64 received, qint64 total) {
        if (total > 0) {
            progress->setValue(static_cast<int>((received * 100) / total));
        }
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, outFile, progress, destPath, info]() {
        outFile->write(reply->readAll());
        outFile->close();
        outFile->deleteLater();
        progress->hide();
        progress->deleteLater();
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            QFile::remove(destPath);
            if (reply->error() != QNetworkReply::OperationCanceledError) {
                QMessageBox::warning(
                    m_parentWidget,
                    QStringLiteral("下载失败"),
                    QStringLiteral("下载更新失败：\n%1").arg(reply->errorString())
                );
            }
            return;
        }

#ifdef Q_OS_WIN
        const auto btn = QMessageBox::question(
            m_parentWidget,
            QStringLiteral("下载完成"),
            QStringLiteral("安装包已下载至：\n%1\n\n是否立即启动安装程序并退出 notepad+-？（未保存的草稿会自动保留）").arg(destPath),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::Yes
        );
        if (btn == QMessageBox::Yes) {
            emit installerReadyToLaunch(destPath);
        }
#else
        QMessageBox::information(
            m_parentWidget,
            QStringLiteral("下载完成"),
            QStringLiteral("安装包已下载至：\n%1").arg(destPath)
        );
        QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(destPath).absolutePath()));
#endif
    });
}

} // namespace nppm
