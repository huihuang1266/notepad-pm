#pragma once

#include <QIcon>

namespace nppm {

enum class ToolIcon {
    NewFile,
    OpenFile,
    Workspace,
    Save,
    SaveAll,
    CloseTab,
    Undo,
    Redo,
    Find,
    Replace,
    DualView,
    SyncScroll,
    DiffCompare,
    WordWrap,
    Whitespace,
    DarkMode,
    LightMode,
    Print,
    Rename,
};

/**
 * Generates crisp anti-aliased multi-resolution (1x/2x HiDPI) toolbar icons
 * using QPainter so no extra QtSvg runtime dependency is required.
 */
QIcon toolIcon(ToolIcon kind, bool darkMode);

} // namespace nppm
