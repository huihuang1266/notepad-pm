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
#include <QGuiApplication>
#include <QInputDialog>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QStatusBar>
#include <QTabBar>
#include <QTabWidget>
#include <QTextCursor>
#include <QToolBar>
#include <QTreeView>
#include <QUrl>

#include "codeeditor.hpp"
#include "languages.hpp"
#include "styles.hpp"

namespace nppm {

namespace {

const QString kWelcomeText = QStringLiteral(
    "// 欢迎使用 notepad+-（跨平台原生 C++20 / Qt 6 文本编辑器）\n"
    "//\n"
    "// 核心特性：\n"
    "//   1. 纯原生 C++ 编译，支持 Windows / Linux / macOS，启动快、内存占用低\n"
    "//   2. 多标签页编辑（橙色顶部激活条、蓝/红软盘保存图标、中键关闭、右键菜单）\n"
    "//   3. 文件夹作为工作区侧边栏 & 拖拽文件直接打开\n"
    "//   4. 多语言语法高亮、行号、当前行高亮、括号匹配、自动缩进\n"
    "//   5. 查找 / 替换对话框（Ctrl+F / Ctrl+H）：支持正则、大小写、全词、循环查找、计数\n"
    "//   6. 编码自动检测、转换与重新加载（UTF-8 / UTF-8-BOM / UTF-16 / GBK / GB18030 / Big5 等）\n"
    "//   7. 换行符检测与转换（Windows CRLF / Unix LF / Macintosh CR）\n"
    "//   8. 浅色 / 深色主题切换、自动换行、显示空白字符、Ctrl+滚轮缩放、跳转到行（Ctrl+G）\n"
    "\n"
    "#include <iostream>\n"
    "\n"
    "int main() {\n"
    "    std::cout << \"Hello, notepad+-!\" << std::endl;\n"
    "    return 0;\n"
    "}\n"
);

} // namespace

MainWindow::MainWindow(const QStringList& initialFiles, QWidget* parent)
    : QMainWindow(parent) {
    setAcceptDrops(true);
    resize(1280, 820);
    setMinimumSize(720, 460);
    setWindowIcon(QIcon(QStringLiteral(":/icon.png")));

    loadSettings();

    m_tabs = new QTabWidget(this);
    m_tabs->setTabsClosable(true);
    m_tabs->setMovable(true);
    m_tabs->setDocumentMode(true);
    m_tabs->tabBar()->setContextMenuPolicy(Qt::CustomContextMenu);
    m_tabs->tabBar()->installEventFilter(this);
    setCentralWidget(m_tabs);

    setupSidebar();
    setupMenus();
    setupToolbar();
    setupStatusBar();

    qApp->setStyleSheet(appStyleSheet(m_darkMode));

    connect(m_tabs, &QTabWidget::currentChanged, this, [this](int) { updateUiForCurrentTab(); });
    connect(m_tabs, &QTabWidget::tabCloseRequested, this, [this](int idx) { closeTab(idx); });
    connect(m_tabs->tabBar(), &QTabBar::customContextMenuRequested, this, &MainWindow::showTabContextMenu);

    m_findDialog = new FindReplaceDialog(this);
    connect(m_findDialog, &FindReplaceDialog::findNextRequested, this, &MainWindow::handleFindNext);
    connect(m_findDialog, &FindReplaceDialog::findPrevRequested, this, &MainWindow::handleFindPrev);
    connect(m_findDialog, &FindReplaceDialog::countRequested, this, &MainWindow::handleCount);
    connect(m_findDialog, &FindReplaceDialog::replaceRequested, this, &MainWindow::handleReplace);
    connect(m_findDialog, &FindReplaceDialog::replaceAllRequested, this, &MainWindow::handleReplaceAll);

    if (!initialFiles.isEmpty()) {
        for (const QString& path : initialFiles) {
            openFilePath(path, false);
        }
    }
    if (m_tabs->count() == 0) {
        newTab(true);
    }

    updateUiForCurrentTab();
}

void MainWindow::loadSettings() {
    QSettings s(QStringLiteral("notepad+-"), QStringLiteral("notepad+-"));
    m_wordWrap = s.value(QStringLiteral("editor/wordWrap"), false).toBool();
    m_showWhitespace = s.value(QStringLiteral("editor/showWhitespace"), false).toBool();
    m_showLineNumbers = s.value(QStringLiteral("editor/showLineNumbers"), true).toBool();
    m_darkMode = s.value(QStringLiteral("editor/darkMode"), false).toBool();
    m_useSpaces = s.value(QStringLiteral("editor/useSpaces"), true).toBool();
    m_tabSize = s.value(QStringLiteral("editor/tabSize"), 4).toInt();
    m_fontSize = s.value(QStringLiteral("editor/fontSize"), 11).toInt();
    m_workspaceRoot = s.value(QStringLiteral("workspace/root")).toString();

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
    s.setValue(QStringLiteral("editor/tabSize"), m_tabSize);
    s.setValue(QStringLiteral("editor/fontSize"), m_fontSize);
    s.setValue(QStringLiteral("workspace/root"), m_workspaceRoot);
    s.setValue(QStringLiteral("window/geometry"), saveGeometry());
}

void MainWindow::setupSidebar() {
    m_sidebarDock = new QDockWidget(QStringLiteral("文件夹作为工作区"), this);
    m_sidebarDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);

