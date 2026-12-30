#include "mainwindow.hpp"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QDesktopServices>
#include <QDir>
#include <QDockWidget>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QFileSystemWatcher>
#include <QGuiApplication>
#include <QHash>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMap>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPrintDialog>
#include <QPrinter>
#include <QProcess>
#include <QPushButton>
#include <QScrollBar>
#include <QSet>
#include <QSettings>
#include <QSplitter>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTabBar>
#include <QTabWidget>
#include <QTextBlock>
#include <QTextCursor>
#include <QTimer>
#include <QToolBar>
#include <QTreeView>
#include <QTreeWidget>
#include <QUrl>
#include <QVBoxLayout>

#include "codeeditor.hpp"
#include "icons.hpp"
#include "languages.hpp"
#include "styles.hpp"
#include "updater.hpp"

namespace nppm {

namespace {

constexpr int kMaxRecentFiles = 15;
constexpr int kMaxClosedFiles = 20;

const QString kWelcomeText = QStringLiteral(
    "// 欢迎使用 notepad+-（跨平台原生 C++20 / Qt 6 文本编辑器）\n"
    "//\n"
    "// 核心特性：\n"
    "//   1. 纯原生 C++ 编译，支持 Windows / Linux / macOS，启动快、内存占用低\n"
    "//   2. 多标签页编辑（固定标签、标签分组色、只读模式、重命名、移至回收站、恢复关闭标签 Ctrl+Shift+T）\n"
    "//   3. 双视图分屏对比（支持同步滚动与逐行差异高亮）\n"
    "//   4. 文件夹作为工作区侧边栏、外部修改检测、拖拽打开与历史打开记录\n"
    "//   5. 查找 / 替换（Ctrl+F / Ctrl+H）与全部打开文件搜索（Ctrl+Shift+F）\n"
    "//   6. 完整区域编码字符集（UTF-8 / UTF-16 / GB2312 / GB18030 / Big5 / 日韩欧编码）\n"
    "//   7. 会话记忆（每 15 秒自动备份未保存草稿，支持会话导入导出）\n"
    "//   8. 打印支持、行排序/去重、深色/浅色模式与 GitHub Releases 在线更新\n"
    "\n"
    "#include <iostream>\n"
    "\n"
    "int main() {\n"
    "    std::cout << \"Hello, notepad+-!\" << std::endl;\n"
    "    return 0;\n"
    "}\n"
);

QStringList splitLines(const QString& text) {
    return text.split(QLatin1Char('\n'));
}

} // namespace

MainWindow::MainWindow(const QStringList& initialFiles, QWidget* parent)
    : QMainWindow(parent),
      m_watcher(new QFileSystemWatcher(this)),
      m_updater(new Updater(this, this)) {
    setAcceptDrops(true);
    resize(1280, 820);
    setMinimumSize(720, 460);
    setWindowIcon(QIcon(QStringLiteral(":/icon.png")));

    loadSettings();

    m_splitter = new QSplitter(Qt::Horizontal, this);
    m_splitter->setChildrenCollapsible(false);
    m_primaryTabs = createTabPane();
    m_secondaryTabs = createTabPane();
    m_secondaryTabs->setVisible(false);
    m_activePane = m_primaryTabs;

    m_splitter->addWidget(m_primaryTabs);
    m_splitter->addWidget(m_secondaryTabs);
    m_splitter->setStretchFactor(0, 1);
    m_splitter->setStretchFactor(1, 1);
    setCentralWidget(m_splitter);

    setupSidebar();
    setupSearchDock();
    setupMenus();
    setupToolbar();
    setupStatusBar();

    // Restore dock layout/widths and previous left sidebar visibility after docks & toolbar exist
    {
        QSettings s(QStringLiteral("notepad+-"), QStringLiteral("notepad+-"));
        const QByteArray state = s.value(QStringLiteral("window/state")).toByteArray();
        if (!state.isEmpty()) {
            restoreState(state);
        }
        const bool shouldShowSidebar = m_sidebarVisible && !m_workspaceRoot.isEmpty() && QDir(m_workspaceRoot).exists();
        if (m_sidebarVisible && m_workspaceRoot.isEmpty()) {
            m_sidebarDock->setVisible(true);
        } else {
            m_sidebarDock->setVisible(shouldShowSidebar);
        }
        m_actSidebar->setChecked(m_sidebarDock->isVisible());
    }

    qApp->setStyleSheet(appStyleSheet(m_darkMode));

    connect(qApp, &QApplication::focusChanged, this, [this](QWidget*, QWidget* now) {
        if (!now) return;
        if (m_primaryTabs->isAncestorOf(now)) {
            m_activePane = m_primaryTabs;
            updateUiForCurrentTab();
        } else if (m_secondaryTabs->isVisible() && m_secondaryTabs->isAncestorOf(now)) {
            m_activePane = m_secondaryTabs;
            updateUiForCurrentTab();
        }
    });

    connect(m_watcher, &QFileSystemWatcher::fileChanged, this, &MainWindow::onWatchedFileChanged);

    connect(m_updater, &Updater::installerReadyToLaunch, this, [this](const QString& installerPath) {
        saveSession();
        saveSettings();
        QProcess::startDetached(installerPath, {});
        qApp->quit();
    });

    m_findDialog = new FindReplaceDialog(this);
    connect(m_findDialog, &FindReplaceDialog::findNextRequested, this, &MainWindow::handleFindNext);
    connect(m_findDialog, &FindReplaceDialog::findPrevRequested, this, &MainWindow::handleFindPrev);
    connect(m_findDialog, &FindReplaceDialog::countRequested, this, &MainWindow::handleCount);
    connect(m_findDialog, &FindReplaceDialog::findInAllOpenRequested, this, &MainWindow::handleFindInAllOpen);
    connect(m_findDialog, &FindReplaceDialog::replaceRequested, this, &MainWindow::handleReplace);
    connect(m_findDialog, &FindReplaceDialog::replaceAllRequested, this, &MainWindow::handleReplaceAll);

    bool restored = false;
    if (m_restoreSession) {
        restored = restoreSession();
    }

    if (!initialFiles.isEmpty()) {
        for (const QString& path : initialFiles) {
            openFilePath(path, false, m_primaryTabs);
        }
    }

    if (m_primaryTabs->count() == 0 && m_secondaryTabs->count() == 0) {
        newTab(!restored, m_primaryTabs);
    }

    m_sessionTimer = new QTimer(this);
    m_sessionTimer->setInterval(15000);
    connect(m_sessionTimer, &QTimer::timeout, this, &MainWindow::saveSession);
    m_sessionTimer->start();

    if (m_autoCheckUpdates) {
        QTimer::singleShot(3500, this, [this]() {
            m_updater->checkForUpdates(true);
        });
    }

    updateUiForCurrentTab();
}

QTabWidget* MainWindow::createTabPane() {
    auto* pane = new QTabWidget(this);
    pane->setTabsClosable(true);
    pane->setMovable(true);
    pane->setDocumentMode(true);
    pane->tabBar()->setContextMenuPolicy(Qt::CustomContextMenu);
    pane->tabBar()->installEventFilter(this);

    connect(pane, &QTabWidget::currentChanged, this, [this, pane](int) {
        m_activePane = pane;
        updateUiForCurrentTab();
    });
    connect(pane, &QTabWidget::tabCloseRequested, this, [this, pane](int idx) {
        closeTabInPane(pane, idx);
    });
    connect(pane->tabBar(), &QTabBar::customContextMenuRequested, this, [this, pane](const QPoint& pos) {
        showTabContextMenu(pane, pos);
    });
    connect(pane->tabBar(), &QTabBar::tabBarClicked, this, [this, pane](int) {
        m_activePane = pane;
        updateUiForCurrentTab();
    });
    return pane;
}

void MainWindow::loadSettings() {
    QSettings s(QStringLiteral("notepad+-"), QStringLiteral("notepad+-"));
    m_wordWrap = s.value(QStringLiteral("editor/wordWrap"), false).toBool();
    m_showWhitespace = s.value(QStringLiteral("editor/showWhitespace"), false).toBool();
    m_showLineNumbers = s.value(QStringLiteral("editor/showLineNumbers"), true).toBool();
    m_darkMode = s.value(QStringLiteral("editor/darkMode"), false).toBool();
    m_useSpaces = s.value(QStringLiteral("editor/useSpaces"), true).toBool();
    m_syncScroll = s.value(QStringLiteral("view/syncScroll"), false).toBool();
    m_restoreSession = s.value(QStringLiteral("session/restore"), true).toBool();
    m_autoCheckUpdates = s.value(QStringLiteral("updates/autoCheck"), true).toBool();
    m_sidebarVisible = s.value(QStringLiteral("sidebar/visible"), false).toBool();
    m_toolbarIconSize = qBound(14, s.value(QStringLiteral("ui/toolbarIconSize"), 18).toInt(), 28);
    m_tabSize = s.value(QStringLiteral("editor/tabSize"), 4).toInt();
    m_fontSize = s.value(QStringLiteral("editor/fontSize"), 11).toInt();
    m_workspaceRoot = s.value(QStringLiteral("workspace/root")).toString();
    m_recentFiles = s.value(QStringLiteral("history/recentFiles")).toStringList();
    while (m_recentFiles.size() > kMaxRecentFiles) m_recentFiles.removeLast();

    const QByteArray geom = s.value(QStringLiteral("window/geometry")).toByteArray();
    if (!geom.isEmpty()) restoreGeometry(geom);
}

void MainWindow::saveSettings() {
    QSettings s(QStringLiteral("notepad+-"), QStringLiteral("notepad+-"));
    s.setValue(QStringLiteral("editor/wordWrap"), m_wordWrap);
    s.setValue(QStringLiteral("editor/showWhitespace"), m_showWhitespace);
    s.setValue(QStringLiteral("editor/showLineNumbers"), m_showLineNumbers);
    s.setValue(QStringLiteral("editor/darkMode"), m_darkMode);
    s.setValue(QStringLiteral("editor/useSpaces"), m_useSpaces);
    s.setValue(QStringLiteral("view/syncScroll"), m_syncScroll);
    s.setValue(QStringLiteral("session/restore"), m_restoreSession);
    s.setValue(QStringLiteral("updates/autoCheck"), m_autoCheckUpdates);
    s.setValue(QStringLiteral("sidebar/visible"), m_sidebarDock ? m_sidebarDock->isVisible() : m_sidebarVisible);
    s.setValue(QStringLiteral("ui/toolbarIconSize"), m_toolbarIconSize);
    s.setValue(QStringLiteral("editor/tabSize"), m_tabSize);
    s.setValue(QStringLiteral("editor/fontSize"), m_fontSize);
    s.setValue(QStringLiteral("workspace/root"), m_workspaceRoot);
    s.setValue(QStringLiteral("history/recentFiles"), m_recentFiles);
    s.setValue(QStringLiteral("window/geometry"), saveGeometry());
    s.setValue(QStringLiteral("window/state"), saveState());
}

void MainWindow::addRecentFile(const QString& path) {
    if (path.isEmpty()) return;
    const QString clean = QDir::toNativeSeparators(QFileInfo(path).absoluteFilePath());
    m_recentFiles.removeAll(clean);
    m_recentFiles.removeAll(path);
    m_recentFiles.prepend(clean);
    while (m_recentFiles.size() > kMaxRecentFiles) {
        m_recentFiles.removeLast();
    }
    rebuildRecentFilesMenu();
}

void MainWindow::rebuildRecentFilesMenu() {
    if (!m_fileMenu || !m_recentInsertBefore) return;
    for (QAction* old : m_recentActions) {
        m_fileMenu->removeAction(old);
        old->deleteLater();
    }
    m_recentActions.clear();

    if (m_recentFiles.isEmpty()) {
        auto* emptyAct = new QAction(QStringLiteral("（暂无历史记录）"), this);
        emptyAct->setEnabled(false);
        m_fileMenu->insertAction(m_recentInsertBefore, emptyAct);
        m_recentActions.append(emptyAct);
    } else {
        for (int i = 0; i < m_recentFiles.size(); ++i) {
            const QString fp = m_recentFiles.at(i);
            auto* act = new QAction(QStringLiteral("%1: %2").arg(i + 1).arg(fp), this);
            connect(act, &QAction::triggered, this, [this, fp]() {
                if (QFileInfo::exists(fp)) {
                    openFilePath(QDir::fromNativeSeparators(fp), true, activePane());
                } else {
                    QMessageBox::warning(this, QStringLiteral("文件不存在"),
                                         QStringLiteral("找不到文件：\n%1").arg(fp));
                    m_recentFiles.removeAll(fp);
                    rebuildRecentFilesMenu();
                }
            });
            m_fileMenu->insertAction(m_recentInsertBefore, act);
            m_recentActions.append(act);
        }
    }

    if (m_actReopenClosed) m_actReopenClosed->setEnabled(!m_closedFiles.isEmpty());
    if (m_actOpenAllRecent) m_actOpenAllRecent->setEnabled(!m_recentFiles.isEmpty());
    if (m_actClearRecent) m_actClearRecent->setEnabled(!m_recentFiles.isEmpty());
}

void MainWindow::watchFilePath(const QString& path) {
    if (path.isEmpty() || !QFileInfo::exists(path)) return;
    if (!m_watcher->files().contains(path)) {
        m_watcher->addPath(path);
    }
}

void MainWindow::unwatchFilePath(const QString& path) {
    if (path.isEmpty()) return;
    if (m_watcher->files().contains(path)) {
        m_watcher->removePath(path);
    }
}

void MainWindow::onWatchedFileChanged(const QString& path) {
    if (m_promptingWatcher) return;
    QTabWidget* pane = nullptr;
    int idx = -1;
    if (!findTabByPath(path, &pane, &idx)) return;
    auto* ed = editorAt(pane, idx);
    if (!ed) return;

    if (!QFileInfo::exists(path)) {
        return; // File may have been replaced atomically or deleted
    }
    watchFilePath(path);

    m_promptingWatcher = true;
    const auto btn = QMessageBox::question(
        this,
        QStringLiteral("文件已被外部修改"),
        QStringLiteral("文件 \"%1\" 在外部被其他程序修改。\n是否重新加载最新内容？").arg(ed->displayTitle()),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::Yes
    );
    m_promptingWatcher = false;

    if (btn == QMessageBox::Yes) {
        pane->setCurrentIndex(idx);
        m_activePane = pane;
        reloadCurrentFile(ed->encoding(), false);
    }
}

QString MainWindow::sessionFilePath() const {
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + QStringLiteral("/session.json");
}

QString MainWindow::backupDirPath() const {
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/backup");
    QDir().mkpath(dir);
    return dir;
}

void MainWindow::cleanupUnusedBackups(const QSet<QString>& usedFiles) {
    QDir dir(backupDirPath());
    const QStringList existing = dir.entryList(QDir::Files);
    for (const QString& name : existing) {
        if (!usedFiles.contains(name)) {
            dir.remove(name);
        }
    }
}

bool MainWindow::saveSessionToFile(const QString& filePath, bool includeBackups) {
    const QString bDir = backupDirPath();
    QSet<QString> usedBackups;

    auto writeBackupSnapshot = [&](CodeEditor* ed, const QString& prefix) -> QString {
        const qulonglong hashVal = static_cast<qulonglong>(
            qHash(ed->filePath().isEmpty() ? ed->displayTitle() : ed->filePath())
        );
        QString finalName = QStringLiteral("%1_%2.bak").arg(prefix, QString::number(hashVal, 16));
        int salt = 1;
        while (usedBackups.contains(finalName)) {
            finalName = QStringLiteral("%1_%2.bak").arg(prefix).arg(salt++);
        }
        QFile f(bDir + QLatin1Char('/') + finalName);
        if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            f.write(ed->toPlainText().toUtf8());
            f.close();
            usedBackups.insert(finalName);
            return finalName;
        }
        return {};
    };

