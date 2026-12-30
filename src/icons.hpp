#pragma once

#include <QIcon>

namespace nppm {

enum class ToolIcon {
    // File & Session
    NewFile,
    OpenFile,
    Workspace,
    SidebarToggle,
    OpenFolder,
    ExternalOpen,
    Reload,
    Save,
    SaveAs,
    SaveCopy,
    SaveAll,
    Rename,
    CloseTab,
    CloseAll,
    Trash,
    SessionImport,
    SessionExport,
    ReopenClosed,
    ClearHistory,
    Print,
    Exit,

    // Edit & Lines
    Undo,
    Redo,
    Cut,
    Copy,
    Paste,
    SelectAll,
    DuplicateLine,
    DeleteLine,
    SortAsc,
    SortDesc,
    RemoveDupes,
    TrimSpace,
    UpperCase,
    LowerCase,

    // Search
    Find,
    FindAllOpen,
    FindNext,
    FindPrev,
    Replace,
    GoToLine,

    // View & Dual
    DualView,
    SyncScroll,
    DiffCompare,
    ClearDiff,
    WordWrap,
    Whitespace,
    ZoomIn,
    ZoomOut,
    ZoomReset,
    DarkMode,
    LightMode,

    // Tab / State / Sidebar / Help
    Pin,
    ReadOnly,
    Refresh,
    CollapseAll,
    LocateFile,
    UpdateCheck,
    Info,
};

/**
 * Generates crisp anti-aliased multi-resolution (1x/2x HiDPI) vector icons
 * using QPainter so no extra QtSvg runtime dependency is required.
 */
QIcon toolIcon(ToolIcon kind, bool darkMode);

} // namespace nppm