    m_fsModel = new QFileSystemModel(this);
    m_fsModel->setFilter(QDir::AllEntries | QDir::NoDotAndDotDot);

    m_treeView = new QTreeView(m_sidebarDock);
    m_treeView->setModel(m_fsModel);
    m_treeView->setHeaderHidden(true);
    for (int col = 1; col < 4; ++col) {
        m_treeView->hideColumn(col);
    }
    m_sidebarDock->setWidget(m_treeView);
    addDockWidget(Qt::LeftDockWidgetArea, m_sidebarDock);
    m_sidebarDock->setVisible(false);

    if (!m_workspaceRoot.isEmpty() && QDir(m_workspaceRoot).exists()) {
        m_fsModel->setRootPath(m_workspaceRoot);
        m_treeView->setRootIndex(m_fsModel->index(m_workspaceRoot));
    }

    connect(m_treeView, &QTreeView::doubleClicked, this, [this](const QModelIndex& index) {
        if (!m_fsModel->isDir(index)) {
            openFilePath(m_fsModel->filePath(index), true);
        }
    });
}

void MainWindow::setupMenus() {
    // 文件
    QMenu* fileMenu = menuBar()->addMenu(QStringLiteral("文件(&F)"));
    fileMenu->addAction(QStringLiteral("新建(&N)"), QKeySequence::New, this, [this]() { newTab(false); });
    fileMenu->addAction(QStringLiteral("打开(&O)..."), QKeySequence::Open, this, &MainWindow::openFilesDialog);
    fileMenu->addAction(QStringLiteral("打开文件夹作为工作区..."), this, &MainWindow::openFolderDialog);
    fileMenu->addAction(QStringLiteral("从磁盘重新加载"), this, [this]() {
        reloadCurrentFile(EncodingId::Utf8, false);
    });
    fileMenu->addSeparator();
    fileMenu->addAction(QStringLiteral("保存(&S)"), QKeySequence::Save, this, &MainWindow::saveCurrentTab);
    fileMenu->addAction(QStringLiteral("另存为(&A)..."), QKeySequence::SaveAs, this, &MainWindow::saveCurrentTabAs);
    fileMenu->addAction(QStringLiteral("全部保存"), QKeySequence(QStringLiteral("Ctrl+Shift+S")), this, &MainWindow::saveAllTabs);
    fileMenu->addSeparator();
    fileMenu->addAction(QStringLiteral("关闭(&C)"), QKeySequence::Close, this, [this]() { closeTab(m_tabs->currentIndex()); });
    fileMenu->addAction(QStringLiteral("全部关闭"), this, &MainWindow::closeAllTabs);
    fileMenu->addAction(QStringLiteral("在文件管理器中显示"), this, [this]() {
        if (auto* ed = currentEditor(); ed && !ed->filePath().isEmpty()) {
            QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(ed->filePath()).absolutePath()));
        }
    });
    fileMenu->addSeparator();
    fileMenu->addAction(QStringLiteral("退出(&X)"), QKeySequence::Quit, this, &QWidget::close);

    // 编辑
    QMenu* editMenu = menuBar()->addMenu(QStringLiteral("编辑(&E)"));
    editMenu->addAction(QStringLiteral("撤销(&U)"), QKeySequence::Undo, this, [this]() { if (auto* e = currentEditor()) e->undo(); });
    editMenu->addAction(QStringLiteral("重做(&R)"), QKeySequence::Redo, this, [this]() { if (auto* e = currentEditor()) e->redo(); });
    editMenu->addSeparator();
    editMenu->addAction(QStringLiteral("剪切(&T)"), QKeySequence::Cut, this, [this]() { if (auto* e = currentEditor()) e->cut(); });
    editMenu->addAction(QStringLiteral("复制(&C)"), QKeySequence::Copy, this, [this]() { if (auto* e = currentEditor()) e->copy(); });
    editMenu->addAction(QStringLiteral("粘贴(&P)"), QKeySequence::Paste, this, [this]() { if (auto* e = currentEditor()) e->paste(); });
    editMenu->addAction(QStringLiteral("全选(&A)"), QKeySequence::SelectAll, this, [this]() { if (auto* e = currentEditor()) e->selectAll(); });
    editMenu->addSeparator();
    editMenu->addAction(QStringLiteral("复制当前行"), QKeySequence(QStringLiteral("Ctrl+D")), this, [this]() {
        if (auto* e = currentEditor()) e->duplicateCurrentLine();
    });
    editMenu->addAction(QStringLiteral("删除当前行"), QKeySequence(QStringLiteral("Ctrl+Shift+K")), this, [this]() {
        if (auto* e = currentEditor()) e->deleteCurrentLine();
    });
    editMenu->addSeparator();
    editMenu->addAction(QStringLiteral("转为大写"), this, [this]() { if (auto* e = currentEditor()) e->transformSelectionCase(true); });
    editMenu->addAction(QStringLiteral("转为小写"), this, [this]() { if (auto* e = currentEditor()) e->transformSelectionCase(false); });
    editMenu->addAction(QStringLiteral("移除行尾空格"), this, [this]() { if (auto* e = currentEditor()) e->trimTrailingWhitespace(); });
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
    searchMenu->addAction(QStringLiteral("查找(&F)..."), QKeySequence::Find, this, [this]() { openFindDialog(0); });
    searchMenu->addAction(QStringLiteral("替换(&R)..."), QKeySequence::Replace, this, [this]() { openFindDialog(1); });
    searchMenu->addSeparator();
    searchMenu->addAction(QStringLiteral("查找下一个"), QKeySequence(Qt::Key_F3), this, [this]() {
        handleFindNext(m_findDialog->options());
    });
    searchMenu->addAction(QStringLiteral("查找上一个"), QKeySequence(QStringLiteral("Shift+F3")), this, [this]() {
        handleFindPrev(m_findDialog->options());
    });
    searchMenu->addSeparator();
    searchMenu->addAction(QStringLiteral("跳转到行(&G)..."), QKeySequence(QStringLiteral("Ctrl+G")), this, &MainWindow::goToLineDialog);

    // 视图
    QMenu* viewMenu = menuBar()->addMenu(QStringLiteral("视图(&V)"));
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
    m_actSidebar->setChecked(false);
    connect(m_actSidebar, &QAction::toggled, m_sidebarDock, &QDockWidget::setVisible);
    connect(m_sidebarDock, &QDockWidget::visibilityChanged, m_actSidebar, &QAction::setChecked);

    viewMenu->addSeparator();
    viewMenu->addAction(QStringLiteral("放大"), QKeySequence::ZoomIn, this, [this]() {
        m_fontSize = qMin(32, m_fontSize + 1);
        applySettingsToAllEditors();
    });
    viewMenu->addAction(QStringLiteral("缩小"), QKeySequence::ZoomOut, this, [this]() {
        m_fontSize = qMax(7, m_fontSize - 1);
        applySettingsToAllEditors();
    });
    viewMenu->addAction(QStringLiteral("重置缩放"), QKeySequence(QStringLiteral("Ctrl+0")), this, [this]() {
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
        applySettingsToAllEditors();
    });

    // 编码
    m_encodingMenu = menuBar()->addMenu(QStringLiteral("编码(&N)"));
    for (const auto& info : supportedEncodings()) {
        QAction* act = m_encodingMenu->addAction(QStringLiteral("转换为 ") + info.label);
        act->setEnabled(isCodecAvailable(info.id));
        connect(act, &QAction::triggered, this, [this, id = info.id]() {
            if (auto* e = currentEditor()) {
                e->setEncoding(id, false);
                updateStatusBar();
            }
        });
    }
    m_encodingMenu->addSeparator();
    QMenu* reloadEncMenu = m_encodingMenu->addMenu(QStringLiteral("使用编码重新加载"));
    for (const auto& info : supportedEncodings()) {
        QAction* act = reloadEncMenu->addAction(info.label);
        act->setEnabled(isCodecAvailable(info.id));
        connect(act, &QAction::triggered, this, [this, id = info.id]() {
            reloadCurrentFile(id, true);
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

    // 帮助
    QMenu* helpMenu = menuBar()->addMenu(QStringLiteral("帮助(&H)"));
    helpMenu->addAction(QStringLiteral("关于 notepad+-"), this, [this]() {
        QMessageBox::about(
            this,
            QStringLiteral("关于 notepad+-"),
            QStringLiteral(
                "<h3>notepad+- 0.1.0</h3>"
                "<p>跨平台原生 C++20 / Qt 6 文本编辑器（Windows / Linux / macOS）。</p>"
                "<p>本项目源码基于 <b>MIT License</b> 开源。</p>"
                "<p>本应用动态链接 <b>Qt 6</b>（<code>Qt6::Widgets</code> / <code>Qt6::Core5Compat</code>），"
                "遵循 <b>LGPLv3</b> 许可。Qt 源码可在 "
                "<a href=\"https://download.qt.io/official_releases/qt/\">download.qt.io</a> 获取，"
                "详见安装包内的 <code>THIRD_PARTY_LICENSES.md</code> 与 <code>licenses/</code> 目录。</p>"
                "<p style=\"color:#666;\"><small>独立声明：notepad+- 为原创实现，不含 Notepad++ 源码或图标，"
                "与官方 Notepad++ 项目无任何关联、隶属或背书关系。</small></p>"
            )
        );
    });
}

void MainWindow::setupToolbar() {
    QToolBar* tb = addToolBar(QStringLiteral("主工具栏"));
    tb->setMovable(false);
    tb->setToolButtonStyle(Qt::ToolButtonTextOnly);

    tb->addAction(QStringLiteral("新建"), this, [this]() { newTab(false); });
    tb->addAction(QStringLiteral("打开"), this, &MainWindow::openFilesDialog);
    tb->addAction(QStringLiteral("工作区"), this, &MainWindow::openFolderDialog);
    tb->addAction(QStringLiteral("保存"), this, &MainWindow::saveCurrentTab);
    tb->addAction(QStringLiteral("全部保存"), this, &MainWindow::saveAllTabs);
    tb->addAction(QStringLiteral("关闭"), this, [this]() { closeTab(m_tabs->currentIndex()); });
    tb->addSeparator();
    tb->addAction(QStringLiteral("撤销"), this, [this]() { if (auto* e = currentEditor()) e->undo(); });
    tb->addAction(QStringLiteral("重做"), this, [this]() { if (auto* e = currentEditor()) e->redo(); });
    tb->addSeparator();
    tb->addAction(QStringLiteral("查找"), this, [this]() { openFindDialog(0); });
    tb->addAction(QStringLiteral("替换"), this, [this]() { openFindDialog(1); });
    tb->addSeparator();
    tb->addAction(m_actWordWrap);
    tb->addAction(m_actWhitespace);
    tb->addAction(m_actDarkMode);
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
    m_sbEncoding->setMinimumWidth(96);
    connect(m_sbEncoding, &QPushButton::clicked, this, &MainWindow::showEncodingMenu);

    m_sbMode = new QLabel(QStringLiteral("INS"), this);
    m_sbMode->setMinimumWidth(36);
    m_sbMode->setAlignment(Qt::AlignCenter);

    statusBar()->addWidget(m_sbLang);
    statusBar()->addWidget(m_sbSize, 1);
    statusBar()->addPermanentWidget(m_sbPos);
    statusBar()->addPermanentWidget(m_sbEol);
    statusBar()->addPermanentWidget(m_sbEncoding);
    statusBar()->addPermanentWidget(m_sbMode);
}

QIcon MainWindow::floppyIcon(bool dirty) const {
    QPixmap pm(16, 16);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, false);
    const QColor body = dirty ? QColor(0xD9, 0x38, 0x2E) : QColor(0x3A, 0x7B, 0xD5);
    const QColor edge = dirty ? QColor(0x8F, 0x1F, 0x18) : QColor(0x21, 0x4D, 0x8C);
    p.setPen(edge);
    p.setBrush(body);
    p.drawRect(2, 2, 11, 11);
    p.setBrush(QColor(0xE8, 0xEE, 0xF7));
    p.drawRect(4, 2, 6, 4);
    p.setBrush(QColor(0xF7, 0xF7, 0xF7));
    p.drawRect(4, 8, 7, 5);
    return QIcon(pm);
}

CodeEditor* MainWindow::currentEditor() const {
    return qobject_cast<CodeEditor*>(m_tabs->currentWidget());
}

CodeEditor* MainWindow::editorAt(int index) const {
    return qobject_cast<CodeEditor*>(m_tabs->widget(index));
}

int MainWindow::findTabByPath(const QString& path) const {
    const QString norm = QFileInfo(path).canonicalFilePath();
    for (int i = 0; i < m_tabs->count(); ++i) {
        auto* ed = editorAt(i);
        if (!ed || ed->filePath().isEmpty()) continue;
        if (QFileInfo(ed->filePath()).canonicalFilePath() == norm && !norm.isEmpty()) {
            return i;
        }
        if (ed->filePath() == path) return i;
    }
    return -1;
}

void MainWindow::newTab(bool withWelcome) {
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

    const int idx = m_tabs->addTab(ed, floppyIcon(false), title);
    m_tabs->setCurrentIndex(idx);

    connect(ed, &CodeEditor::dirtyStateChanged, this, [this, ed](bool) {
        const int i = m_tabs->indexOf(ed);
        if (i >= 0) updateTabAppearance(i);
        if (ed == currentEditor()) updateWindowTitle();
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
        openFilePath(path, true);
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

void MainWindow::openFilePath(const QString& filePath, bool replaceWelcomeIfPristine) {
    const int existing = findTabByPath(filePath);
    if (existing >= 0) {
        m_tabs->setCurrentIndex(existing);
        return;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::critical(this, QStringLiteral("打开文件失败"),
                              QStringLiteral("无法打开文件：\n%1\n\n%2").arg(filePath, file.errorString()));
        return;
    }
    const QByteArray bytes = file.readAll();
    file.close();

    const EncodingId enc = detectEncoding(bytes);
    const QString decoded = decodeBytes(bytes, enc);
    const EolType eol = detectEol(decoded);
    const QString lfContent = normalizeToLf(decoded);
    const QFileInfo fi(filePath);

    CodeEditor* target = nullptr;
    if (replaceWelcomeIfPristine && m_isInitialWelcomeTab && m_tabs->count() == 1) {
        auto* first = editorAt(0);
        if (first && first->filePath().isEmpty() && !first->isTabDirty()) {
            target = first;
            m_isInitialWelcomeTab = false;
        }
    }
    if (!target) {
        newTab(false);
        target = currentEditor();
    }

    target->setFilePath(filePath);
    target->setDisplayTitle(fi.fileName());
    target->setEncoding(enc, true);
    target->setEol(eol, true);
    target->setLanguageId(detectLanguageId(fi.fileName()));
    target->setPlainText(lfContent);
    target->markSaved();

    const int idx = m_tabs->indexOf(target);
    updateTabAppearance(idx);
    m_tabs->setCurrentIndex(idx);
    updateUiForCurrentTab();
}

bool MainWindow::saveEditor(CodeEditor* editor, bool forceSaveAs) {
    if (!editor) return false;
    QString targetPath = editor->filePath();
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

    const QString withEol = applyEol(editor->toPlainText(), editor->eol());
    const QByteArray bytes = encodeString(withEol, editor->encoding());

    QFile file(targetPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::critical(this, QStringLiteral("保存失败"),
                              QStringLiteral("无法保存文件：\n%1\n\n%2").arg(targetPath, file.errorString()));
        return false;
    }
    if (file.write(bytes) != bytes.size()) {
        QMessageBox::critical(this, QStringLiteral("保存失败"),
                              QStringLiteral("写入文件时出错：\n%1").arg(file.errorString()));
        return false;
    }
    file.close();

    const QFileInfo fi(targetPath);
    const bool renamed = (editor->filePath() != targetPath);
    editor->setFilePath(targetPath);
    editor->setDisplayTitle(fi.fileName());
    if (renamed) {
        editor->setLanguageId(detectLanguageId(fi.fileName()));
    }
    editor->markSaved();
    updateTabAppearance(m_tabs->indexOf(editor));
    if (editor == currentEditor()) updateUiForCurrentTab();
    return true;
}

bool MainWindow::saveCurrentTab() {
    return saveEditor(currentEditor(), false);
}

bool MainWindow::saveCurrentTabAs() {
    return saveEditor(currentEditor(), true);
}

void MainWindow::saveAllTabs() {
    for (int i = 0; i < m_tabs->count(); ++i) {
        auto* ed = editorAt(i);
        if (ed && (ed->isTabDirty() || ed->filePath().isEmpty())) {
            saveEditor(ed, false);
        }
    }
}

bool MainWindow::closeTab(int index) {
    auto* ed = editorAt(index);
    if (!ed) return true;

    if (ed->isTabDirty()) {
        m_tabs->setCurrentIndex(index);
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

    m_tabs->removeTab(index);
    ed->deleteLater();
    if (m_tabs->count() == 0) {
        newTab(false);
    }
    updateUiForCurrentTab();
    return true;
}

void MainWindow::closeOtherTabs(int keepIndex) {
    auto* keep = editorAt(keepIndex);
    if (!keep) return;
    for (int i = m_tabs->count() - 1; i >= 0; --i) {
        if (editorAt(i) != keep) {
            if (!closeTab(i)) return;
        }
    }
}

void MainWindow::closeAllTabs() {
    for (int i = m_tabs->count() - 1; i >= 0; --i) {
        if (!closeTab(i)) return;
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
        if (sel.contains(QChar::ParagraphSeparator) || sel.contains(QLatin1Char('\n'))) {
            sel.clear();
        }
    }
    m_findDialog->openMode(mode, sel);
}

QRegularExpression MainWindow::buildRegex(const FindQueryOptions& opts, QString* errorOut) const {
    if (opts.query.isEmpty()) {
        if (errorOut) *errorOut = QStringLiteral("请输入查找内容");
        return {};
    }
    QString pattern = opts.regex ? opts.query : QRegularExpression::escape(opts.query);
    if (opts.wholeWord) {
        pattern = QStringLiteral("\\b(?:%1)\\b").arg(pattern);
    }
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
    if (statusOut) {
        *statusOut = QStringLiteral("第 %1 行找到匹配").arg(found.blockNumber() + 1);
    }
    return true;
}

void MainWindow::handleFindNext(const FindQueryOptions& opts) {
    auto* ed = currentEditor();
    if (!ed) return;
    if (opts.query.isEmpty()) {
        openFindDialog(0);
        return;
    }
    QString msg;
    searchInEditor(ed, opts, false, &msg);
    m_findDialog->setStatusMessage(msg);
}

void MainWindow::handleFindPrev(const FindQueryOptions& opts) {
    auto* ed = currentEditor();
    if (!ed) return;
    if (opts.query.isEmpty()) {
        openFindDialog(0);
        return;
    }
    QString msg;
    searchInEditor(ed, opts, true, &msg);
    m_findDialog->setStatusMessage(msg);
}

void MainWindow::handleCount(const FindQueryOptions& opts) {
    auto* ed = currentEditor();
    if (!ed) return;
    QString err;
    const QRegularExpression re = buildRegex(opts, &err);
    if (!re.isValid()) {
        m_findDialog->setStatusMessage(err);
        return;
    }
    int count = 0;
    QTextCursor c(ed->document());
    while (!(c = ed->document()->find(re, c)).isNull()) {
        ++count;
        if (count > 500000) break;
    }
    m_findDialog->setStatusMessage(QStringLiteral("计数：在当前文件中找到 %1 处匹配").arg(count));
}

void MainWindow::handleReplace(const FindQueryOptions& opts) {
    auto* ed = currentEditor();
    if (!ed) return;
    QString err;
    const QRegularExpression re = buildRegex(opts, &err);
    if (!re.isValid()) {
        m_findDialog->setStatusMessage(err);
        return;
    }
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
    if (searchInEditor(ed, opts, false, &msg)) {
        m_findDialog->setStatusMessage(QStringLiteral("已替换 1 处并定位到下一处"));
    } else {
        m_findDialog->setStatusMessage(QStringLiteral("已替换完成，无更多匹配"));
    }
}

void MainWindow::handleReplaceAll(const FindQueryOptions& opts) {
    auto* ed = currentEditor();
    if (!ed) return;
    QString err;
    const QRegularExpression re = buildRegex(opts, &err);
    if (!re.isValid()) {
        m_findDialog->setStatusMessage(err);
        return;
    }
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
        this,
        QStringLiteral("跳转到行"),
        QStringLiteral("目标行号 (1 - %1):").arg(maxLine),
        ed->textCursor().blockNumber() + 1,
        1,
        maxLine,
        1,
        &ok
    );
    if (ok) ed->goToLine(line);
}

void MainWindow::applySettingsToAllEditors() {
    for (int i = 0; i < m_tabs->count(); ++i) {
        if (auto* ed = editorAt(i)) {
            ed->setWordWrapEnabled(m_wordWrap);
            ed->setShowWhitespace(m_showWhitespace);
            ed->setShowLineNumbers(m_showLineNumbers);
            ed->setTabWidthChars(m_tabSize, m_useSpaces);
            ed->applyTheme(m_darkMode, m_fontSize);
        }
    }
}

void MainWindow::updateTabAppearance(int index) {
    auto* ed = editorAt(index);
    if (!ed) return;
    m_tabs->setTabText(index, ed->displayTitle());
    m_tabs->setTabIcon(index, floppyIcon(ed->isTabDirty()));
    m_tabs->setTabToolTip(index, ed->filePath().isEmpty() ? ed->displayTitle() : ed->filePath());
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
}

void MainWindow::updateWindowTitle() {
    auto* ed = currentEditor();
    if (!ed) {
        setWindowTitle(QStringLiteral("notepad+-"));
        return;
    }
    const QString star = ed->isTabDirty() ? QStringLiteral("*") : QString();
    const QString name = ed->filePath().isEmpty() ? ed->displayTitle() : ed->filePath();
    setWindowTitle(QStringLiteral("%1%2 - notepad+-").arg(star, name));
}

void MainWindow::updateUiForCurrentTab() {
    updateWindowTitle();
    updateStatusBar();
}

void MainWindow::showTabContextMenu(const QPoint& pos) {
    const int idx = m_tabs->tabBar()->tabAt(pos);
    if (idx < 0) return;
    auto* ed = editorAt(idx);
    if (!ed) return;

    QMenu menu(this);
    menu.addAction(QStringLiteral("关闭"), this, [this, idx]() { closeTab(idx); });
    menu.addAction(QStringLiteral("除此之外全部关闭"), this, [this, idx]() { closeOtherTabs(idx); });
    menu.addAction(QStringLiteral("全部关闭"), this, &MainWindow::closeAllTabs);
    menu.addSeparator();

    QAction* actReload = menu.addAction(QStringLiteral("从磁盘重新加载"), this, [this, idx]() {
        m_tabs->setCurrentIndex(idx);
        reloadCurrentFile(EncodingId::Utf8, false);
    });
    actReload->setEnabled(!ed->filePath().isEmpty());

    QAction* actCopyPath = menu.addAction(QStringLiteral("复制完整路径"), this, [ed]() {
        QGuiApplication::clipboard()->setText(ed->filePath());
    });
    actCopyPath->setEnabled(!ed->filePath().isEmpty());

    QAction* actReveal = menu.addAction(QStringLiteral("在文件管理器中显示"), this, [ed]() {
        QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(ed->filePath()).absolutePath()));
    });
    actReveal->setEnabled(!ed->filePath().isEmpty());

    menu.exec(m_tabs->tabBar()->mapToGlobal(pos));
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
    menu.addSection(QStringLiteral("转换为编码（保存生效）"));
    for (const auto& info : supportedEncodings()) {
        QAction* act = menu.addAction(info.label);
        act->setCheckable(true);
        act->setChecked(ed->encoding() == info.id);
        act->setEnabled(isCodecAvailable(info.id));
        connect(act, &QAction::triggered, this, [this, ed, id = info.id]() {
            ed->setEncoding(id, false);
            updateStatusBar();
        });
    }
    if (!ed->filePath().isEmpty()) {
        menu.addSection(QStringLiteral("使用编码重新加载"));
        for (const auto& info : supportedEncodings()) {
            QAction* act = menu.addAction(QStringLiteral("以 %1 重新加载").arg(info.shortLabel));
            act->setEnabled(isCodecAvailable(info.id));
            connect(act, &QAction::triggered, this, [this, id = info.id]() {
                reloadCurrentFile(id, true);
            });
        }
    }
    menu.exec(m_sbEncoding->mapToGlobal(QPoint(0, 0)));
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event) {
    if (watched == m_tabs->tabBar() && event->type() == QEvent::MouseButtonPress) {
        auto* me = static_cast<QMouseEvent*>(event);
        if (me->button() == Qt::MiddleButton) {
            const int idx = m_tabs->tabBar()->tabAt(me->pos());
            if (idx >= 0) {
                closeTab(idx);
                return true;
            }
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void MainWindow::dropEvent(QDropEvent* event) {
    for (const QUrl& url : event->mimeData()->urls()) {
        if (url.isLocalFile()) {
            const QString path = url.toLocalFile();
            if (QFileInfo(path).isFile()) {
                openFilePath(path, true);
            }
        }
    }
    event->acceptProposedAction();
}

void MainWindow::closeEvent(QCloseEvent* event) {
    for (int i = 0; i < m_tabs->count(); ++i) {
        auto* ed = editorAt(i);
        if (ed && ed->isTabDirty()) {
            m_tabs->setCurrentIndex(i);
            const auto btn = QMessageBox::question(
                this,
                QStringLiteral("保存"),
                QStringLiteral("是否保存文件 \"%1\"？").arg(ed->displayTitle()),
                QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel,
                QMessageBox::Yes
            );
            if (btn == QMessageBox::Cancel) {
                event->ignore();
                return;
            }
            if (btn == QMessageBox::Yes && !saveEditor(ed, false)) {
                event->ignore();
                return;
            }
        }
    }
    saveSettings();
    event->accept();
}

} // namespace nppm