    auto serializePane = [&](QTabWidget* pane, const QString& paneTag) {
        QJsonArray arr;
        for (int i = 0; i < pane->count(); ++i) {
            auto* ed = qobject_cast<CodeEditor*>(pane->widget(i));
            if (!ed) continue;

            const bool hasDiskPath = !ed->filePath().isEmpty() && QFileInfo::exists(ed->filePath());
            const bool isDirty = ed->isTabDirty();
            const bool isUntitledWithText = !hasDiskPath && !ed->toPlainText().isEmpty();

            if (!hasDiskPath && (!includeBackups || !isUntitledWithText)) continue;
            if (!hasDiskPath && m_isInitialWelcomeTab && !isDirty &&
                m_primaryTabs->count() == 1 && m_secondaryTabs->count() == 0) {
                continue;
            }

            QJsonObject obj;
            obj.insert(QStringLiteral("filePath"), hasDiskPath ? ed->filePath() : QString());
            obj.insert(QStringLiteral("title"), ed->displayTitle());
            obj.insert(QStringLiteral("encoding"), static_cast<int>(ed->encoding()));
            obj.insert(QStringLiteral("eol"), static_cast<int>(ed->eol()));
            obj.insert(QStringLiteral("languageId"), ed->languageId());
            obj.insert(QStringLiteral("cursorPos"), ed->textCursor().position());
            obj.insert(QStringLiteral("scrollV"), ed->verticalScrollBar()->value());
            obj.insert(QStringLiteral("isDirty"), isDirty);
            obj.insert(QStringLiteral("pinned"), ed->isPinned());
            if (ed->tabColor().isValid()) {
                obj.insert(QStringLiteral("tabColor"), ed->tabColor().name());
            }

            if (includeBackups && (isDirty || !hasDiskPath)) {
                const QString bak = writeBackupSnapshot(ed, QStringLiteral("%1_%2").arg(paneTag).arg(i));
                if (!bak.isEmpty()) obj.insert(QStringLiteral("backupFile"), bak);
            }
            arr.append(obj);
        }
        return arr;
    };

    QJsonObject root;
    root.insert(QStringLiteral("version"), 3);
    root.insert(QStringLiteral("splitOpen"), m_secondaryTabs->isVisible());
    root.insert(QStringLiteral("syncScroll"), m_syncScroll);
    root.insert(QStringLiteral("primaryActive"), m_primaryTabs->currentIndex());
    root.insert(QStringLiteral("secondaryActive"), m_secondaryTabs->currentIndex());
    root.insert(QStringLiteral("primary"), serializePane(m_primaryTabs, QStringLiteral("p")));
    root.insert(QStringLiteral("secondary"), serializePane(m_secondaryTabs, QStringLiteral("s")));

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    file.close();

    if (includeBackups) {
        cleanupUnusedBackups(usedBackups);
    }
    return true;
}

void MainWindow::saveSession() {
    if (!m_restoreSession) return;
    saveSessionToFile(sessionFilePath(), true);
}

bool MainWindow::restoreSessionFromFile(const QString& filePath, bool clearExisting) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) return false;

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();
    if (!doc.isObject()) return false;

    if (clearExisting) {
        for (QTabWidget* pane : {m_secondaryTabs, m_primaryTabs}) {
            while (pane->count() > 0) {
                auto* ed = editorAt(pane, 0);
                if (ed && !ed->filePath().isEmpty()) unwatchFilePath(ed->filePath());
                pane->removeTab(0);
                if (ed) ed->deleteLater();
            }
        }
    }

    const QJsonObject root = doc.object();
    const QJsonArray primary = root.value(QStringLiteral("primary")).toArray();
    const QJsonArray secondary = root.value(QStringLiteral("secondary")).toArray();
    const bool splitOpen = root.value(QStringLiteral("splitOpen")).toBool(false);
    const QString bDir = backupDirPath();

    int loadedCount = 0;
    auto bumpSeqFromTitle = [this](const QString& title) {
        static const QRegularExpression re(QStringLiteral("^新文件\\s+(\\d+)$"));
        const QRegularExpressionMatch m = re.match(title);
        if (m.hasMatch()) {
            const int n = m.captured(1).toInt();
            if (n >= m_newFileSeq) m_newFileSeq = n + 1;
        }
    };

    auto loadPane = [&](const QJsonArray& arr, QTabWidget* pane) {
        for (const QJsonValue& val : arr) {
            const QJsonObject obj = val.toObject();
            const QString fp = obj.value(QStringLiteral("filePath")).toString();
            const QString title = obj.value(QStringLiteral("title")).toString();
            const QString bakName = obj.value(QStringLiteral("backupFile")).toString();
            const bool isDirty = obj.value(QStringLiteral("isDirty")).toBool(false);

            CodeEditor* ed = nullptr;
            QString backupText;
            bool hasBackup = false;
            if (!bakName.isEmpty()) {
                QFile bf(bDir + QLatin1Char('/') + bakName);
                if (bf.open(QIODevice::ReadOnly)) {
                    backupText = QString::fromUtf8(bf.readAll());
                    bf.close();
                    hasBackup = true;
                }
            }

            if (!fp.isEmpty() && QFileInfo::exists(fp)) {
                ed = openFilePath(fp, false, pane);
                if (ed && hasBackup && isDirty) {
                    ed->setPlainText(backupText);
                    ed->document()->setModified(true);
                }
            } else if (hasBackup) {
                newTab(false, pane);
                ed = editorAt(pane, pane->currentIndex());
                if (ed) {
                    if (!title.isEmpty()) {
                        ed->setDisplayTitle(title);
                        bumpSeqFromTitle(title);
                    }
                    ed->setPlainText(backupText);
                    ed->document()->setModified(isDirty);
                }
            }

            if (!ed) continue;

            if (obj.contains(QStringLiteral("encoding")) && isDirty) {
                const auto enc = static_cast<EncodingId>(obj.value(QStringLiteral("encoding")).toInt(0));
                if (isCodecAvailable(enc)) ed->setEncoding(enc, false);
            }
            if (obj.contains(QStringLiteral("eol")) && isDirty) {
                const auto eol = static_cast<EolType>(obj.value(QStringLiteral("eol")).toInt(0));
                ed->setEol(eol, false);
            }
            const QString langId = obj.value(QStringLiteral("languageId")).toString();
            if (!langId.isEmpty()) ed->setLanguageId(langId);

            ed->setPinned(obj.value(QStringLiteral("pinned")).toBool(false));
            const QString colorStr = obj.value(QStringLiteral("tabColor")).toString();
            if (!colorStr.isEmpty()) ed->setTabColor(QColor(colorStr));

            const int maxPos = qMax(0, ed->document()->characterCount() - 1);
            const int pos = qBound(0, obj.value(QStringLiteral("cursorPos")).toInt(0), maxPos);
            QTextCursor c = ed->textCursor();
            c.setPosition(pos);
            ed->setTextCursor(c);
            ed->verticalScrollBar()->setValue(obj.value(QStringLiteral("scrollV")).toInt(0));

            updateTabAppearance(ed);
            ++loadedCount;
        }
    };

    loadPane(primary, m_primaryTabs);
    if (!secondary.isEmpty()) {
        m_secondaryTabs->setVisible(true);
        loadPane(secondary, m_secondaryTabs);
    }

    const int pAct = root.value(QStringLiteral("primaryActive")).toInt(0);
    if (pAct >= 0 && pAct < m_primaryTabs->count()) m_primaryTabs->setCurrentIndex(pAct);

    const int sAct = root.value(QStringLiteral("secondaryActive")).toInt(0);
    if (sAct >= 0 && sAct < m_secondaryTabs->count()) m_secondaryTabs->setCurrentIndex(sAct);

    const bool showSplit = splitOpen && m_secondaryTabs->count() > 0;
    m_secondaryTabs->setVisible(showSplit);
    if (m_actDualView) m_actDualView->setChecked(showSplit);
    m_activePane = m_primaryTabs;

    return loadedCount > 0;
}

bool MainWindow::restoreSession() {
    return restoreSessionFromFile(sessionFilePath(), false);
}

void MainWindow::importSessionDialog() {
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("读取会话"), {}, QStringLiteral("会话文件 (*.json);;所有文件 (*)")
    );
    if (path.isEmpty()) return;
    if (!restoreSessionFromFile(path, false)) {
        QMessageBox::warning(this, QStringLiteral("读取会话失败"), QStringLiteral("无法读取或解析会话文件。"));
    }
}

void MainWindow::exportSessionDialog() {
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("保存会话"), QStringLiteral("notepad-pm-session.json"),
        QStringLiteral("会话文件 (*.json);;所有文件 (*)")
    );
    if (path.isEmpty()) return;
    if (!saveSessionToFile(path, false)) {
        QMessageBox::warning(this, QStringLiteral("保存会话失败"), QStringLiteral("无法写入会话文件。"));
    }
}

void MainWindow::setupSidebar() {
    m_sidebarDock = new QDockWidget(QStringLiteral("文件夹作为工作区"), this);
    m_sidebarDock->setObjectName(QStringLiteral("WorkspaceSidebarDock"));
    m_sidebarDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);

    auto* container = new QWidget(m_sidebarDock);
    auto* layout = new QVBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // Compact sidebar mini-toolbar
    auto* sbBar = new QToolBar(container);
    sbBar->setIconSize(QSize(15, 15));
    sbBar->setMovable(false);
    sbBar->setFloatable(false);

    m_sbActOpenFolder = sbBar->addAction(QStringLiteral("打开文件夹"), this, &MainWindow::openFolderDialog);
    m_sbActOpenFolder->setToolTip(QStringLiteral("打开文件夹作为工作区"));

    m_sbActRefresh = sbBar->addAction(QStringLiteral("刷新"), this, [this]() {
        if (!m_workspaceRoot.isEmpty() && QDir(m_workspaceRoot).exists()) {
            m_fsModel->setRootPath(QString());
            m_fsModel->setRootPath(m_workspaceRoot);
            m_treeView->setRootIndex(m_fsModel->index(m_workspaceRoot));
        }
    });
    m_sbActRefresh->setToolTip(QStringLiteral("刷新目录树"));

    m_sbActCollapse = sbBar->addAction(QStringLiteral("全部折叠"), this, [this]() {
        if (m_treeView) m_treeView->collapseAll();
    });
    m_sbActCollapse->setToolTip(QStringLiteral("折叠所有文件夹"));

    m_sbActLocate = sbBar->addAction(QStringLiteral("定位当前文件"), this, [this]() {
        auto* ed = currentEditor();
        if (!ed || ed->filePath().isEmpty() || !m_fsModel || !m_treeView) return;
        const QModelIndex idx = m_fsModel->index(ed->filePath());
        if (idx.isValid()) {
            m_treeView->scrollTo(idx);
            m_treeView->setCurrentIndex(idx);
        }
    });
    m_sbActLocate->setToolTip(QStringLiteral("在工作区树中定位当前文件"));
    layout->addWidget(sbBar);

    m_fsModel = new QFileSystemModel(this);
    m_fsModel->setFilter(QDir::AllEntries | QDir::NoDotAndDotDot);

    m_treeView = new QTreeView(container);
    m_treeView->setModel(m_fsModel);
    m_treeView->setHeaderHidden(true);
    for (int col = 1; col < 4; ++col) {
        m_treeView->hideColumn(col);
    }
    layout->addWidget(m_treeView, 1);

    m_sidebarDock->setWidget(container);
    addDockWidget(Qt::LeftDockWidgetArea, m_sidebarDock);
    m_sidebarDock->setVisible(m_sidebarVisible);

    if (!m_workspaceRoot.isEmpty() && QDir(m_workspaceRoot).exists()) {
        m_fsModel->setRootPath(m_workspaceRoot);
        m_treeView->setRootIndex(m_fsModel->index(m_workspaceRoot));
    }

    connect(m_treeView, &QTreeView::doubleClicked, this, [this](const QModelIndex& index) {
        if (!m_fsModel->isDir(index)) {
            openFilePath(m_fsModel->filePath(index), true, activePane());
        }
    });
}

void MainWindow::setupSearchDock() {
    m_searchDock = new QDockWidget(QStringLiteral("搜索结果"), this);
    m_searchDock->setObjectName(QStringLiteral("SearchResultsDock"));
    m_searchDock->setAllowedAreas(Qt::BottomDockWidgetArea | Qt::TopDockWidgetArea);

    auto* container = new QWidget(m_searchDock);
    auto* layout = new QVBoxLayout(container);
    layout->setContentsMargins(2, 2, 2, 2);
    layout->setSpacing(2);

    m_searchSummary = new QLabel(QStringLiteral("暂无搜索结果"), container);
    m_searchSummary->setStyleSheet(QStringLiteral("padding: 2px 6px; font-weight: bold;"));
    layout->addWidget(m_searchSummary);

    m_searchTree = new QTreeWidget(container);
    m_searchTree->setHeaderHidden(true);
    m_searchTree->setUniformRowHeights(true);
    layout->addWidget(m_searchTree, 1);

    m_searchDock->setWidget(container);
    addDockWidget(Qt::BottomDockWidgetArea, m_searchDock);
    m_searchDock->setVisible(false);

    connect(m_searchTree, &QTreeWidget::itemDoubleClicked, this, &MainWindow::onSearchResultActivated);
    connect(m_searchTree, &QTreeWidget::itemActivated, this, &MainWindow::onSearchResultActivated);
}

