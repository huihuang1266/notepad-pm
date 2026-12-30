#pragma once

#include <QMainWindow>
#include <QPointer>
#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>

#include "encoding.hpp"
#include "finddialog.hpp"

class QAction;
class QActionGroup;
class QDockWidget;
class QFileSystemModel;
class QFileSystemWatcher;
class QLabel;
class QMenu;
class QPushButton;
class QSplitter;
class QTabWidget;
class QTimer;
class QTreeView;
class QTreeWidget;
class QTreeWidgetItem;

namespace nppm {

class CodeEditor;
class Updater;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(const QStringList& initialFiles = {}, QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    void newTab(bool withWelcome = false, QTabWidget* targetPane = nullptr);
    void openFilesDialog();
    void openFolderDialog();
    bool saveCurrentTab();
    bool saveCurrentTabAs();
    bool saveCopyAs(CodeEditor* editor = nullptr);
    void saveAllTabs();
    void renameEditor(CodeEditor* editor);
    void moveFileToTrash(QTabWidget* pane, int index);
    void printEditor(CodeEditor* editor);
    void openWithDefaultApp(const QString& filePath);
    void revealFolder(const QString& filePath);

    bool closeTabInPane(QTabWidget* pane, int index, bool forceIfPinned = false);
    void closeOtherTabsInPane(QTabWidget* pane, int keepIndex);
    void closeTabsLeftOf(QTabWidget* pane, int index);
    void closeTabsRightOf(QTabWidget* pane, int index);
    void closeUnmodifiedTabsInPane(QTabWidget* pane);
    void closeAllTabs();
    void restoreLastClosedFile();
    void reloadCurrentFile(EncodingId forcedEncoding, bool useForced);

    // Session import/export
    void importSessionDialog();
    void exportSessionDialog();

    // Dual view & diff
    void toggleDualView(bool enabled);
    void moveTabToOtherView(QTabWidget* sourcePane, int index);
    void cloneTabToOtherView(QTabWidget* sourcePane, int index);
    void togglePinTab(QTabWidget* pane, int index);
    void compareDualViews();
    void clearAllDiffHighlights();

    // Find & Replace + Find in All Open Documents
    void openFindDialog(int mode);
    void handleFindNext(const nppm::FindQueryOptions& opts);
    void handleFindPrev(const nppm::FindQueryOptions& opts);
    void handleCount(const nppm::FindQueryOptions& opts);
    void handleFindInAllOpen(const nppm::FindQueryOptions& opts);
    void handleReplace(const nppm::FindQueryOptions& opts);
    void handleReplaceAll(const nppm::FindQueryOptions& opts);
    void goToLineDialog();
    void onSearchResultActivated(QTreeWidgetItem* item, int column);

    // External change watcher
    void onWatchedFileChanged(const QString& path);

    void updateUiForCurrentTab();
    void showTabContextMenu(QTabWidget* pane, const QPoint& pos);
    void showEolMenu();
    void showEncodingMenu();
    void toggleOverwriteMode();

private:
    struct SearchHit {
        QPointer<CodeEditor> editor;
        int pos = 0;
        int length = 0;
    };

    void setupMenus();
    void setupToolbar();
    void setupSidebar();
    void setupSearchDock();
    void setupStatusBar();
    QTabWidget* createTabPane();
    void wireEditorSignals(CodeEditor* ed);
    void rebuildRecentFilesMenu();
    void addRecentFile(const QString& path);
    void watchFilePath(const QString& path);
    void unwatchFilePath(const QString& path);
    void populateCloseMultipleMenu(QMenu* menu, QTabWidget* pane, int refIndex);

    void loadSettings();
    void saveSettings();
    void saveSession();
    bool restoreSession();
    bool saveSessionToFile(const QString& filePath, bool includeBackups);
    bool restoreSessionFromFile(const QString& filePath, bool clearExisting);
    QString sessionFilePath() const;
    QString backupDirPath() const;
    void cleanupUnusedBackups(const QSet<QString>& usedFiles);

    QTabWidget* activePane() const;
    QTabWidget* otherPane(QTabWidget* pane) const;
    QVector<CodeEditor*> allEditors() const;
    CodeEditor* currentEditor() const;
    CodeEditor* editorAt(QTabWidget* pane, int index) const;
    bool locateEditor(CodeEditor* ed, QTabWidget** paneOut, int* indexOut) const;
    bool findTabByPath(const QString& path, QTabWidget** paneOut, int* indexOut) const;
    void collapseEmptySecondaryPane();

    CodeEditor* openFilePath(const QString& filePath, bool replaceWelcomeIfPristine = false, QTabWidget* targetPane = nullptr);
    bool saveEditor(CodeEditor* editor, bool forceSaveAs);
    void applySettingsToAllEditors();
    void updateTabAppearance(CodeEditor* ed);
    void updateStatusBar();
    void updateWindowTitle();

    QIcon floppyIcon(bool dirty, bool readOnly, bool pinned, const QColor& tabColor) const;
    void refreshToolbarIcons();
    QRegularExpression buildRegex(const FindQueryOptions& opts, QString* errorOut) const;
    bool searchInEditor(CodeEditor* editor, const FindQueryOptions& opts, bool backward, QString* statusOut);
    void syncScrollFrom(CodeEditor* source, int value, bool vertical);

    QSplitter* m_splitter = nullptr;
    QTabWidget* m_primaryTabs = nullptr;
    QTabWidget* m_secondaryTabs = nullptr;
    QTabWidget* m_activePane = nullptr;
    QTimer* m_sessionTimer = nullptr;
    QFileSystemWatcher* m_watcher = nullptr;
    Updater* m_updater = nullptr;
    bool m_promptingWatcher = false;

    QDockWidget* m_sidebarDock = nullptr;
    QTreeView* m_treeView = nullptr;
    QFileSystemModel* m_fsModel = nullptr;
    QToolBar* m_mainToolbar = nullptr;
    QAction* m_sbActOpenFolder = nullptr;
    QAction* m_sbActRefresh = nullptr;
    QAction* m_sbActCollapse = nullptr;
    QAction* m_sbActLocate = nullptr;

    QDockWidget* m_searchDock = nullptr;
    QTreeWidget* m_searchTree = nullptr;
    QLabel* m_searchSummary = nullptr;
    QVector<SearchHit> m_searchHits;

    FindReplaceDialog* m_findDialog = nullptr;

    // Status bar widgets
    QLabel* m_sbLang = nullptr;
    QLabel* m_sbSize = nullptr;
    QPushButton* m_sbPos = nullptr;
    QPushButton* m_sbEol = nullptr;
    QPushButton* m_sbEncoding = nullptr;
    QPushButton* m_sbMode = nullptr;

    // Menus & Actions
    QMenu* m_fileMenu = nullptr;
    QMenu* m_recentMenuSeparatorAnchor = nullptr;
    QAction* m_recentInsertBefore = nullptr;
    QList<QAction*> m_recentActions;
    QAction* m_actReopenClosed = nullptr;
    QAction* m_actOpenAllRecent = nullptr;
    QAction* m_actClearRecent = nullptr;

    QAction* m_actNew = nullptr;
    QAction* m_actOpen = nullptr;
    QAction* m_actOpenFolder = nullptr;
    QAction* m_actExternalOpen = nullptr;
    QAction* m_actWorkspace = nullptr;
    QAction* m_actReload = nullptr;
    QAction* m_actSave = nullptr;
    QAction* m_actSaveAs = nullptr;
    QAction* m_actSaveCopy = nullptr;
    QAction* m_actSaveAll = nullptr;
    QAction* m_actRename = nullptr;
    QAction* m_actPrint = nullptr;
    QAction* m_actClose = nullptr;
    QAction* m_actCloseAll = nullptr;
    QAction* m_actTrash = nullptr;
    QAction* m_actSessionImport = nullptr;
    QAction* m_actSessionExport = nullptr;
    QAction* m_actExit = nullptr;

    QAction* m_actUndo = nullptr;
    QAction* m_actRedo = nullptr;
    QAction* m_actCut = nullptr;
    QAction* m_actCopy = nullptr;
    QAction* m_actPaste = nullptr;
    QAction* m_actSelectAll = nullptr;
    QAction* m_actDupLine = nullptr;
    QAction* m_actDelLine = nullptr;
    QAction* m_actSortAsc = nullptr;
    QAction* m_actSortDesc = nullptr;
    QAction* m_actRemoveDupes = nullptr;
    QAction* m_actTrimSpace = nullptr;
    QAction* m_actUpper = nullptr;
    QAction* m_actLower = nullptr;

    QAction* m_actFind = nullptr;
    QAction* m_actFindAllOpen = nullptr;
    QAction* m_actFindNext = nullptr;
    QAction* m_actFindPrev = nullptr;
    QAction* m_actReplace = nullptr;
    QAction* m_actGoToLine = nullptr;

    QAction* m_actCompare = nullptr;
    QAction* m_actClearDiff = nullptr;
    QAction* m_actReadOnlyBtn = nullptr;
    QAction* m_actWordWrap = nullptr;
    QAction* m_actWhitespace = nullptr;
    QAction* m_actLineNumbers = nullptr;
    QAction* m_actSidebar = nullptr;
    QAction* m_actSearchDock = nullptr;
    QAction* m_actDualView = nullptr;
    QAction* m_actSyncScroll = nullptr;
    QAction* m_actZoomIn = nullptr;
    QAction* m_actZoomOut = nullptr;
    QAction* m_actZoomReset = nullptr;
    QAction* m_actDarkMode = nullptr;
    QAction* m_actUseSpaces = nullptr;
    QAction* m_actRestoreSession = nullptr;
    QAction* m_actAutoCheckUpdates = nullptr;
    QAction* m_actCheckUpdates = nullptr;
    QAction* m_actAbout = nullptr;
    QMenu* m_encodingMenu = nullptr;
    QMenu* m_languageMenu = nullptr;

    // Settings & History
    bool m_wordWrap = false;
    bool m_showWhitespace = false;
    bool m_showLineNumbers = true;
    bool m_darkMode = false;
    bool m_useSpaces = true;
    bool m_syncScroll = false;
    bool m_syncingScroll = false;
    bool m_restoreSession = true;
    bool m_autoCheckUpdates = true;
    bool m_sidebarVisible = false;
    int m_toolbarIconSize = 18;
    int m_tabSize = 4;
    int m_fontSize = 11;
    QString m_workspaceRoot;
    QStringList m_recentFiles;
    QStringList m_closedFiles;

    int m_newFileSeq = 1;
    bool m_isInitialWelcomeTab = false;
};

} // namespace nppm
