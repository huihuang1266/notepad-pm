#pragma once

#include <QString>

namespace nppm {

inline QString appStyleSheet(bool dark) {
    if (!dark) {
        return QStringLiteral(R"(
QMainWindow, QDialog {
    background: #f0f0f0;
    color: #1a1a1a;
}
QMenuBar {
    background: #f0f0f0;
    color: #1a1a1a;
    border-bottom: 1px solid #c6c6c6;
}
QMenuBar::item {
    padding: 4px 8px;
    background: transparent;
}
QMenuBar::item:selected {
    background: #cde6f7;
}
QMenu {
    background: #ffffff;
    color: #1a1a1a;
    border: 1px solid #a0a0a0;
}
QMenu::item {
    padding: 4px 24px 4px 22px;
}
QMenu::item:selected {
    background: #cde6f7;
}
QMenu::separator {
    height: 1px;
    background: #d0d0d0;
    margin: 3px 6px;
}
QToolBar {
    background: #f5f6f7;
    border-bottom: 1px solid #c6c6c6;
    spacing: 2px;
    padding: 2px 4px;
}
QToolButton {
    background: transparent;
    border: 1px solid transparent;
    border-radius: 2px;
    padding: 3px 6px;
    color: #1a1a1a;
}
QToolButton:hover {
    background: #e5f1fb;
    border-color: #0078d7;
}
QToolButton:checked {
    background: #cde6f7;
    border-color: #0078d7;
}
QTabWidget::pane {
    border: 1px solid #c6c6c6;
    border-top: none;
    background: #ffffff;
}
QTabBar::tab {
    background: #e4e4e4;
    color: #555555;
    border: 1px solid #c6c6c6;
    border-bottom: none;
    border-top: 2px solid transparent;
    border-top-left-radius: 3px;
    border-top-right-radius: 3px;
    padding: 4px 10px;
    margin-right: 2px;
}
QTabBar::tab:hover {
    background: #ededed;
    color: #1a1a1a;
}
QTabBar::tab:selected {
    background: #ffffff;
    color: #1a1a1a;
    font-weight: bold;
    border-top: 3px solid #ffaa3e;
}
QStatusBar {
    background: #f0f0f0;
    color: #1a1a1a;
    border-top: 1px solid #c6c6c6;
}
QStatusBar::item {
    border: none;
}
QTreeView {
    background: #f6f6f6;
    color: #1a1a1a;
    border: 1px solid #c6c6c6;
}
QPlainTextEdit {
    background: #ffffff;
    color: #000000;
    border: none;
    selection-background-color: #c0c0c0;
    selection-color: #000000;
}
QLineEdit, QSpinBox {
    background: #ffffff;
    color: #1a1a1a;
    border: 1px solid #a0a0a0;
    padding: 2px 5px;
}
QPushButton {
    background: #f5f6f7;
    color: #1a1a1a;
    border: 1px solid #a0a0a0;
    border-radius: 2px;
    padding: 4px 10px;
}
QPushButton:hover {
    background: #e5f1fb;
    border-color: #0078d7;
}
)");
    }

    return QStringLiteral(R"(
QMainWindow, QDialog {
    background: #2d2d30;
    color: #e0e0e0;
}
QMenuBar {
    background: #2d2d30;
    color: #e0e0e0;
    border-bottom: 1px solid #3f3f46;
}
QMenuBar::item {
    padding: 4px 8px;
    background: transparent;
}
QMenuBar::item:selected {
    background: #094771;
}
QMenu {
    background: #252526;
    color: #e0e0e0;
    border: 1px solid #55555c;
}
QMenu::item {
    padding: 4px 24px 4px 22px;
}
QMenu::item:selected {
    background: #094771;
}
QMenu::separator {
    height: 1px;
    background: #3f3f46;
    margin: 3px 6px;
}
QToolBar {
    background: #333337;
    border-bottom: 1px solid #3f3f46;
    spacing: 2px;
    padding: 2px 4px;
}
QToolButton {
    background: transparent;
    border: 1px solid transparent;
    border-radius: 2px;
    padding: 3px 6px;
    color: #e0e0e0;
}
QToolButton:hover {
    background: #3e3e42;
    border-color: #3794ff;
}
QToolButton:checked {
    background: #094771;
    border-color: #3794ff;
}
QTabWidget::pane {
    border: 1px solid #3f3f46;
    border-top: none;
    background: #1e1e1e;
}
QTabBar::tab {
    background: #252526;
    color: #a0a0a0;
    border: 1px solid #3f3f46;
    border-bottom: none;
    border-top: 2px solid transparent;
    border-top-left-radius: 3px;
    border-top-right-radius: 3px;
    padding: 4px 10px;
    margin-right: 2px;
}
QTabBar::tab:hover {
    background: #2f2f33;
    color: #e0e0e0;
}
QTabBar::tab:selected {
    background: #1e1e1e;
    color: #e0e0e0;
    font-weight: bold;
    border-top: 3px solid #ffaa3e;
}
QStatusBar {
    background: #2d2d30;
    color: #e0e0e0;
    border-top: 1px solid #3f3f46;
}
QStatusBar::item {
    border: none;
}
QTreeView {
    background: #252526;
    color: #e0e0e0;
    border: 1px solid #3f3f46;
}
QPlainTextEdit {
    background: #1e1e1e;
    color: #d4d4d4;
    border: none;
    selection-background-color: #264f78;
    selection-color: #ffffff;
}
QLineEdit, QSpinBox {
    background: #1e1e1e;
    color: #e0e0e0;
    border: 1px solid #55555c;
    padding: 2px 5px;
}
QPushButton {
    background: #333337;
    color: #e0e0e0;
    border: 1px solid #55555c;
    border-radius: 2px;
    padding: 4px 10px;
}
QPushButton:hover {
    background: #3e3e42;
    border-color: #3794ff;
}
QDockWidget {
    color: #e0e0e0;
}
QDockWidget::title {
    background: #2d2d30;
    padding: 4px 6px;
}
)");
}

} // namespace nppm