void MainWindow::populateCloseMultipleMenu(QMenu* menu, QTabWidget* pane, int refIndex) {
    menu->addAction(QStringLiteral("除此之外全部关闭"), this, [this, pane, refIndex]() {
        closeOtherTabsInPane(pane, refIndex);
    });
    menu->addAction(QStringLiteral("关闭左侧所有标签"), this, [this, pane, refIndex]() {
        closeTabsLeftOf(pane, refIndex);
    });
    menu->addAction(QStringLiteral("关闭右侧所有标签"), this, [this, pane, refIndex]() {
        closeTabsRightOf(pane, refIndex);
    });
    menu->addSeparator();
    menu->addAction(QStringLiteral("关闭所有未修改标签"), this, [this, pane]() {
        closeUnmodifiedTabsInPane(pane);
    });
}

void MainWindow::setupMenus() {
    // 文件
    m_fileMenu = menuBar()->addMenu(QStringLiteral("文件(&F)"));
    m_actNew = m_fileMenu->addAction(QStringLiteral("新建(&N)"), QKeySequence::New, this, [this]() { newTab(false, activePane()); });
    m_actOpen = m_fileMenu->addAction(QStringLiteral("打开(&O)..."), QKeySequence::Open, this, &MainWindow::openFilesDialog);
    m_actOpenFolder = m_fileMenu->addAction(QStringLiteral("打开所在文件夹"), this, [this]() {
        if (auto* ed = currentEditor(); ed && !ed->filePath().isEmpty()) revealFolder(ed->filePath());
    });
    m_actExternalOpen = m_fileMenu->addAction(QStringLiteral("使用默认程序打开"), this, [this]() {
        if (auto* ed = currentEditor(); ed && !ed->filePath().isEmpty()) openWithDefaultApp(ed->filePath());
    });
    m_actWorkspace = m_fileMenu->addAction(QStringLiteral("打开文件夹作为工作区..."), this, &MainWindow::openFolderDialog);
    m_actReload = m_fileMenu->addAction(QStringLiteral("重新读取文件(&L)"), QKeySequence(QStringLiteral("Ctrl+R")), this, [this]() {
        reloadCurrentFile(EncodingId::Utf8, false);
    });
    m_fileMenu->addSeparator();
    m_actSave = m_fileMenu->addAction(QStringLiteral("保存(&S)"), QKeySequence::Save, this, &MainWindow::saveCurrentTab);
    m_actSaveAs = m_fileMenu->addAction(QStringLiteral("另存为(&A)..."), QKeySequence(QStringLiteral("Ctrl+Alt+S")), this, &MainWindow::saveCurrentTabAs);
    m_actSaveCopy = m_fileMenu->addAction(QStringLiteral("拷贝另存为(&Y)..."), this, [this]() { saveCopyAs(currentEditor()); });
    m_actSaveAll = m_fileMenu->addAction(QStringLiteral("全部保存(&E)"), QKeySequence(QStringLiteral("Ctrl+Shift+S")), this, &MainWindow::saveAllTabs);
    m_actRename = m_fileMenu->addAction(QStringLiteral("重命名(&R)..."), this, [this]() { renameEditor(currentEditor()); });
    m_fileMenu->addSeparator();
    m_actClose = m_fileMenu->addAction(QStringLiteral("关闭(&C)"), QKeySequence::Close, this, [this]() {
        QTabWidget* p = activePane();
        closeTabInPane(p, p->currentIndex());
    });
    m_actCloseAll = m_fileMenu->addAction(QStringLiteral("全部关闭(&E)"), QKeySequence(QStringLiteral("Ctrl+Shift+W")), this, &MainWindow::closeAllTabs);
    QMenu* closeMultiMenu = m_fileMenu->addMenu(QStringLiteral("关闭多个文档(&M)"));
    connect(closeMultiMenu, &QMenu::aboutToShow, this, [this, closeMultiMenu]() {
        closeMultiMenu->clear();
        QTabWidget* p = activePane();
        populateCloseMultipleMenu(closeMultiMenu, p, p->currentIndex());
    });
    m_actTrash = m_fileMenu->addAction(QStringLiteral("从磁盘删除(&B)"), this, [this]() {
        QTabWidget* p = activePane();
        moveFileToTrash(p, p->currentIndex());
    });
    m_fileMenu->addSeparator();
    m_actSessionImport = m_fileMenu->addAction(QStringLiteral("读取会话(&I)..."), this, &MainWindow::importSessionDialog);
    m_actSessionExport = m_fileMenu->addAction(QStringLiteral("保存会话(&U)..."), this, &MainWindow::exportSessionDialog);
    m_fileMenu->addSeparator();
    m_actPrint = m_fileMenu->addAction(QStringLiteral("打印(&P)..."), QKeySequence::Print, this, [this]() { printEditor(currentEditor()); });
    m_fileMenu->addSeparator();

    // Dynamic recent files placeholder anchor
    m_recentInsertBefore = m_fileMenu->addSeparator();
    m_actReopenClosed = m_fileMenu->addAction(QStringLiteral("恢复最近一个关闭的文件"), QKeySequence(QStringLiteral("Ctrl+Shift+T")), this, &MainWindow::restoreLastClosedFile);
    m_actOpenAllRecent = m_fileMenu->addAction(QStringLiteral("打开所有最近的文件"), this, [this]() {
        const QStringList copy = m_recentFiles;
        for (const QString& fp : copy) {
            if (QFileInfo::exists(fp)) openFilePath(QDir::fromNativeSeparators(fp), true, activePane());
        }
    });
    m_actClearRecent = m_fileMenu->addAction(QStringLiteral("清空最近的文件列表"), this, [this]() {
        m_recentFiles.clear();
        rebuildRecentFilesMenu();
    });
    m_fileMenu->addSeparator();
    m_actExit = m_fileMenu->addAction(QStringLiteral("退出(&X)"), QKeySequence::Quit, this, &QWidget::close);
    rebuildRecentFilesMenu();

    // 编辑
    QMenu* editMenu = menuBar()->addMenu(QStringLiteral("编辑(&E)"));
    m_actUndo = editMenu->addAction(QStringLiteral("撤销(&U)"), QKeySequence::Undo, this, [this]() { if (auto* e = currentEditor()) e->undo(); });
    m_actRedo = editMenu->addAction(QStringLiteral("重做(&R)"), QKeySequence::Redo, this, [this]() { if (auto* e = currentEditor()) e->redo(); });
    editMenu->addSeparator();
    m_actCut = editMenu->addAction(QStringLiteral("剪切(&T)"), QKeySequence::Cut, this, [this]() { if (auto* e = currentEditor()) e->cut(); });
    m_actCopy = editMenu->addAction(QStringLiteral("复制(&C)"), QKeySequence::Copy, this, [this]() { if (auto* e = currentEditor()) e->copy(); });
    m_actPaste = editMenu->addAction(QStringLiteral("粘贴(&P)"), QKeySequence::Paste, this, [this]() { if (auto* e = currentEditor()) e->paste(); });
    m_actSelectAll = editMenu->addAction(QStringLiteral("全选(&A)"), QKeySequence::SelectAll, this, [this]() { if (auto* e = currentEditor()) e->selectAll(); });
    editMenu->addSeparator();
    m_actDupLine = editMenu->addAction(QStringLiteral("复制当前行"), QKeySequence(QStringLiteral("Ctrl+D")), this, [this]() {
        if (auto* e = currentEditor()) e->duplicateCurrentLine();
    });
    m_actDelLine = editMenu->addAction(QStringLiteral("删除当前行"), QKeySequence(QStringLiteral("Ctrl+Shift+K")), this, [this]() {
        if (auto* e = currentEditor()) e->deleteCurrentLine();
    });
    QMenu* lineOpsMenu = editMenu->addMenu(QStringLiteral("行操作"));
    m_actSortAsc = lineOpsMenu->addAction(QStringLiteral("升序排列行"), this, [this]() { if (auto* e = currentEditor()) e->sortLines(true); });
    m_actSortDesc = lineOpsMenu->addAction(QStringLiteral("降序排列行"), this, [this]() { if (auto* e = currentEditor()) e->sortLines(false); });
    m_actRemoveDupes = lineOpsMenu->addAction(QStringLiteral("移除重复行"), this, [this]() { if (auto* e = currentEditor()) e->removeDuplicateLines(); });
    m_actTrimSpace = lineOpsMenu->addAction(QStringLiteral("移除行尾空格"), this, [this]() { if (auto* e = currentEditor()) e->trimTrailingWhitespace(); });
    editMenu->addSeparator();
    m_actUpper = editMenu->addAction(QStringLiteral("转为大写"), this, [this]() { if (auto* e = currentEditor()) e->transformSelectionCase(true); });
    m_actLower = editMenu->addAction(QStringLiteral("转为小写"), this, [this]() { if (auto* e = currentEditor()) e->transformSelectionCase(false); });
    editMenu->addSeparator();
    QMenu* eolMenu = editMenu->addMenu(QStringLiteral("文档格式转换"));
    for (const EolType eol : {EolType::CRLF, EolType::LF, EolType::CR}) {
        eolMenu->addAction(QStringLiteral("转换为 ") + eolLabel(eol), this, [this, eol]() {
            if (auto* e = currentEditor()) {
                e->setEol(eol, false);
                updateStatusBar();
            }
        });
    }

    // 搜索
    QMenu* searchMenu = menuBar()->addMenu(QStringLiteral("搜索(&S)"));
    m_actFind = searchMenu->addAction(QStringLiteral("查找(&F)..."), QKeySequence::Find, this, [this]() { openFindDialog(0); });
    m_actReplace = searchMenu->addAction(QStringLiteral("替换(&R)..."), QKeySequence::Replace, this, [this]() { openFindDialog(1); });
    m_actFindAllOpen = searchMenu->addAction(QStringLiteral("在所有打开文件中查找..."), QKeySequence(QStringLiteral("Ctrl+Shift+F")), this, [this]() {
        if (auto* ed = currentEditor()) {
            const QString sel = ed->textCursor().selectedText();
            if (!sel.isEmpty() && !sel.contains(QChar::ParagraphSeparator) && !sel.contains(QLatin1Char('\n'))) {
                FindQueryOptions opts = m_findDialog->options();
                opts.query = sel;
                handleFindInAllOpen(opts);
                return;
            }
        }
        openFindDialog(0);
    });
    searchMenu->addSeparator();
    m_actFindNext = searchMenu->addAction(QStringLiteral("查找下一个"), QKeySequence(Qt::Key_F3), this, [this]() {
        handleFindNext(m_findDialog->options());
    });
    m_actFindPrev = searchMenu->addAction(QStringLiteral("查找上一个"), QKeySequence(QStringLiteral("Shift+F3")), this, [this]() {
        handleFindPrev(m_findDialog->options());
    });
    searchMenu->addSeparator();
    m_actGoToLine = searchMenu->addAction(QStringLiteral("跳转到行(&G)..."), QKeySequence(QStringLiteral("Ctrl+G")), this, &MainWindow::goToLineDialog);

    // 视图
    QMenu* viewMenu = menuBar()->addMenu(QStringLiteral("视图(&V)"));
    m_actDualView = viewMenu->addAction(QStringLiteral("双视图分屏"));
    m_actDualView->setCheckable(true);
    m_actDualView->setChecked(m_secondaryTabs->isVisible());
    connect(m_actDualView, &QAction::toggled, this, &MainWindow::toggleDualView);

    m_actSyncScroll = viewMenu->addAction(QStringLiteral("双视图同步滚动"));
    m_actSyncScroll->setCheckable(true);
    m_actSyncScroll->setChecked(m_syncScroll);
    connect(m_actSyncScroll, &QAction::toggled, this, [this](bool checked) { m_syncScroll = checked; });

    m_actCompare = viewMenu->addAction(QStringLiteral("对比当前双视图差异"), this, &MainWindow::compareDualViews);
    m_actClearDiff = viewMenu->addAction(QStringLiteral("清除差异高亮"), this, &MainWindow::clearAllDiffHighlights);
    viewMenu->addSeparator();

    m_actReadOnlyBtn = viewMenu->addAction(QStringLiteral("只读锁定（当前标签）"));
    m_actReadOnlyBtn->setCheckable(true);
    connect(m_actReadOnlyBtn, &QAction::toggled, this, [this](bool checked) {
        if (auto* ed = currentEditor()) {
            ed->setReadOnly(checked);
            updateTabAppearance(ed);
            updateUiForCurrentTab();
        }
    });

    m_actWordWrap = viewMenu->addAction(QStringLiteral("自动换行"));
    m_actWordWrap->setCheckable(true);
    m_actWordWrap->setChecked(m_wordWrap);
    connect(m_actWordWrap, &QAction::toggled, this, [this](bool checked) {
        m_wordWrap = checked;
        applySettingsToAllEditors();
    });

    m_actWhitespace = viewMenu->addAction(QStringLiteral("显示空格与制表符"));
    m_actWhitespace->setCheckable(true);
    m_actWhitespace->setChecked(m_showWhitespace);
    connect(m_actWhitespace, &QAction::toggled, this, [this](bool checked) {
        m_showWhitespace = checked;
        applySettingsToAllEditors();
    });

    m_actLineNumbers = viewMenu->addAction(QStringLiteral("显示行号"));
    m_actLineNumbers->setCheckable(true);
    m_actLineNumbers->setChecked(m_showLineNumbers);
    connect(m_actLineNumbers, &QAction::toggled, this, [this](bool checked) {
        m_showLineNumbers = checked;
        applySettingsToAllEditors();
    });

    viewMenu->addSeparator();
    m_actSidebar = viewMenu->addAction(QStringLiteral("文件夹作为工作区面板"));
    m_actSidebar->setCheckable(true);
    m_actSidebar->setChecked(m_sidebarDock->isVisible());
    connect(m_actSidebar, &QAction::toggled, m_sidebarDock, &QDockWidget::setVisible);
    connect(m_sidebarDock, &QDockWidget::visibilityChanged, m_actSidebar, &QAction::setChecked);

    m_actSearchDock = viewMenu->addAction(QStringLiteral("搜索结果面板"));
    m_actSearchDock->setCheckable(true);
    m_actSearchDock->setChecked(false);
    connect(m_actSearchDock, &QAction::toggled, m_searchDock, &QDockWidget::setVisible);
    connect(m_searchDock, &QDockWidget::visibilityChanged, m_actSearchDock, &QAction::setChecked);

    viewMenu->addSeparator();
    m_actZoomIn = viewMenu->addAction(QStringLiteral("放大"), QKeySequence::ZoomIn, this, [this]() {
        m_fontSize = qMin(32, m_fontSize + 1);
        applySettingsToAllEditors();
    });
    m_actZoomOut = viewMenu->addAction(QStringLiteral("缩小"), QKeySequence::ZoomOut, this, [this]() {
        m_fontSize = qMax(7, m_fontSize - 1);
        applySettingsToAllEditors();
    });
    m_actZoomReset = viewMenu->addAction(QStringLiteral("重置缩放"), QKeySequence(QStringLiteral("Ctrl+0")), this, [this]() {
        m_fontSize = 11;
        applySettingsToAllEditors();
    });

    viewMenu->addSeparator();
    m_actDarkMode = viewMenu->addAction(QStringLiteral("深色模式"));
    m_actDarkMode->setCheckable(true);
    m_actDarkMode->setChecked(m_darkMode);
    connect(m_actDarkMode, &QAction::toggled, this, [this](bool checked) {
        m_darkMode = checked;
        qApp->setStyleSheet(appStyleSheet(m_darkMode));
        refreshToolbarIcons();
        applySettingsToAllEditors();
    });

    // 编码
    m_encodingMenu = menuBar()->addMenu(QStringLiteral("编码(&N)"));
    auto addEncReloadAction = [this](QMenu* target, const EncodingInfo& info) {
        QAction* act = target->addAction(info.label);
        act->setEnabled(isCodecAvailable(info.id));
        connect(act, &QAction::triggered, this, [this, id = info.id]() {
            auto* e = currentEditor();
            if (!e) return;
            if (!e->filePath().isEmpty()) {
                reloadCurrentFile(id, true);
            } else {
                e->setEncoding(id, false);
                updateStatusBar();
            }
        });
    };

    for (const auto& info : supportedEncodings()) {
        if (info.group.isEmpty()) addEncReloadAction(m_encodingMenu, info);
    }

    QMenu* charsetMenu = m_encodingMenu->addMenu(QStringLiteral("编码字符集"));
    QMap<QString, QMenu*> groupMenus;
    for (const auto& info : supportedEncodings()) {
        if (info.group.isEmpty()) continue;
        QMenu*& gm = groupMenus[info.group];
        if (!gm) gm = charsetMenu->addMenu(info.group);
        addEncReloadAction(gm, info);
    }

    m_encodingMenu->addSeparator();
    for (const EncodingId id : {EncodingId::Windows1252, EncodingId::Utf8, EncodingId::Utf8Bom, EncodingId::Utf16Be, EncodingId::Utf16Le}) {
        const auto& info = encodingInfo(id);
        QAction* act = m_encodingMenu->addAction(QStringLiteral("转为 %1").arg(info.label));
        act->setEnabled(isCodecAvailable(id));
        connect(act, &QAction::triggered, this, [this, id]() {
            if (auto* e = currentEditor()) {
                e->setEncoding(id, false);
                updateStatusBar();
            }
        });
    }
    QMenu* convertMoreMenu = m_encodingMenu->addMenu(QStringLiteral("转为其他编码"));
    for (const auto& info : supportedEncodings()) {
        if (info.group.isEmpty() || info.id == EncodingId::Windows1252) continue;
        QAction* act = convertMoreMenu->addAction(info.label);
        act->setEnabled(isCodecAvailable(info.id));
        connect(act, &QAction::triggered, this, [this, id = info.id]() {
            if (auto* e = currentEditor()) {
                e->setEncoding(id, false);
                updateStatusBar();
            }
        });
    }

    // 语言
    m_languageMenu = menuBar()->addMenu(QStringLiteral("语言(&L)"));
    for (const auto& lang : supportedLanguages()) {
        m_languageMenu->addAction(lang.label, this, [this, id = lang.id]() {
            if (auto* e = currentEditor()) {
                e->setLanguageId(id);
                updateStatusBar();
            }
        });
    }

    // 设置
    QMenu* settingsMenu = menuBar()->addMenu(QStringLiteral("设置(&T)"));
    QMenu* tabSizeMenu = settingsMenu->addMenu(QStringLiteral("制表符宽度"));
    auto* tabGroup = new QActionGroup(this);
    for (const int sz : {2, 4, 8}) {
        QAction* act = tabSizeMenu->addAction(QStringLiteral("%1 个字符").arg(sz));
        act->setCheckable(true);
        act->setChecked(m_tabSize == sz);
        tabGroup->addAction(act);
        connect(act, &QAction::triggered, this, [this, sz]() {
            m_tabSize = sz;
            applySettingsToAllEditors();
        });
    }
    m_actUseSpaces = settingsMenu->addAction(QStringLiteral("使用空格代替制表符"));
    m_actUseSpaces->setCheckable(true);
    m_actUseSpaces->setChecked(m_useSpaces);
    connect(m_actUseSpaces, &QAction::toggled, this, [this](bool checked) {
        m_useSpaces = checked;
        applySettingsToAllEditors();
    });
    settingsMenu->addSeparator();
    QMenu* iconSizeMenu = settingsMenu->addMenu(QStringLiteral("工具栏图标大小"));
    auto* iconGroup = new QActionGroup(this);
    const QList<QPair<QString, int>> iconSizes = {
        {QStringLiteral("小 (16 px)"), 16},
        {QStringLiteral("中 (18 px)"), 18},
        {QStringLiteral("大 (22 px)"), 22},
    };
    for (const auto& entry : iconSizes) {
        QAction* act = iconSizeMenu->addAction(entry.first);
        act->setCheckable(true);
        act->setChecked(m_toolbarIconSize == entry.second);
        iconGroup->addAction(act);
        connect(act, &QAction::triggered, this, [this, sz = entry.second]() {
            m_toolbarIconSize = sz;
            if (m_mainToolbar) m_mainToolbar->setIconSize(QSize(sz, sz));
        });
    }
    settingsMenu->addSeparator();
    m_actRestoreSession = settingsMenu->addAction(QStringLiteral("启动时恢复上次会话"));
    m_actRestoreSession->setCheckable(true);
    m_actRestoreSession->setChecked(m_restoreSession);
    connect(m_actRestoreSession, &QAction::toggled, this, [this](bool checked) { m_restoreSession = checked; });
    m_actAutoCheckUpdates = settingsMenu->addAction(QStringLiteral("启动时自动检查更新"));
    m_actAutoCheckUpdates->setCheckable(true);
    m_actAutoCheckUpdates->setChecked(m_autoCheckUpdates);
    connect(m_actAutoCheckUpdates, &QAction::toggled, this, [this](bool checked) { m_autoCheckUpdates = checked; });

    // 帮助
    QMenu* helpMenu = menuBar()->addMenu(QStringLiteral("帮助(&H)"));
    m_actCheckUpdates = helpMenu->addAction(QStringLiteral("检查更新..."), this, [this]() { m_updater->checkForUpdates(false); });
    helpMenu->addSeparator();
    m_actAbout = helpMenu->addAction(QStringLiteral("关于 notepad+-"), this, [this]() {
        QMessageBox::about(
            this,
            QStringLiteral("关于 notepad+-"),
            QStringLiteral(
                "<h3>notepad+- %1</h3>"
                "<p>跨平台原生 C++20 / Qt 6 文本编辑器（Windows / Linux / macOS）。</p>"
                "<p>本项目源码基于 <b>MIT License</b> 开源。</p>"
                "<p>本应用动态链接 <b>Qt 6</b>（<code>Qt6::Widgets</code> / <code>Qt6::Network</code> / "
                "<code>Qt6::PrintSupport</code> / <code>Qt6::Core5Compat</code>），遵循 <b>LGPLv3</b> 许可。"
                "Qt 源码可在 <a href=\"https://download.qt.io/official_releases/qt/\">download.qt.io</a> 获取，"
                "详见安装包内的 <code>THIRD_PARTY_LICENSES.md</code> 与 <code>licenses/</code> 目录。</p>"
                "<p style=\"color:#666;\"><small>独立声明：notepad+- 为原创实现，不含 Notepad++ 源码或图标，"
                "与官方 Notepad++ 项目无任何关联、隶属或背书关系。</small></p>"
            ).arg(QCoreApplication::applicationVersion())
        );
    });
}

