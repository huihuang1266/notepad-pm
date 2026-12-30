#pragma once

#include <QMainWindow>
#include <QPointer>
#include <QRegularExpression>
#include <QString>
#include <QVector>

#include "encoding.hpp"
#include "finddialog.hpp"

class QAction;
class QActionGroup;
class QDockWidget;
class QFileSystemModel;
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
    void saveAllTabs();
    bool closeTabInPane(QTabWidget* pane, int index);
    void closeOtherTabsInPane(QTabWidget* pane, int keepIndex);
    void closeAllTabs();
    void reloadCurrentFile(EncodingId forcedEncoding, bool useForced);

    // Dual view & diff
    void toggleDualView(bool enabled);
    void moveTabToOtherView(QTabWidget* sourcePane, int index);
    void cloneTabToOtherView(QTabWidget* sourcePane, int index);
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

    void updateUiForCurrentTab();
    void showTabContextMenu(QTabWidget* pane, const QPoint& pos);
    void showEolMenu();
    void showEncodingMenu();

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

    void loadSettings();
    void saveSettings();
    void saveSession();
    bool restoreSession();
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

    QIcon floppyIcon(bool dirty) const;
    void refreshToolbarIcons();
    QRegularExpression buildRegex(const FindQueryOptions& opts, QString* errorOut) const;
    bool searchInEditor(CodeEditor* editor, const FindQueryOptions& opts, bool backward, QString* statusOut);
    void syncScrollFrom(CodeEditor* source, int value, bool vertical);

    QSplitter* m_splitter = nullptr;
    QTabWidget* m_primaryTabs = nullptr;
    QTabWidget* m_secondaryTabs = nullptr;
    QTabWidget* m_activePane = nullptr;
    QTimer* m_sessionTimer = nullptr;

    QDockWidget* m_sidebarDock = nullptr;
    QTreeView* m_treeView = nullptr;
    QFileSystemModel* m_fsModel = nullptr;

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
    QLabel* m_sbMode = nullptr;

    // Toggleable actions
    QAction* m_actNew = nullptr;
    QAction* m_actOpen = nullptr;
    QAction* m_actWorkspace = nullptr;
    QAction* m_actSave = nullptr;
    QAction* m_actSaveAll = nullptr;
    QAction* m_actClose = nullptr;
    QAction* m_actUndo = nullptr;
    QAction* m_actRedo = nullptr;
    QAction* m_actFind = nullptr;
    QAction* m_actReplace = nullptr;
    QAction* m_actCompare = nullptr;
    QAction* m_actWordWrap = nullptr;
    QAction* m_actWhitespace = nullptr;
    QAction* m_actLineNumbers = nullptr;
    QAction* m_actSidebar = nullptr;
    QAction* m_actSearchDock = nullptr;
    QAction* m_actDualView = nullptr;
    QAction* m_actSyncScroll = nullptr;
    QAction* m_actDarkMode = nullptr;
    QAction* m_actUseSpaces = nullptr;
    QAction* m_actRestoreSession = nullptr;
    QMenu* m_encodingMenu = nullptr;
    QMenu* m_languageMenu = nullptr;

    // Settings
    bool m_wordWrap = false;
    bool m_showWhitespace = false;
    bool m_showLineNumbers = true;
    bool m_darkMode = false;
    bool m_useSpaces = true;
    bool m_syncScroll = false;
    bool m_syncingScroll = false;
    bool m_restoreSession = true;
    int m_tabSize = 4;
    int m_fontSize = 11;
    QString m_workspaceRoot;

    int m_newFileSeq = 1;
    bool m_isInitialWelcomeTab = false;
};

} // namespace nppm
