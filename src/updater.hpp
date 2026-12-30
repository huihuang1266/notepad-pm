#pragma once

#include <QObject>
#include <QString>

class QNetworkAccessManager;
class QNetworkReply;
class QWidget;

namespace nppm {

struct UpdateInfo {
    QString latestVersion;
    QString releaseUrl;
    QString releaseNotes;
    QString assetName;
    QString assetDownloadUrl;
    qint64 assetSize = 0;
};

class Updater : public QObject {
    Q_OBJECT

public:
    explicit Updater(QWidget* parentWidget, QObject* parent = nullptr);

    void checkForUpdates(bool silent);

signals:
    /** Emitted after downloading an installer on Windows so the app can save session & exit. */
    void installerReadyToLaunch(const QString& installerPath);

private:
    void handleReleaseReply(QNetworkReply* reply, bool silent);
    void promptAndDownload(const UpdateInfo& info);
    void startDownload(const UpdateInfo& info);
    static bool isNewerVersion(const QString& candidate, const QString& current);

    QWidget* m_parentWidget = nullptr;
    QNetworkAccessManager* m_nam = nullptr;
    bool m_checking = false;
};

} // namespace nppm