void MainWindow::setupToolbar() {
    m_mainToolbar = addToolBar(QStringLiteral("主工具栏"));
    m_mainToolbar->setObjectName(QStringLiteral("MainToolBar"));
    m_mainToolbar->setMovable(false);
    m_mainToolbar->setToolButtonStyle(Qt::ToolButtonIconOnly);
    m_mainToolbar->setIconSize(QSize(m_toolbarIconSize, m_toolbarIconSize));

    m_actNew->setToolTip(QStringLiteral("新建 (Ctrl+N)"));
    m_actOpen->setToolTip(QStringLiteral("打开文件 (Ctrl+O)"));
    m_actSidebar->setToolTip(QStringLiteral("展开 / 收起工作区侧边栏"));
    m_actWorkspace->setToolTip(QStringLiteral("打开文件夹作为工作区"));
    m_actSave->setToolTip(QStringLiteral("保存 (Ctrl+S)"));
    m_actSaveAll->setToolTip(QStringLiteral("全部保存 (Ctrl+Shift+S)"));
    m_actReload->setToolTip(QStringLiteral("重新读取文件 (Ctrl+R)"));
    m_actPrint->setToolTip(QStringLiteral("打印 (Ctrl+P)"));
    m_actClose->setToolTip(QStringLiteral("关闭当前标签 (Ctrl+W)"));
    m_actReopenClosed->setToolTip(QStringLiteral("恢复最近关闭的文件 (Ctrl+Shift+T)"));
    m_actUndo->setToolTip(QStringLiteral("撤销 (Ctrl+Z)"));
    m_actRedo->setToolTip(QStringLiteral("重做 (Ctrl+Y)"));
    m_actCut->setToolTip(QStringLiteral("剪切 (Ctrl+X)"));
    m_actCopy->setToolTip(QStringLiteral("复制 (Ctrl+C)"));
    m_actPaste->setToolTip(QStringLiteral("粘贴 (Ctrl+V)"));
    m_actFind->setToolTip(QStringLiteral("查找 (Ctrl+F)"));
    m_actFindAllOpen->setToolTip(QStringLiteral("在所有打开文件中查找 (Ctrl+Shift+F)"));
    m_actReplace->setToolTip(QStringLiteral("替换 (Ctrl+H)"));
    m_actDualView->setToolTip(QStringLiteral("双视图分屏"));
    m_actSyncScroll->setToolTip(QStringLiteral("双视图同步滚动"));
    m_actCompare->setToolTip(QStringLiteral("对比当前双视图差异"));
    m_actReadOnlyBtn->setToolTip(QStringLiteral("切换当前标签只读锁定 (RO)"));
    m_actWordWrap->setToolTip(QStringLiteral("自动换行"));
    m_actWhitespace->setToolTip(QStringLiteral("显示空格与制表符"));
    m_actZoomIn->setToolTip(QStringLiteral("放大 (Ctrl+=)"));
    m_actZoomOut->setToolTip(QStringLiteral("缩小 (Ctrl+-)"));
    m_actDarkMode->setToolTip(QStringLiteral("切换浅色 / 深色模式"));

    m_mainToolbar->addAction(m_actNew);
    m_mainToolbar->addAction(m_actOpen);
    m_mainToolbar->addAction(m_actSidebar);
    m_mainToolbar->addAction(m_actWorkspace);
    m_mainToolbar->addSeparator();
    m_mainToolbar->addAction(m_actSave);
    m_mainToolbar->addAction(m_actSaveAll);
    m_mainToolbar->addAction(m_actReload);
    m_mainToolbar->addAction(m_actPrint);
    m_mainToolbar->addAction(m_actClose);
    m_mainToolbar->addAction(m_actReopenClosed);
    m_mainToolbar->addSeparator();
    m_mainToolbar->addAction(m_actUndo);
    m_mainToolbar->addAction(m_actRedo);
    m_mainToolbar->addAction(m_actCut);
    m_mainToolbar->addAction(m_actCopy);
    m_mainToolbar->addAction(m_actPaste);
    m_mainToolbar->addSeparator();
    m_mainToolbar->addAction(m_actFind);
    m_mainToolbar->addAction(m_actFindAllOpen);
    m_mainToolbar->addAction(m_actReplace);
    m_mainToolbar->addSeparator();
    m_mainToolbar->addAction(m_actDualView);
    m_mainToolbar->addAction(m_actSyncScroll);
    m_mainToolbar->addAction(m_actCompare);
    m_mainToolbar->addSeparator();
    m_mainToolbar->addAction(m_actReadOnlyBtn);
    m_mainToolbar->addAction(m_actWordWrap);
    m_mainToolbar->addAction(m_actWhitespace);
    m_mainToolbar->addAction(m_actZoomIn);
    m_mainToolbar->addAction(m_actZoomOut);
    m_mainToolbar->addAction(m_actDarkMode);

    refreshToolbarIcons();
}

