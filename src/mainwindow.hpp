#pragma once

#include <QMainWindow>
#include <QRegularExpression>
#include <QString>

#include "encoding.hpp"
#include "finddialog.hpp"

class QAction;
class QActionGroup;
class QDockWidget;
class QFileSystemModel;
class QLabel;
class QMenu;
class QPushButton;
class QTabWidget;
class QTreeView;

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
    void newTab(bool withWelcome = false);
    void openFilesDialog();
    void openFolderDialog();
    bool saveCurrentTab();
    bool saveCurrentTabAs();
    void saveAllTabs();
    bool closeTab(int index);
    void closeOtherTabs(int keepIndex);
    void closeAllTabs();
    void reloadCurrentFile(EncodingId forcedEncoding, bool useForced);

    void openFindDialog(int mode);
    void handleFindNext(const nppm::FindQueryOptions& opts);
    void handleFindPrev(const nppm::FindQueryOptions& opts);
    void handleCount(const nppm::FindQueryOptions& opts);
    void handleReplace(const nppm::FindQueryOptions& opts);
    void handleReplaceAll(const nppm::FindQueryOptions& opts);
    void goToLineDialog();

    void updateUiForCurrentTab();
    void showTabContextMenu(const QPoint& pos);
    void showEolMenu();
    void showEncodingMenu();

private:
    void setupMenus();
    void setupToolbar();
    void setupSidebar();
    void setupStatusBar();
    void loadSettings();
    void saveSettings();

    CodeEditor* currentEditor() const;
    CodeEditor* editorAt(int index) const;
    int findTabByPath(const QString& path) const;
    void openFilePath(const QString& filePath, bool replaceWelcomeIfPristine = false);
    bool saveEditor(CodeEditor* editor, bool forceSaveAs);
    void applySettingsToAllEditors();
    void updateTabAppearance(int index);
    void updateStatusBar();
    void updateWindowTitle();

    QIcon floppyIcon(bool dirty) const;
    QRegularExpression buildRegex(const FindQueryOptions& opts, QString* errorOut) const;
    bool searchInEditor(CodeEditor* editor, const FindQueryOptions& opts, bool backward, QString* statusOut);

    QTabWidget* m_tabs = nullptr;
    QDockWidget* m_sidebarDock = nullptr;
    QTreeView* m_treeView = nullptr;
    QFileSystemModel* m_fsModel = nullptr;
    FindReplaceDialog* m_findDialog = nullptr;

    // Status bar widgets
    QLabel* m_sbLang = nullptr;
    QLabel* m_sbSize = nullptr;
    QPushButton* m_sbPos = nullptr;
    QPushButton* m_sbEol = nullptr;
    QPushButton* m_sbEncoding = nullptr;
    QLabel* m_sbMode = nullptr;

    // Toggleable actions
    QAction* m_actWordWrap = nullptr;
    QAction* m_actWhitespace = nullptr;
    QAction* m_actLineNumbers = nullptr;
    QAction* m_actSidebar = nullptr;
    QAction* m_actDarkMode = nullptr;
    QAction* m_actUseSpaces = nullptr;
    QMenu* m_encodingMenu = nullptr;
    QMenu* m_languageMenu = nullptr;

    // Settings
    bool m_wordWrap = false;
    bool m_showWhitespace = false;
    bool m_showLineNumbers = true;
    bool m_darkMode = false;
    bool m_useSpaces = true;
    int m_tabSize = 4;
    int m_fontSize = 11;
    QString m_workspaceRoot;

    int m_newFileSeq = 1;
    bool m_isInitialWelcomeTab = false;
};

} // namespace nppm
