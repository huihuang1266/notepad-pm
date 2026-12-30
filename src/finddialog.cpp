#include "finddialog.hpp"

#include <QCheckBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTabBar>
#include <QVBoxLayout>

namespace nppm {

FindReplaceDialog::FindReplaceDialog(QWidget* parent)
    : QDialog(parent) {
    setWindowTitle(QStringLiteral("查找 / 替换"));
    setWindowFlag(Qt::Tool, true);
    resize(540, 260);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(6);

    m_tabs = new QTabBar(this);
    m_tabs->addTab(QStringLiteral("查找"));
    m_tabs->addTab(QStringLiteral("替换"));
    m_tabs->setExpanding(false);
    root->addWidget(m_tabs);

    auto* mainRow = new QHBoxLayout();
    mainRow->setSpacing(12);

    auto* leftCol = new QVBoxLayout();
    auto* form = new QFormLayout();
    form->setSpacing(8);

    m_findInput = new QLineEdit(this);
    m_findInput->setPlaceholderText(QStringLiteral("输入搜索内容或正则表达式..."));
    form->addRow(QStringLiteral("查找目标 :"), m_findInput);

    m_replaceLabel = new QLabel(QStringLiteral("替换为 :"), this);
    m_replaceInput = new QLineEdit(this);
    m_replaceInput->setPlaceholderText(QStringLiteral("输入替换内容..."));
    form->addRow(m_replaceLabel, m_replaceInput);

    leftCol->addLayout(form);

    auto* optGrid = new QGridLayout();
    m_chkWholeWord = new QCheckBox(QStringLiteral("全词匹配"), this);
    m_chkMatchCase = new QCheckBox(QStringLiteral("区分大小写"), this);
    m_chkRegex = new QCheckBox(QStringLiteral("正则表达式"), this);
    m_chkWrap = new QCheckBox(QStringLiteral("循环查找"), this);
    m_chkWrap->setChecked(true);

    optGrid->addWidget(m_chkWholeWord, 0, 0);
    optGrid->addWidget(m_chkMatchCase, 0, 1);
    optGrid->addWidget(m_chkRegex, 1, 0);
    optGrid->addWidget(m_chkWrap, 1, 1);
    leftCol->addLayout(optGrid);
    leftCol->addStretch();

    mainRow->addLayout(leftCol, 1);

    auto* btnCol = new QVBoxLayout();
    btnCol->setSpacing(6);
    m_btnFindNext = new QPushButton(QStringLiteral("查找下一个"), this);
    m_btnFindNext->setDefault(true);
    m_btnFindPrev = new QPushButton(QStringLiteral("查找上一个"), this);
    m_btnCount = new QPushButton(QStringLiteral("计数"), this);
    m_btnFindAllOpen = new QPushButton(QStringLiteral("在所有打开文件中查找"), this);
    m_btnReplace = new QPushButton(QStringLiteral("替换"), this);
    m_btnReplaceAll = new QPushButton(QStringLiteral("全部替换"), this);
    auto* btnClose = new QPushButton(QStringLiteral("取消"), this);

    btnCol->addWidget(m_btnFindNext);
    btnCol->addWidget(m_btnFindPrev);
    btnCol->addWidget(m_btnCount);
    btnCol->addWidget(m_btnFindAllOpen);
    btnCol->addWidget(m_btnReplace);
    btnCol->addWidget(m_btnReplaceAll);
    btnCol->addWidget(btnClose);
    btnCol->addStretch();

    mainRow->addLayout(btnCol);
    root->addLayout(mainRow);

    m_statusLabel = new QLabel(QStringLiteral("提示：Enter 查找下一个"), this);
    m_statusLabel->setStyleSheet(QStringLiteral("padding: 3px 6px; border: 1px solid #a0a0a0;"));
    root->addWidget(m_statusLabel);

    connect(m_tabs, &QTabBar::currentChanged, this, &FindReplaceDialog::syncModeUi);
    connect(m_btnFindNext, &QPushButton::clicked, this, [this]() {
        emit findNextRequested(options());
    });
    connect(m_btnFindPrev, &QPushButton::clicked, this, [this]() {
        emit findPrevRequested(options());
    });
    connect(m_btnCount, &QPushButton::clicked, this, [this]() {
        emit countRequested(options());
    });
    connect(m_btnFindAllOpen, &QPushButton::clicked, this, [this]() {
        emit findInAllOpenRequested(options());
    });
    connect(m_btnReplace, &QPushButton::clicked, this, [this]() {
        emit replaceRequested(options());
    });
    connect(m_btnReplaceAll, &QPushButton::clicked, this, [this]() {
        emit replaceAllRequested(options());
    });
    connect(btnClose, &QPushButton::clicked, this, &QDialog::hide);

    syncModeUi(0);
}

void FindReplaceDialog::syncModeUi(int tabIndex) {
    const bool isReplace = (tabIndex == 1);
    setWindowTitle(isReplace ? QStringLiteral("替换 - notepad+-") : QStringLiteral("查找 - notepad+-"));
    m_replaceLabel->setVisible(isReplace);
    m_replaceInput->setVisible(isReplace);
    m_btnCount->setVisible(!isReplace);
    m_btnFindAllOpen->setVisible(!isReplace);
    m_btnReplace->setVisible(isReplace);
    m_btnReplaceAll->setVisible(isReplace);
}

void FindReplaceDialog::openMode(int mode, const QString& initialQuery) {
    m_tabs->setCurrentIndex(mode == 1 ? 1 : 0);
    syncModeUi(mode == 1 ? 1 : 0);
    if (!initialQuery.isEmpty() && !initialQuery.contains(QLatin1Char('\n'))) {
        m_findInput->setText(initialQuery);
    }
    show();
    raise();
    activateWindow();
    m_findInput->setFocus();
    m_findInput->selectAll();
}

FindQueryOptions FindReplaceDialog::options() const {
    FindQueryOptions opts;
    opts.query = m_findInput->text();
    opts.replacement = m_replaceInput->text();
    opts.wholeWord = m_chkWholeWord->isChecked();
    opts.matchCase = m_chkMatchCase->isChecked();
    opts.regex = m_chkRegex->isChecked();
    opts.wrapAround = m_chkWrap->isChecked();
    return opts;
}

void FindReplaceDialog::setStatusMessage(const QString& message) {
    m_statusLabel->setText(message);
}

} // namespace nppm