void MainWindow::refreshToolbarIcons() {
    // File & Session
    m_actNew->setIcon(toolIcon(ToolIcon::NewFile, m_darkMode));
    m_actOpen->setIcon(toolIcon(ToolIcon::OpenFile, m_darkMode));
    m_actOpenFolder->setIcon(toolIcon(ToolIcon::OpenFolder, m_darkMode));
    m_actExternalOpen->setIcon(toolIcon(ToolIcon::ExternalOpen, m_darkMode));
    m_actWorkspace->setIcon(toolIcon(ToolIcon::Workspace, m_darkMode));
    m_actReload->setIcon(toolIcon(ToolIcon::Reload, m_darkMode));
    m_actSave->setIcon(toolIcon(ToolIcon::Save, m_darkMode));
    m_actSaveAs->setIcon(toolIcon(ToolIcon::SaveAs, m_darkMode));
    m_actSaveCopy->setIcon(toolIcon(ToolIcon::SaveCopy, m_darkMode));
    m_actSaveAll->setIcon(toolIcon(ToolIcon::SaveAll, m_darkMode));
    m_actRename->setIcon(toolIcon(ToolIcon::Rename, m_darkMode));
    m_actClose->setIcon(toolIcon(ToolIcon::CloseTab, m_darkMode));
    m_actCloseAll->setIcon(toolIcon(ToolIcon::CloseAll, m_darkMode));
    m_actTrash->setIcon(toolIcon(ToolIcon::Trash, m_darkMode));
    m_actSessionImport->setIcon(toolIcon(ToolIcon::SessionImport, m_darkMode));
    m_actSessionExport->setIcon(toolIcon(ToolIcon::SessionExport, m_darkMode));
    m_actPrint->setIcon(toolIcon(ToolIcon::Print, m_darkMode));
    m_actReopenClosed->setIcon(toolIcon(ToolIcon::ReopenClosed, m_darkMode));
    m_actOpenAllRecent->setIcon(toolIcon(ToolIcon::OpenFile, m_darkMode));
    m_actClearRecent->setIcon(toolIcon(ToolIcon::ClearHistory, m_darkMode));
    m_actExit->setIcon(toolIcon(ToolIcon::Exit, m_darkMode));

    // Edit & Lines
    m_actUndo->setIcon(toolIcon(ToolIcon::Undo, m_darkMode));
    m_actRedo->setIcon(toolIcon(ToolIcon::Redo, m_darkMode));
    m_actCut->setIcon(toolIcon(ToolIcon::Cut, m_darkMode));
    m_actCopy->setIcon(toolIcon(ToolIcon::Copy, m_darkMode));
    m_actPaste->setIcon(toolIcon(ToolIcon::Paste, m_darkMode));
    m_actSelectAll->setIcon(toolIcon(ToolIcon::SelectAll, m_darkMode));
    m_actDupLine->setIcon(toolIcon(ToolIcon::DuplicateLine, m_darkMode));
    m_actDelLine->setIcon(toolIcon(ToolIcon::DeleteLine, m_darkMode));
    m_actSortAsc->setIcon(toolIcon(ToolIcon::SortAsc, m_darkMode));
    m_actSortDesc->setIcon(toolIcon(ToolIcon::SortDesc, m_darkMode));
    m_actRemoveDupes->setIcon(toolIcon(ToolIcon::RemoveDupes, m_darkMode));
    m_actTrimSpace->setIcon(toolIcon(ToolIcon::TrimSpace, m_darkMode));
    m_actUpper->setIcon(toolIcon(ToolIcon::UpperCase, m_darkMode));
    m_actLower->setIcon(toolIcon(ToolIcon::LowerCase, m_darkMode));

    // Search
    m_actFind->setIcon(toolIcon(ToolIcon::Find, m_darkMode));
    m_actFindAllOpen->setIcon(toolIcon(ToolIcon::FindAllOpen, m_darkMode));
    m_actFindNext->setIcon(toolIcon(ToolIcon::FindNext, m_darkMode));
    m_actFindPrev->setIcon(toolIcon(ToolIcon::FindPrev, m_darkMode));
    m_actReplace->setIcon(toolIcon(ToolIcon::Replace, m_darkMode));
    m_actGoToLine->setIcon(toolIcon(ToolIcon::GoToLine, m_darkMode));

    // View & Dual
    m_actDualView->setIcon(toolIcon(ToolIcon::DualView, m_darkMode));
    m_actSyncScroll->setIcon(toolIcon(ToolIcon::SyncScroll, m_darkMode));
    m_actCompare->setIcon(toolIcon(ToolIcon::DiffCompare, m_darkMode));
    m_actClearDiff->setIcon(toolIcon(ToolIcon::ClearDiff, m_darkMode));
    m_actReadOnlyBtn->setIcon(toolIcon(ToolIcon::ReadOnly, m_darkMode));
    m_actWordWrap->setIcon(toolIcon(ToolIcon::WordWrap, m_darkMode));
    m_actWhitespace->setIcon(toolIcon(ToolIcon::Whitespace, m_darkMode));
    m_actSidebar->setIcon(toolIcon(ToolIcon::SidebarToggle, m_darkMode));
    m_actZoomIn->setIcon(toolIcon(ToolIcon::ZoomIn, m_darkMode));
    m_actZoomOut->setIcon(toolIcon(ToolIcon::ZoomOut, m_darkMode));
    m_actZoomReset->setIcon(toolIcon(ToolIcon::ZoomReset, m_darkMode));
    m_actDarkMode->setIcon(toolIcon(m_darkMode ? ToolIcon::LightMode : ToolIcon::DarkMode, m_darkMode));

    // Sidebar mini-toolbar
    if (m_sbActOpenFolder) m_sbActOpenFolder->setIcon(toolIcon(ToolIcon::Workspace, m_darkMode));
    if (m_sbActRefresh) m_sbActRefresh->setIcon(toolIcon(ToolIcon::Refresh, m_darkMode));
    if (m_sbActCollapse) m_sbActCollapse->setIcon(toolIcon(ToolIcon::CollapseAll, m_darkMode));
    if (m_sbActLocate) m_sbActLocate->setIcon(toolIcon(ToolIcon::LocateFile, m_darkMode));

    // Help
    m_actCheckUpdates->setIcon(toolIcon(ToolIcon::UpdateCheck, m_darkMode));
    m_actAbout->setIcon(toolIcon(ToolIcon::Info, m_darkMode));
}

void MainWindow::setupStatusBar() {
    statusBar()->setSizeGripEnabled(true);

    m_sbLang = new QLabel(QStringLiteral("普通文本 (Plain Text)"), this);
    m_sbLang->setMinimumWidth(145);
    m_sbSize = new QLabel(this);
    m_sbSize->setMinimumWidth(160);

    m_sbPos = new QPushButton(this);
    m_sbPos->setFlat(true);
    m_sbPos->setToolTip(QStringLiteral("点击跳转到指定行 (Ctrl+G)"));
    connect(m_sbPos, &QPushButton::clicked, this, &MainWindow::goToLineDialog);

    m_sbEol = new QPushButton(this);
    m_sbEol->setFlat(true);
    m_sbEol->setMinimumWidth(118);
    connect(m_sbEol, &QPushButton::clicked, this, &MainWindow::showEolMenu);

    m_sbEncoding = new QPushButton(this);
    m_sbEncoding->setFlat(true);
    m_sbEncoding->setMinimumWidth(116);
    connect(m_sbEncoding, &QPushButton::clicked, this, &MainWindow::showEncodingMenu);

    m_sbMode = new QPushButton(QStringLiteral("INS"), this);
    m_sbMode->setFlat(true);
    m_sbMode->setMinimumWidth(42);
    m_sbMode->setToolTip(QStringLiteral("点击切换插入/覆盖模式 (Insert)"));
    connect(m_sbMode, &QPushButton::clicked, this, &MainWindow::toggleOverwriteMode);

    statusBar()->addWidget(m_sbLang);
    statusBar()->addWidget(m_sbSize, 1);
    statusBar()->addPermanentWidget(m_sbPos);
    statusBar()->addPermanentWidget(m_sbEol);
    statusBar()->addPermanentWidget(m_sbEncoding);
    statusBar()->addPermanentWidget(m_sbMode);
}

QIcon MainWindow::floppyIcon(bool dirty, bool readOnly, bool pinned, const QColor& tabColor) const {
    QPixmap pm(16, 16);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, false);

    QColor body = dirty ? QColor(0xD9, 0x38, 0x2E) : QColor(0x3A, 0x7B, 0xD5);
    QColor edge = dirty ? QColor(0x8F, 0x1F, 0x18) : QColor(0x21, 0x4D, 0x8C);
    if (readOnly) {
        body = QColor(0x8A, 0x8F, 0x99);
        edge = QColor(0x52, 0x56, 0x5E);
    }
    p.setPen(edge);
    p.setBrush(body);
    p.drawRect(2, 2, 11, 11);
    p.setBrush(QColor(0xE8, 0xEE, 0xF7));
    p.drawRect(4, 2, 6, 4);
    p.setBrush(QColor(0xF7, 0xF7, 0xF7));
    p.drawRect(4, 8, 7, 5);

    if (tabColor.isValid()) {
        p.setPen(Qt::white);
        p.setBrush(tabColor);
        p.drawEllipse(QRect(9, 9, 6, 6));
    } else if (pinned) {
        p.setPen(Qt::white);
        p.setBrush(QColor(0xFF, 0xA8, 0x26));
        p.drawRect(10, 0, 5, 5);
    }
    return QIcon(pm);
}

QTabWidget* MainWindow::activePane() const {
    if (m_activePane == m_secondaryTabs && m_secondaryTabs->isVisible()) return m_secondaryTabs;
    return m_primaryTabs;
}

QTabWidget* MainWindow::otherPane(QTabWidget* pane) const {
    return (pane == m_primaryTabs) ? m_secondaryTabs : m_primaryTabs;
}

QVector<CodeEditor*> MainWindow::allEditors() const {
    QVector<CodeEditor*> list;
    for (QTabWidget* pane : {m_primaryTabs, m_secondaryTabs}) {
        for (int i = 0; i < pane->count(); ++i) {
            if (auto* ed = editorAt(pane, i)) list.append(ed);
        }
    }
    return list;
}

CodeEditor* MainWindow::currentEditor() const {
    return qobject_cast<CodeEditor*>(activePane()->currentWidget());
}

CodeEditor* MainWindow::editorAt(QTabWidget* pane, int index) const {
    return qobject_cast<CodeEditor*>(pane->widget(index));
}

bool MainWindow::locateEditor(CodeEditor* ed, QTabWidget** paneOut, int* indexOut) const {
    for (QTabWidget* pane : {m_primaryTabs, m_secondaryTabs}) {
        const int idx = pane->indexOf(ed);
        if (idx >= 0) {
            if (paneOut) *paneOut = pane;
            if (indexOut) *indexOut = idx;
            return true;
        }
    }
    return false;
}

bool MainWindow::findTabByPath(const QString& path, QTabWidget** paneOut, int* indexOut) const {
    const QString norm = QFileInfo(path).canonicalFilePath();
    for (QTabWidget* pane : {m_primaryTabs, m_secondaryTabs}) {
        for (int i = 0; i < pane->count(); ++i) {
            auto* ed = editorAt(pane, i);
            if (!ed || ed->filePath().isEmpty()) continue;
            if ((!norm.isEmpty() && QFileInfo(ed->filePath()).canonicalFilePath() == norm) ||
                ed->filePath() == path) {
                if (paneOut) *paneOut = pane;
                if (indexOut) *indexOut = i;
                return true;
            }
        }
    }
    return false;
}

void MainWindow::collapseEmptySecondaryPane() {
    if (m_secondaryTabs->count() == 0 && m_secondaryTabs->isVisible()) {
        m_secondaryTabs->setVisible(false);
        if (m_actDualView) m_actDualView->setChecked(false);
        m_activePane = m_primaryTabs;
    }
    if (m_primaryTabs->count() == 0 && m_secondaryTabs->count() > 0) {
        while (m_secondaryTabs->count() > 0) {
            auto* ed = editorAt(m_secondaryTabs, 0);
            const QString text = m_secondaryTabs->tabText(0);
            const QIcon icon = m_secondaryTabs->tabIcon(0);
            const QString tip = m_secondaryTabs->tabToolTip(0);
            m_secondaryTabs->removeTab(0);
            const int idx = m_primaryTabs->addTab(ed, icon, text);
            m_primaryTabs->setTabToolTip(idx, tip);
        }
        m_secondaryTabs->setVisible(false);
        if (m_actDualView) m_actDualView->setChecked(false);
        m_activePane = m_primaryTabs;
    }
}

void MainWindow::wireEditorSignals(CodeEditor* ed) {
    connect(ed, &CodeEditor::dirtyStateChanged, this, [this, ed](bool) {
        updateTabAppearance(ed);
        if (ed == currentEditor()) updateUiForCurrentTab();
    });
    connect(ed, &CodeEditor::cursorPositionChanged, this, [this, ed]() {
        if (ed == currentEditor()) updateStatusBar();
    });
    connect(ed, &CodeEditor::textChanged, this, [this, ed]() {
        if (ed == currentEditor()) updateStatusBar();
    });
    connect(ed, &CodeEditor::zoomRequested, this, [this](int delta) {
        m_fontSize = qBound(7, m_fontSize + delta, 32);
        applySettingsToAllEditors();
    });
    connect(ed, &CodeEditor::scrollChanged, this, [this, ed](int value, bool vertical) {
        syncScrollFrom(ed, value, vertical);
    });
    connect(ed, &CodeEditor::overwriteModeChanged, this, [this, ed](bool) {
        if (ed == currentEditor()) updateStatusBar();
    });
}

void MainWindow::syncScrollFrom(CodeEditor* source, int value, bool vertical) {
    if (!m_syncScroll || m_syncingScroll || !m_secondaryTabs->isVisible()) return;
    auto* left = qobject_cast<CodeEditor*>(m_primaryTabs->currentWidget());
    auto* right = qobject_cast<CodeEditor*>(m_secondaryTabs->currentWidget());
    if (!left || !right) return;

    CodeEditor* target = (source == left) ? right : (source == right ? left : nullptr);
    if (!target) return;

    m_syncingScroll = true;
    if (vertical) target->verticalScrollBar()->setValue(value);
    else target->horizontalScrollBar()->setValue(value);
    m_syncingScroll = false;
}

void MainWindow::toggleDualView(bool enabled) {
    if (enabled) {
        m_secondaryTabs->setVisible(true);
        if (m_secondaryTabs->count() == 0) {
            if (m_primaryTabs->count() >= 2) {
                moveTabToOtherView(m_primaryTabs, m_primaryTabs->currentIndex());
            } else {
                newTab(false, m_secondaryTabs);
            }
        }
        const int half = qMax(300, width() / 2);
        m_splitter->setSizes({half, half});
    } else {
        while (m_secondaryTabs->count() > 0) {
            auto* ed = editorAt(m_secondaryTabs, 0);
            const QString text = m_secondaryTabs->tabText(0);
            const QIcon icon = m_secondaryTabs->tabIcon(0);
            const QString tip = m_secondaryTabs->tabToolTip(0);
            m_secondaryTabs->removeTab(0);
            const int idx = m_primaryTabs->addTab(ed, icon, text);
            m_primaryTabs->setTabToolTip(idx, tip);
        }
        m_secondaryTabs->setVisible(false);
        m_activePane = m_primaryTabs;
        clearAllDiffHighlights();
    }
    updateUiForCurrentTab();
}

