#pragma once

#include <QDialog>
#include <QString>

class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTabBar;

namespace nppm {

struct FindQueryOptions {
    QString query;
    QString replacement;
    bool matchCase = false;
    bool wholeWord = false;
    bool regex = false;
    bool wrapAround = true;
};

class FindReplaceDialog : public QDialog {
    Q_OBJECT

public:
    explicit FindReplaceDialog(QWidget* parent = nullptr);

    void openMode(int mode, const QString& initialQuery = QString());
    FindQueryOptions options() const;
    void setStatusMessage(const QString& message);

signals:
    void findNextRequested(const nppm::FindQueryOptions& opts);
    void findPrevRequested(const nppm::FindQueryOptions& opts);
    void countRequested(const nppm::FindQueryOptions& opts);
    void findInAllOpenRequested(const nppm::FindQueryOptions& opts);
    void replaceRequested(const nppm::FindQueryOptions& opts);
    void replaceAllRequested(const nppm::FindQueryOptions& opts);

private:
    QTabBar* m_tabs = nullptr;
    QLineEdit* m_findInput = nullptr;
    QLineEdit* m_replaceInput = nullptr;
    QLabel* m_replaceLabel = nullptr;

    QCheckBox* m_chkWholeWord = nullptr;
    QCheckBox* m_chkMatchCase = nullptr;
    QCheckBox* m_chkRegex = nullptr;
    QCheckBox* m_chkWrap = nullptr;

    QPushButton* m_btnFindNext = nullptr;
    QPushButton* m_btnFindPrev = nullptr;
    QPushButton* m_btnCount = nullptr;
    QPushButton* m_btnFindAllOpen = nullptr;
    QPushButton* m_btnReplace = nullptr;
    QPushButton* m_btnReplaceAll = nullptr;

    QLabel* m_statusLabel = nullptr;

    void syncModeUi(int tabIndex);
};

} // namespace nppm