void MainWindow::moveTabToOtherView(QTabWidget* sourcePane, int index) {
    auto* ed = editorAt(sourcePane, index);
    if (!ed) return;
    QTabWidget* dest = otherPane(sourcePane);
    const QString text = sourcePane->tabText(index);
    const QIcon icon = sourcePane->tabIcon(index);
    const QString tip = sourcePane->tabToolTip(index);

    sourcePane->removeTab(index);
    dest->setVisible(true);
    const int newIdx = dest->addTab(ed, icon, text);
    dest->setTabToolTip(newIdx, tip);
    dest->setCurrentIndex(newIdx);
    m_activePane = dest;

    collapseEmptySecondaryPane();
    if (m_actDualView) m_actDualView->setChecked(m_secondaryTabs->isVisible());
    if (m_primaryTabs->count() == 0 && m_secondaryTabs->count() == 0) {
        newTab(false, m_primaryTabs);
    }
    ed->setFocus();
    updateUiForCurrentTab();
}

void MainWindow::cloneTabToOtherView(QTabWidget* sourcePane, int index) {
    auto* ed = editorAt(sourcePane, index);
    if (!ed) return;
    QTabWidget* dest = otherPane(sourcePane);
    dest->setVisible(true);
    if (m_actDualView) m_actDualView->setChecked(true);

    auto* clone = new CodeEditor(this);
    clone->setDisplayTitle(ed->displayTitle());
    clone->setFilePath(ed->filePath());
    clone->setWordWrapEnabled(m_wordWrap);
    clone->setShowWhitespace(m_showWhitespace);
    clone->setShowLineNumbers(m_showLineNumbers);
    clone->setTabWidthChars(m_tabSize, m_useSpaces);
    clone->applyTheme(m_darkMode, m_fontSize);
    clone->setEncoding(ed->encoding(), true);
    clone->setEol(ed->eol(), true);
    clone->setLanguageId(ed->languageId());
    clone->setPlainText(ed->toPlainText());
    clone->markSaved();
    wireEditorSignals(clone);

    const int newIdx = dest->addTab(clone, floppyIcon(false, false, false, {}), clone->displayTitle());
    dest->setTabToolTip(newIdx, clone->filePath().isEmpty() ? clone->displayTitle() : clone->filePath());
    dest->setCurrentIndex(newIdx);
    m_activePane = dest;
    clone->setFocus();
    updateUiForCurrentTab();
}

void MainWindow::togglePinTab(QTabWidget* pane, int index) {
    auto* ed = editorAt(pane, index);
    if (!ed) return;
    const bool newPinned = !ed->isPinned();
    ed->setPinned(newPinned);

    if (newPinned) {
        int insertPos = 0;
        for (int i = 0; i < pane->count(); ++i) {
            auto* other = editorAt(pane, i);
            if (other && other != ed && other->isPinned()) ++insertPos;
        }
        if (index != insertPos) pane->tabBar()->moveTab(index, insertPos);
    }
    updateTabAppearance(ed);
}

void MainWindow::compareDualViews() {
    if (!m_secondaryTabs->isVisible()) {
        toggleDualView(true);
        if (m_actDualView) m_actDualView->setChecked(true);
    }
    auto* left = qobject_cast<CodeEditor*>(m_primaryTabs->currentWidget());
    auto* right = qobject_cast<CodeEditor*>(m_secondaryTabs->currentWidget());
    if (!left || !right) {
        statusBar()->showMessage(QStringLiteral("请先在左右双视图中各打开一个文件再对比"), 3000);
        return;
    }

    const QStringList lLines = splitLines(left->toPlainText());
    const QStringList rLines = splitLines(right->toPlainText());
    const int maxLines = qMax(lLines.size(), rLines.size());

    QSet<int> leftDiff;
    QSet<int> rightDiff;
    int diffCount = 0;

    for (int i = 0; i < maxLines; ++i) {
        const bool hasL = i < lLines.size();
        const bool hasR = i < rLines.size();
        if (!hasL || !hasR || lLines.at(i) != rLines.at(i)) {
            if (hasL) leftDiff.insert(i);
            if (hasR) rightDiff.insert(i);
            ++diffCount;
        }
    }

    left->setDiffHighlightLines(leftDiff, QColor(0xFF, 0xE6, 0xE6), QColor(0x5A, 0x24, 0x24));
    right->setDiffHighlightLines(rightDiff, QColor(0xE6, 0xFF, 0xE6), QColor(0x21, 0x4A, 0x28));

    if (diffCount == 0) {
        QMessageBox::information(this, QStringLiteral("对比结果"), QStringLiteral("左右两个文件的内容完全一致！"));
    } else {
        statusBar()->showMessage(QStringLiteral("对比完成：共发现 %1 行差异（已高亮显示）").arg(diffCount), 5000);
    }
}

void MainWindow::clearAllDiffHighlights() {
    for (CodeEditor* ed : allEditors()) ed->clearDiffHighlights();
    statusBar()->showMessage(QStringLiteral("已清除差异高亮"), 2500);
}

void MainWindow::newTab(bool withWelcome, QTabWidget* targetPane) {
    QTabWidget* pane = targetPane ? targetPane : activePane();
    auto* ed = new CodeEditor(this);
    const QString title = QStringLiteral("新文件 %1").arg(m_newFileSeq++);
    ed->setDisplayTitle(title);
    ed->setWordWrapEnabled(m_wordWrap);
    ed->setShowWhitespace(m_showWhitespace);
    ed->setShowLineNumbers(m_showLineNumbers);
    ed->setTabWidthChars(m_tabSize, m_useSpaces);
    ed->applyTheme(m_darkMode, m_fontSize);

    if (withWelcome) {
        ed->setPlainText(kWelcomeText);
        ed->setLanguageId(QStringLiteral("cpp"));
        ed->markSaved();
        m_isInitialWelcomeTab = true;
    } else {
        m_isInitialWelcomeTab = false;
    }

    wireEditorSignals(ed);

    const int idx = pane->addTab(ed, floppyIcon(false, false, false, {}), title);
    pane->setCurrentIndex(idx);
    m_activePane = pane;
    ed->setFocus();
}

void MainWindow::openFilesDialog() {
    const QStringList paths = QFileDialog::getOpenFileNames(
        this,
        QStringLiteral("打开文件"),
        m_workspaceRoot,
        QStringLiteral("所有文件 (*);;代码与文本 (*.txt *.md *.cpp *.c *.h *.hpp *.py *.js *.ts *.json *.xml *.html *.css *.rs *.go *.java *.sql *.yml *.yaml *.cmake *.sh *.ps1 *.ini)")
    );
    for (const QString& path : paths) {
        openFilePath(path, true, activePane());
    }
}

void MainWindow::openFolderDialog() {
    const QString dir = QFileDialog::getExistingDirectory(this, QStringLiteral("打开文件夹作为工作区"), m_workspaceRoot);
    if (dir.isEmpty()) return;
    m_workspaceRoot = dir;
    m_fsModel->setRootPath(dir);
    m_treeView->setRootIndex(m_fsModel->index(dir));
    m_sidebarDock->setVisible(true);
}

CodeEditor* MainWindow::openFilePath(const QString& filePath, bool replaceWelcomeIfPristine, QTabWidget* targetPane) {
    QTabWidget* existingPane = nullptr;
    int existingIdx = -1;
    if (findTabByPath(filePath, &existingPane, &existingIdx)) {
        existingPane->setCurrentIndex(existingIdx);
        m_activePane = existingPane;
        updateUiForCurrentTab();
        return editorAt(existingPane, existingIdx);
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::critical(this, QStringLiteral("打开文件失败"),
                              QStringLiteral("无法打开文件：\n%1\n\n%2").arg(filePath, file.errorString()));
        return nullptr;
    }
    const QByteArray bytes = file.readAll();
    file.close();

    const EncodingId enc = detectEncoding(bytes);
    const QString decoded = decodeBytes(bytes, enc);
    const EolType eol = detectEol(decoded);
    const QString lfContent = normalizeToLf(decoded);
    const QFileInfo fi(filePath);

    QTabWidget* pane = targetPane ? targetPane : activePane();
    CodeEditor* target = nullptr;
    if (replaceWelcomeIfPristine && m_isInitialWelcomeTab &&
        m_primaryTabs->count() == 1 && m_secondaryTabs->count() == 0) {
        auto* first = editorAt(m_primaryTabs, 0);
        if (first && first->filePath().isEmpty() && !first->isTabDirty()) {
            target = first;
            pane = m_primaryTabs;
            m_isInitialWelcomeTab = false;
        }
    }
    if (!target) {
        newTab(false, pane);
        target = editorAt(pane, pane->currentIndex());
    }

    target->setFilePath(filePath);
    target->setDisplayTitle(fi.fileName());
    target->setEncoding(enc, true);
    target->setEol(eol, true);
    target->setLanguageId(detectLanguageId(fi.fileName()));
    target->setPlainText(lfContent);
    target->markSaved();

    watchFilePath(filePath);
    addRecentFile(filePath);
    updateTabAppearance(target);
    pane->setCurrentWidget(target);
    m_activePane = pane;
    updateUiForCurrentTab();
    return target;
}

bool MainWindow::saveEditor(CodeEditor* editor, bool forceSaveAs) {
    if (!editor) return false;
    const QString oldPath = editor->filePath();
    QString targetPath = oldPath;
    if (targetPath.isEmpty() || forceSaveAs) {
        const QString suggested = targetPath.isEmpty() ? editor->displayTitle() + QStringLiteral(".txt") : targetPath;
        targetPath = QFileDialog::getSaveFileName(
            this,
            QStringLiteral("另存为"),
            suggested,
            QStringLiteral("所有文件 (*);;文本文件 (*.txt);;Markdown (*.md);;C/C++ (*.cpp *.h);;Python (*.py);;JSON (*.json)")
        );
        if (targetPath.isEmpty()) return false;
    }

    unwatchFilePath(oldPath);
    unwatchFilePath(targetPath);

    const QString withEol = applyEol(editor->toPlainText(), editor->eol());
    const QByteArray bytes = encodeString(withEol, editor->encoding());

    QFile file(targetPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        watchFilePath(oldPath);
        QMessageBox::critical(this, QStringLiteral("保存失败"),
                              QStringLiteral("无法保存文件：\n%1\n\n%2").arg(targetPath, file.errorString()));
        return false;
    }
    if (file.write(bytes) != bytes.size()) {
        watchFilePath(oldPath);
        QMessageBox::critical(this, QStringLiteral("保存失败"),
                              QStringLiteral("写入文件时出错：\n%1").arg(file.errorString()));
        return false;
    }
    file.close();

    const QFileInfo fi(targetPath);
    const bool renamed = (oldPath != targetPath);
    editor->setFilePath(targetPath);
    editor->setDisplayTitle(fi.fileName());
    if (renamed) {
        editor->setLanguageId(detectLanguageId(fi.fileName()));
    }
    editor->markSaved();
    watchFilePath(targetPath);
    addRecentFile(targetPath);
    updateTabAppearance(editor);
    if (editor == currentEditor()) updateUiForCurrentTab();
    return true;
}

bool MainWindow::saveCopyAs(CodeEditor* editor) {
    if (!editor) return false;
    const QString suggested = editor->filePath().isEmpty()
                                  ? editor->displayTitle() + QStringLiteral(".txt")
                                  : editor->filePath();
    const QString targetPath = QFileDialog::getSaveFileName(
        this, QStringLiteral("拷贝另存为"), suggested, QStringLiteral("所有文件 (*);;文本文件 (*.txt)")
    );
    if (targetPath.isEmpty()) return false;

    const QByteArray bytes = encodeString(applyEol(editor->toPlainText(), editor->eol()), editor->encoding());
    QFile file(targetPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate) || file.write(bytes) != bytes.size()) {
        QMessageBox::critical(this, QStringLiteral("拷贝另存为失败"), file.errorString());
        return false;
    }
    file.close();
    return true;
}

void MainWindow::renameEditor(CodeEditor* editor) {
    if (!editor) return;

    if (editor->filePath().isEmpty()) {
        bool ok = false;
        const QString newTitle = QInputDialog::getText(
            this, QStringLiteral("重命名标签"), QStringLiteral("新的标签名称："),
            QLineEdit::Normal, editor->displayTitle(), &ok
        ).trimmed();
        if (ok && !newTitle.isEmpty()) {
            editor->setDisplayTitle(newTitle);
            updateTabAppearance(editor);
            if (editor == currentEditor()) updateUiForCurrentTab();
        }
        return;
    }

    const QFileInfo fi(editor->filePath());
    bool ok = false;
    const QString newName = QInputDialog::getText(
        this, QStringLiteral("重命名文件"), QStringLiteral("新的文件名："),
        QLineEdit::Normal, fi.fileName(), &ok
    ).trimmed();
    if (!ok || newName.isEmpty() || newName == fi.fileName()) return;

    const QString newPath = fi.dir().filePath(newName);
    if (QFileInfo::exists(newPath)) {
        QMessageBox::warning(this, QStringLiteral("重命名失败"), QStringLiteral("目标文件已存在：\n%1").arg(newPath));
        return;
    }

    unwatchFilePath(editor->filePath());
    if (!QFile::rename(editor->filePath(), newPath)) {
        watchFilePath(editor->filePath());
        QMessageBox::critical(this, QStringLiteral("重命名失败"), QStringLiteral("无法重命名文件：\n%1").arg(newPath));
        return;
    }

    editor->setFilePath(newPath);
    editor->setDisplayTitle(QFileInfo(newPath).fileName());
    editor->setLanguageId(detectLanguageId(editor->displayTitle()));
    watchFilePath(newPath);
    addRecentFile(newPath);
    updateTabAppearance(editor);
    if (editor == currentEditor()) updateUiForCurrentTab();
}

void MainWindow::moveFileToTrash(QTabWidget* pane, int index) {
    auto* ed = editorAt(pane, index);
    if (!ed || ed->filePath().isEmpty()) return;

    const QString fp = ed->filePath();
    const auto btn = QMessageBox::warning(
        this,
        QStringLiteral("移至回收站"),
        QStringLiteral("确定要将以下文件移至回收站吗？\n\n%1").arg(fp),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );
    if (btn != QMessageBox::Yes) return;

    unwatchFilePath(fp);
    if (!QFile::moveToTrash(fp)) {
        watchFilePath(fp);
        QMessageBox::critical(this, QStringLiteral("删除失败"), QStringLiteral("无法将文件移至回收站：\n%1").arg(fp));
        return;
    }

    ed->markSaved();
    closeTabInPane(pane, index, true);
}

void MainWindow::printEditor(CodeEditor* editor) {
    if (!editor) return;
    QPrinter printer(QPrinter::HighResolution);
    QPrintDialog dlg(&printer, this);
    dlg.setWindowTitle(QStringLiteral("打印 - %1").arg(editor->displayTitle()));
    if (dlg.exec() == QDialog::Accepted) {
        editor->print(&printer);
    }
}

void MainWindow::openWithDefaultApp(const QString& filePath) {
    QDesktopServices::openUrl(QUrl::fromLocalFile(filePath));
}

void MainWindow::revealFolder(const QString& filePath) {
    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(filePath).absolutePath()));
}

bool MainWindow::saveCurrentTab() {
    return saveEditor(currentEditor(), false);
}

bool MainWindow::saveCurrentTabAs() {
    return saveEditor(currentEditor(), true);
}

void MainWindow::saveAllTabs() {
    for (CodeEditor* ed : allEditors()) {
        if (ed->isTabDirty() || ed->filePath().isEmpty()) saveEditor(ed, false);
    }
}

bool MainWindow::closeTabInPane(QTabWidget* pane, int index, bool forceIfPinned) {
    auto* ed = editorAt(pane, index);
    if (!ed) return true;
    if (ed->isPinned() && !forceIfPinned) {
        statusBar()->showMessage(QStringLiteral("标签 \"%1\" 已固定，请先取消固定后再关闭").arg(ed->displayTitle()), 2500);
        return false;
    }

    if (ed->isTabDirty()) {
        pane->setCurrentIndex(index);
        m_activePane = pane;
        const auto btn = QMessageBox::question(
            this,
            QStringLiteral("保存"),
            QStringLiteral("是否保存文件 \"%1\"？").arg(ed->displayTitle()),
            QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel,
            QMessageBox::Yes
        );
        if (btn == QMessageBox::Cancel) return false;
        if (btn == QMessageBox::Yes && !saveEditor(ed, false)) return false;
    }

    if (!ed->filePath().isEmpty()) {
        const QString fp = ed->filePath();
        unwatchFilePath(fp);
        m_closedFiles.removeAll(fp);
        m_closedFiles.prepend(fp);
        while (m_closedFiles.size() > kMaxClosedFiles) m_closedFiles.removeLast();
        if (m_actReopenClosed) m_actReopenClosed->setEnabled(true);
    }

    pane->removeTab(index);
    ed->deleteLater();
    collapseEmptySecondaryPane();

    if (m_primaryTabs->count() == 0 && m_secondaryTabs->count() == 0) {
        newTab(false, m_primaryTabs);
    }
    updateUiForCurrentTab();
    return true;
}

void MainWindow::closeOtherTabsInPane(QTabWidget* pane, int keepIndex) {
    auto* keep = editorAt(pane, keepIndex);
    if (!keep) return;
    for (int i = pane->count() - 1; i >= 0; --i) {
        auto* ed = editorAt(pane, i);
        if (ed && ed != keep && !ed->isPinned()) {
            if (!closeTabInPane(pane, i)) return;
        }
    }
}

void MainWindow::closeTabsLeftOf(QTabWidget* pane, int index) {
    for (int i = index - 1; i >= 0; --i) {
        auto* ed = editorAt(pane, i);
        if (ed && !ed->isPinned()) {
            if (!closeTabInPane(pane, i)) return;
        }
    }
}

void MainWindow::closeTabsRightOf(QTabWidget* pane, int index) {
    for (int i = pane->count() - 1; i > index; --i) {
        auto* ed = editorAt(pane, i);
        if (ed && !ed->isPinned()) {
            if (!closeTabInPane(pane, i)) return;
        }
    }
}

void MainWindow::closeUnmodifiedTabsInPane(QTabWidget* pane) {
    for (int i = pane->count() - 1; i >= 0; --i) {
        auto* ed = editorAt(pane, i);
        if (ed && !ed->isPinned() && !ed->isTabDirty()) {
            if (!closeTabInPane(pane, i)) return;
        }
    }
}

void MainWindow::closeAllTabs() {
    for (QTabWidget* pane : {m_secondaryTabs, m_primaryTabs}) {
        for (int i = pane->count() - 1; i >= 0; --i) {
            auto* ed = editorAt(pane, i);
            if (ed && !ed->isPinned()) {
                if (!closeTabInPane(pane, i)) return;
            }
        }
    }
}

void MainWindow::restoreLastClosedFile() {
    while (!m_closedFiles.isEmpty()) {
        const QString fp = m_closedFiles.takeFirst();
        if (m_actReopenClosed) m_actReopenClosed->setEnabled(!m_closedFiles.isEmpty());
        if (QFileInfo::exists(fp)) {
            openFilePath(fp, true, activePane());
            return;
        }
    }
}

void MainWindow::reloadCurrentFile(EncodingId forcedEncoding, bool useForced) {
    auto* ed = currentEditor();
    if (!ed || ed->filePath().isEmpty()) return;

    if (ed->isTabDirty()) {
        const auto btn = QMessageBox::warning(
            this,
            QStringLiteral("重新加载"),
            QStringLiteral("文件 \"%1\" 有未保存的更改，重新加载将丢弃这些修改。是否继续？").arg(ed->displayTitle()),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No
        );
        if (btn != QMessageBox::Yes) return;
    }

    QFile file(ed->filePath());
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::critical(this, QStringLiteral("重新加载失败"), file.errorString());
        return;
    }
    const QByteArray bytes = file.readAll();
    file.close();

    const EncodingId enc = useForced ? forcedEncoding : detectEncoding(bytes);
    const QString decoded = decodeBytes(bytes, enc);
    const EolType eol = detectEol(decoded);

    ed->setEncoding(enc, true);
    ed->setEol(eol, true);
    ed->setPlainText(normalizeToLf(decoded));
    ed->markSaved();
    updateUiForCurrentTab();
}

void MainWindow::openFindDialog(int mode) {
    QString sel;
    if (auto* ed = currentEditor()) {
        sel = ed->textCursor().selectedText();
        if (sel.contains(QChar::ParagraphSeparator) || sel.contains(QLatin1Char('\n'))) sel.clear();
    }
    m_findDialog->openMode(mode, sel);
}

QRegularExpression MainWindow::buildRegex(const FindQueryOptions& opts, QString* errorOut) const {
    if (opts.query.isEmpty()) {
        if (errorOut) *errorOut = QStringLiteral("请输入查找内容");
        return {};
    }
    QString pattern = opts.regex ? opts.query : QRegularExpression::escape(opts.query);
    if (opts.wholeWord) pattern = QStringLiteral("\\b(?:%1)\\b").arg(pattern);
    QRegularExpression::PatternOptions flags = QRegularExpression::NoPatternOption;
    if (!opts.matchCase) flags |= QRegularExpression::CaseInsensitiveOption;

    QRegularExpression re(pattern, flags);
    if (!re.isValid()) {
        if (errorOut) *errorOut = QStringLiteral("正则表达式错误：") + re.errorString();
        return {};
    }
    return re;
}

bool MainWindow::searchInEditor(CodeEditor* editor, const FindQueryOptions& opts, bool backward, QString* statusOut) {
    QString err;
    const QRegularExpression re = buildRegex(opts, &err);
    if (!re.isValid()) {
        if (statusOut) *statusOut = err;
        return false;
    }

    QTextDocument::FindFlags flags;
    if (backward) flags |= QTextDocument::FindBackward;

    QTextCursor found = editor->document()->find(re, editor->textCursor(), flags);
    if (found.isNull() && opts.wrapAround) {
        QTextCursor wrapCursor(editor->document());
        if (backward) wrapCursor.movePosition(QTextCursor::End);
        else wrapCursor.movePosition(QTextCursor::Start);
        found = editor->document()->find(re, wrapCursor, flags);
    }

    if (found.isNull()) {
        if (statusOut) *statusOut = QStringLiteral("未找到 \"%1\"").arg(opts.query);
        return false;
    }
    editor->setTextCursor(found);
    editor->centerCursor();
    if (statusOut) *statusOut = QStringLiteral("第 %1 行找到匹配").arg(found.blockNumber() + 1);
    return true;
}

void MainWindow::handleFindNext(const FindQueryOptions& opts) {
    auto* ed = currentEditor();
    if (!ed) return;
    if (opts.query.isEmpty()) { openFindDialog(0); return; }
    QString msg;
    searchInEditor(ed, opts, false, &msg);
    m_findDialog->setStatusMessage(msg);
}

void MainWindow::handleFindPrev(const FindQueryOptions& opts) {
    auto* ed = currentEditor();
    if (!ed) return;
    if (opts.query.isEmpty()) { openFindDialog(0); return; }
    QString msg;
    searchInEditor(ed, opts, true, &msg);
    m_findDialog->setStatusMessage(msg);
}

void MainWindow::handleCount(const FindQueryOptions& opts) {
    auto* ed = currentEditor();
    if (!ed) return;
    QString err;
    const QRegularExpression re = buildRegex(opts, &err);
    if (!re.isValid()) { m_findDialog->setStatusMessage(err); return; }
    int count = 0;
    QTextCursor c(ed->document());
    while (!(c = ed->document()->find(re, c)).isNull()) {
        ++count;
        if (count > 500000) break;
    }
    m_findDialog->setStatusMessage(QStringLiteral("计数：在当前文件中找到 %1 处匹配").arg(count));
}

void MainWindow::handleFindInAllOpen(const FindQueryOptions& opts) {
    QString err;
    const QRegularExpression re = buildRegex(opts, &err);
    if (!re.isValid()) { m_findDialog->setStatusMessage(err); return; }

    m_searchTree->clear();
    m_searchHits.clear();
    int totalHits = 0;
    int matchedFiles = 0;

    for (CodeEditor* ed : allEditors()) {
        QList<QTreeWidgetItem*> fileChildren;
        QTextCursor c(ed->document());
        while (!(c = ed->document()->find(re, c)).isNull()) {
            const int lineNo = c.blockNumber() + 1;
            const QString preview = c.block().text().trimmed().left(160);
            const int hitIndex = static_cast<int>(m_searchHits.size());
            m_searchHits.append({QPointer<CodeEditor>(ed), c.selectionStart(), c.selectionEnd() - c.selectionStart()});

            auto* child = new QTreeWidgetItem();
            child->setText(0, QStringLiteral("  第 %1 行: %2").arg(lineNo).arg(preview));
            child->setData(0, Qt::UserRole, hitIndex);
            fileChildren.append(child);
            ++totalHits;
            if (totalHits > 50000) break;
        }

        if (!fileChildren.isEmpty()) {
            ++matchedFiles;
            const QString label = ed->filePath().isEmpty() ? ed->displayTitle() : ed->filePath();
            auto* rootItem = new QTreeWidgetItem(m_searchTree);
            rootItem->setText(0, QStringLiteral("%1 (%2 处命中)").arg(label).arg(fileChildren.size()));
            rootItem->setData(0, Qt::UserRole, -1);
            rootItem->addChildren(fileChildren);
            rootItem->setExpanded(true);
        }
        if (totalHits > 50000) break;
    }

    const QString summary = QStringLiteral("查找 \"%1\"：在 %2 个已打开文件中找到 %3 处命中")
                                .arg(opts.query).arg(matchedFiles).arg(totalHits);
    m_searchSummary->setText(summary);
    m_findDialog->setStatusMessage(summary);
    m_searchDock->setVisible(true);
    m_searchDock->raise();
}

void MainWindow::onSearchResultActivated(QTreeWidgetItem* item, int /*column*/) {
    if (!item) return;
    const QVariant var = item->data(0, Qt::UserRole);
    if (!var.isValid()) return;
    const int hitIndex = var.toInt();
    if (hitIndex < 0 || hitIndex >= m_searchHits.size()) return;

    const SearchHit hit = m_searchHits.at(hitIndex);
    if (!hit.editor) return;

    QTabWidget* pane = nullptr;
    int tabIdx = -1;
    if (!locateEditor(hit.editor.data(), &pane, &tabIdx)) return;

    pane->setCurrentIndex(tabIdx);
    m_activePane = pane;
    QTextCursor c = hit.editor->textCursor();
    c.setPosition(hit.pos);
    c.setPosition(hit.pos + hit.length, QTextCursor::KeepAnchor);
    hit.editor->setTextCursor(c);
    hit.editor->centerCursor();
    hit.editor->setFocus();
    updateUiForCurrentTab();
}

void MainWindow::handleReplace(const FindQueryOptions& opts) {
    auto* ed = currentEditor();
    if (!ed) return;
    QString err;
    const QRegularExpression re = buildRegex(opts, &err);
    if (!re.isValid()) { m_findDialog->setStatusMessage(err); return; }
    QTextCursor c = ed->textCursor();
    if (c.hasSelection()) {
        const QString sel = c.selectedText();
        const QRegularExpressionMatch m = re.match(sel);
        if (m.hasMatch() && m.capturedStart() == 0 && m.capturedLength() == sel.size()) {
            QString rep = opts.replacement;
            if (opts.regex) {
                QString copy = sel;
                rep = copy.replace(re, opts.replacement);
            }
            c.insertText(rep);
        }
    }
    QString msg;
    if (searchInEditor(ed, opts, false, &msg)) m_findDialog->setStatusMessage(QStringLiteral("已替换 1 处并定位到下一处"));
    else m_findDialog->setStatusMessage(QStringLiteral("已替换完成，无更多匹配"));
}

void MainWindow::handleReplaceAll(const FindQueryOptions& opts) {
    auto* ed = currentEditor();
    if (!ed) return;
    QString err;
    const QRegularExpression re = buildRegex(opts, &err);
    if (!re.isValid()) { m_findDialog->setStatusMessage(err); return; }
    int count = 0;
    QTextCursor c(ed->document());
    c.beginEditBlock();
    while (!(c = ed->document()->find(re, c)).isNull()) {
        if (opts.regex) {
            QString matched = c.selectedText();
            c.insertText(matched.replace(re, opts.replacement));
        } else {
            c.insertText(opts.replacement);
        }
        ++count;
        if (count > 500000) break;
    }
    c.endEditBlock();
    m_findDialog->setStatusMessage(
        count > 0 ? QStringLiteral("已全部替换 %1 处匹配").arg(count)
                  : QStringLiteral("未找到可替换的 \"%1\"").arg(opts.query)
    );
}

void MainWindow::goToLineDialog() {
    auto* ed = currentEditor();
    if (!ed) return;
    const int maxLine = qMax(1, ed->document()->blockCount());
    bool ok = false;
    const int line = QInputDialog::getInt(
        this, QStringLiteral("跳转到行"), QStringLiteral("目标行号 (1 - %1):").arg(maxLine),
        ed->textCursor().blockNumber() + 1, 1, maxLine, 1, &ok
    );
    if (ok) ed->goToLine(line);
}

void MainWindow::applySettingsToAllEditors() {
    for (CodeEditor* ed : allEditors()) {
        ed->setWordWrapEnabled(m_wordWrap);
        ed->setShowWhitespace(m_showWhitespace);
        ed->setShowLineNumbers(m_showLineNumbers);
        ed->setTabWidthChars(m_tabSize, m_useSpaces);
        ed->applyTheme(m_darkMode, m_fontSize);
    }
}

void MainWindow::updateTabAppearance(CodeEditor* ed) {
    QTabWidget* pane = nullptr;
    int idx = -1;
    if (!locateEditor(ed, &pane, &idx)) return;
    const QString prefix = ed->isPinned() ? QStringLiteral("📌 ") : QString();
    pane->setTabText(idx, prefix + ed->displayTitle());
    pane->setTabIcon(idx, floppyIcon(ed->isTabDirty(), ed->isReadOnly(), ed->isPinned(), ed->tabColor()));
    pane->setTabToolTip(idx, ed->filePath().isEmpty() ? ed->displayTitle() : ed->filePath());
    if (ed->tabColor().isValid()) {
        pane->tabBar()->setTabTextColor(idx, ed->tabColor());
    } else {
        pane->tabBar()->setTabTextColor(idx, QColor());
    }
}

void MainWindow::updateStatusBar() {
    auto* ed = currentEditor();
    if (!ed) return;
    const EditorStats s = ed->stats();
    m_sbLang->setText(findLanguage(ed->languageId()).label);
    m_sbSize->setText(QStringLiteral("长度 : %1   行数 : %2").arg(s.charLength).arg(s.lineCount));
    m_sbPos->setText(QStringLiteral("行 : %1  列 : %2  位置 : %3  选中 : %4 | %5")
                         .arg(s.line).arg(s.col).arg(s.pos).arg(s.selLength).arg(s.selLines));
    m_sbEol->setText(eolLabel(ed->eol()));
    m_sbEncoding->setText(encodingInfo(ed->encoding()).shortLabel);
    if (ed->isReadOnly()) m_sbMode->setText(QStringLiteral("RO"));
    else m_sbMode->setText(ed->overwriteMode() ? QStringLiteral("OVR") : QStringLiteral("INS"));
}

void MainWindow::toggleOverwriteMode() {
    auto* ed = currentEditor();
    if (!ed || ed->isReadOnly()) return;
    ed->setOverwriteMode(!ed->overwriteMode());
    updateStatusBar();
}

void MainWindow::updateWindowTitle() {
    auto* ed = currentEditor();
    if (!ed) {
        setWindowTitle(QStringLiteral("notepad+-"));
        return;
    }
    const QString star = ed->isTabDirty() ? QStringLiteral("*") : QString();
    const QString ro = ed->isReadOnly() ? QStringLiteral(" [只读]") : QString();
    const QString name = ed->filePath().isEmpty() ? ed->displayTitle() : ed->filePath();
    setWindowTitle(QStringLiteral("%1%2%3 - notepad+-").arg(star, name, ro));
}

void MainWindow::updateUiForCurrentTab() {
    updateWindowTitle();
    updateStatusBar();
    auto* ed = currentEditor();
    const bool hasFile = (ed && !ed->filePath().isEmpty());
    if (m_actSave) m_actSave->setEnabled(ed && (ed->isTabDirty() || !hasFile));
    if (m_actReload) m_actReload->setEnabled(hasFile);
    if (m_actOpenFolder) m_actOpenFolder->setEnabled(hasFile);
    if (m_actExternalOpen) m_actExternalOpen->setEnabled(hasFile);
    if (m_actTrash) m_actTrash->setEnabled(hasFile);
    if (m_actReadOnlyBtn && ed) {
        const bool blocked = m_actReadOnlyBtn->blockSignals(true);
        m_actReadOnlyBtn->setChecked(ed->isReadOnly());
        m_actReadOnlyBtn->blockSignals(blocked);
    }
}

void MainWindow::showTabContextMenu(QTabWidget* pane, const QPoint& pos) {
    const int idx = pane->tabBar()->tabAt(pos);
    if (idx < 0) return;
    auto* ed = editorAt(pane, idx);
    if (!ed) return;
    const bool hasFile = !ed->filePath().isEmpty();

    QMenu menu(this);
    QAction* actClose = menu.addAction(toolIcon(ToolIcon::CloseTab, m_darkMode), QStringLiteral("关闭"), this, [this, pane, idx]() { closeTabInPane(pane, idx); });
    actClose->setEnabled(!ed->isPinned());

    QMenu* closeMulti = menu.addMenu(toolIcon(ToolIcon::CloseAll, m_darkMode), QStringLiteral("关闭多个标签页"));
    populateCloseMultipleMenu(closeMulti, pane, idx);

    menu.addAction(toolIcon(ToolIcon::Pin, m_darkMode),
                   ed->isPinned() ? QStringLiteral("取消固定标签页") : QStringLiteral("固定标签页"),
                   this, [this, pane, idx]() { togglePinTab(pane, idx); });
    menu.addSeparator();

    QAction* actSave = menu.addAction(toolIcon(ToolIcon::Save, m_darkMode), QStringLiteral("保存"), this, [this, ed]() { saveEditor(ed, false); });
    actSave->setEnabled(ed->isTabDirty() || !hasFile);
    menu.addAction(toolIcon(ToolIcon::SaveAs, m_darkMode), QStringLiteral("另存为..."), this, [this, ed]() { saveEditor(ed, true); });

    QMenu* openTo = menu.addMenu(toolIcon(ToolIcon::OpenFolder, m_darkMode), QStringLiteral("打开至"));
    openTo->setEnabled(hasFile);
    openTo->addAction(toolIcon(ToolIcon::OpenFolder, m_darkMode), QStringLiteral("打开所在文件夹"), this, [this, ed]() { revealFolder(ed->filePath()); });
    openTo->addAction(toolIcon(ToolIcon::ExternalOpen, m_darkMode), QStringLiteral("使用默认程序打开"), this, [this, ed]() { openWithDefaultApp(ed->filePath()); });

    menu.addAction(toolIcon(ToolIcon::Rename, m_darkMode), QStringLiteral("重命名..."), this, [this, ed]() { renameEditor(ed); });

    QAction* actTrash = menu.addAction(toolIcon(ToolIcon::Trash, m_darkMode), QStringLiteral("移至回收站"), this, [this, pane, idx]() { moveFileToTrash(pane, idx); });
    actTrash->setEnabled(hasFile);

    QAction* actReload = menu.addAction(toolIcon(ToolIcon::Reload, m_darkMode), QStringLiteral("重新加载"), this, [this, pane, idx]() {
        pane->setCurrentIndex(idx);
        m_activePane = pane;
        reloadCurrentFile(EncodingId::Utf8, false);
    });
    actReload->setEnabled(hasFile);

    menu.addAction(toolIcon(ToolIcon::Print, m_darkMode), QStringLiteral("打印..."), this, [this, ed]() { printEditor(ed); });
    menu.addSeparator();

    QAction* actRO = menu.addAction(QStringLiteral("设置为只读（仅本程序中）"));
    actRO->setCheckable(true);
    actRO->setChecked(ed->isReadOnly());
    connect(actRO, &QAction::toggled, this, [this, ed](bool checked) {
        ed->setReadOnly(checked);
        updateTabAppearance(ed);
        if (ed == currentEditor()) updateUiForCurrentTab();
    });
    menu.addSeparator();

    QMenu* copyMenu = menu.addMenu(toolIcon(ToolIcon::Copy, m_darkMode), QStringLiteral("复制到剪贴板"));
    copyMenu->setEnabled(hasFile);
    copyMenu->addAction(toolIcon(ToolIcon::Copy, m_darkMode), QStringLiteral("完整路径"), this, [ed]() {
        QGuiApplication::clipboard()->setText(QDir::toNativeSeparators(ed->filePath()));
    });
    copyMenu->addAction(toolIcon(ToolIcon::Copy, m_darkMode), QStringLiteral("文件名"), this, [ed]() {
        QGuiApplication::clipboard()->setText(QFileInfo(ed->filePath()).fileName());
    });
    copyMenu->addAction(toolIcon(ToolIcon::OpenFolder, m_darkMode), QStringLiteral("所在目录路径"), this, [ed]() {
        QGuiApplication::clipboard()->setText(QDir::toNativeSeparators(QFileInfo(ed->filePath()).absolutePath()));
    });

    QMenu* moveMenu = menu.addMenu(toolIcon(ToolIcon::DualView, m_darkMode), QStringLiteral("移动文档"));
    moveMenu->addAction(toolIcon(ToolIcon::DualView, m_darkMode), QStringLiteral("移动到另一视图"), this, [this, pane, idx]() { moveTabToOtherView(pane, idx); });
    moveMenu->addAction(toolIcon(ToolIcon::SaveCopy, m_darkMode), QStringLiteral("在另一视图中打开副本"), this, [this, pane, idx]() { cloneTabToOtherView(pane, idx); });

    QMenu* colorMenu = menu.addMenu(QStringLiteral("设置标签颜色"));
    const QList<QPair<QString, QColor>> palette = {
        {QStringLiteral("红色"), QColor(0xD9, 0x38, 0x2E)},
        {QStringLiteral("橙色"), QColor(0xE6, 0x7E, 0x22)},
        {QStringLiteral("黄色"), QColor(0xCA, 0x9B, 0x0A)},
        {QStringLiteral("绿色"), QColor(0x1E, 0x8E, 0x3E)},
        {QStringLiteral("蓝色"), QColor(0x1D, 0x6F, 0xD8)},
        {QStringLiteral("紫色"), QColor(0x7E, 0x3A, 0xF2)},
    };
    for (const auto& entry : palette) {
        QPixmap dot(12, 12);
        dot.fill(entry.second);
        colorMenu->addAction(QIcon(dot), entry.first, this, [this, ed, c = entry.second]() {
            ed->setTabColor(c);
            updateTabAppearance(ed);
        });
    }
    colorMenu->addSeparator();
    colorMenu->addAction(QStringLiteral("清除颜色"), this, [this, ed]() {
        ed->setTabColor(QColor());
        updateTabAppearance(ed);
    });

    menu.exec(pane->tabBar()->mapToGlobal(pos));
}

void MainWindow::showEolMenu() {
    auto* ed = currentEditor();
    if (!ed) return;
    QMenu menu(this);
    for (const EolType eol : {EolType::CRLF, EolType::LF, EolType::CR}) {
        QAction* act = menu.addAction(eolLabel(eol));
        act->setCheckable(true);
        act->setChecked(ed->eol() == eol);
        connect(act, &QAction::triggered, this, [this, ed, eol]() {
            ed->setEol(eol, false);
            updateStatusBar();
        });
    }
    menu.exec(m_sbEol->mapToGlobal(QPoint(0, 0)));
}

void MainWindow::showEncodingMenu() {
    auto* ed = currentEditor();
    if (!ed) return;
    QMenu menu(this);
    if (!ed->filePath().isEmpty()) {
        menu.addSection(QStringLiteral("以编码重新加载（解决乱码）"));
        for (const EncodingId id : {EncodingId::Utf8, EncodingId::Utf8Bom, EncodingId::Gbk, EncodingId::Gb18030, EncodingId::Big5, EncodingId::ShiftJis, EncodingId::EucKr, EncodingId::Windows1252}) {
            const auto& info = encodingInfo(id);
            QAction* act = menu.addAction(info.label);
            act->setCheckable(true);
            act->setChecked(ed->encoding() == id);
            act->setEnabled(isCodecAvailable(id));
            connect(act, &QAction::triggered, this, [this, id]() { reloadCurrentFile(id, true); });
        }
    }
    menu.addSection(QStringLiteral("编码字符集（重新加载）"));
    QMap<QString, QMenu*> groupMenus;
    for (const auto& info : supportedEncodings()) {
        if (info.group.isEmpty()) continue;
        QMenu*& gm = groupMenus[info.group];
        if (!gm) gm = menu.addMenu(info.group);
        QAction* act = gm->addAction(info.label);
        act->setCheckable(true);
        act->setChecked(ed->encoding() == info.id);
        act->setEnabled(isCodecAvailable(info.id));
        connect(act, &QAction::triggered, this, [this, ed, id = info.id]() {
            if (!ed->filePath().isEmpty()) reloadCurrentFile(id, true);
            else {
                ed->setEncoding(id, false);
                updateStatusBar();
            }
        });
    }
    menu.addSeparator();
    QMenu* convMenu = menu.addMenu(QStringLiteral("转为编码（保存时生效）"));
    for (const auto& info : supportedEncodings()) {
        QAction* act = convMenu->addAction(info.label);
        act->setEnabled(isCodecAvailable(info.id));
        connect(act, &QAction::triggered, this, [this, ed, id = info.id]() {
            ed->setEncoding(id, false);
            updateStatusBar();
        });
    }
    menu.exec(m_sbEncoding->mapToGlobal(QPoint(0, 0)));
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::MouseButtonPress) {
        auto* me = static_cast<QMouseEvent*>(event);
        QTabWidget* pane = nullptr;
        if (watched == m_primaryTabs->tabBar()) pane = m_primaryTabs;
        else if (watched == m_secondaryTabs->tabBar()) pane = m_secondaryTabs;

        if (pane && me->button() == Qt::MiddleButton) {
            const int idx = pane->tabBar()->tabAt(me->pos());
            if (idx >= 0) {
                closeTabInPane(pane, idx);
                return true;
            }
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasUrls()) event->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent* event) {
    for (const QUrl& url : event->mimeData()->urls()) {
        if (url.isLocalFile()) {
            const QString path = url.toLocalFile();
            if (QFileInfo(path).isFile()) openFilePath(path, true, activePane());
        }
    }
    event->acceptProposedAction();
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (!m_restoreSession) {
        for (QTabWidget* pane : {m_primaryTabs, m_secondaryTabs}) {
            for (int i = 0; i < pane->count(); ++i) {
                auto* ed = editorAt(pane, i);
                if (ed && ed->isTabDirty()) {
                    pane->setCurrentIndex(i);
                    m_activePane = pane;
                    const auto btn = QMessageBox::question(
                        this,
                        QStringLiteral("保存"),
                        QStringLiteral("是否保存文件 \"%1\"？").arg(ed->displayTitle()),
                        QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel,
                        QMessageBox::Yes
                    );
                    if (btn == QMessageBox::Cancel) { event->ignore(); return; }
                    if (btn == QMessageBox::Yes && !saveEditor(ed, false)) { event->ignore(); return; }
                }
            }
        }
    }
    saveSession();
    saveSettings();
    event->accept();
}

} // namespace nppm
