# notepad+-

跨平台原生 **C++20 / Qt 6** 文本编辑器，复刻 Notepad++ 的核心交互与外观体验，支持 **Windows / Linux / macOS**。

## 核心特性

- **原生跨平台性能**：纯 C++20 编译，无浏览器内核开销，体积小、启动快、内存占用低。
- **多标签页编辑**：经典橙色顶部激活条、蓝/红软盘保存状态图标、标签拖拽排序、鼠标中键关闭、右键菜单（关闭 / 除此之外全部关闭 / 全部关闭 / 移动到另一视图 / 在另一视图中打开副本 / 从磁盘重新加载 / 复制路径 / 打开所在目录）。
- **双视图分屏对比**：左右双标签面板、同步滚动开关、逐行差异高亮对比及一键清除高亮。
- **文件夹作为工作区**：可停靠/折叠的本地文件树面板，双击文件打开；支持直接拖拽文件到窗口打开。
- **编辑器核心**：行号边栏、当前行高亮、括号匹配（`()` / `[]` / `{}`）、自动缩进、显示空格与制表符、自动换行、`Ctrl+滚轮`缩放、行操作（复制行 `Ctrl+D`、删除行 `Ctrl+Shift+K`、大小写转换、移除行尾空格）。
- **多语言语法高亮**：内置 C/C++、C#、Java、JavaScript/TypeScript、Python、Rust、Go、HTML/XML、CSS/SCSS、JSON、Markdown、SQL、YAML、CMake、Shell、PowerShell、INI 等高亮规则。
- **查找 / 替换（`Ctrl+F` / `Ctrl+H`）**：独立浮动窗口，支持查找下一个/上一个（`F3`/`Shift+F3`）、计数、**在所有打开文件中查找**（底部可双击跳转的搜索结果面板）、替换、全部替换，以及全词匹配、区分大小写、正则表达式、循环查找。
- **编码与换行符**：打开时自动检测编码，支持 `UTF-8`、`UTF-8-BOM`、`UTF-16 LE/BE BOM`、`GBK`、`GB18030`、`Big5`、`Shift_JIS`、`Windows-1252`、`ISO-8859-1` 的转换与指定编码重新加载（启用 `Qt6::Core5Compat` 时完整支持全部 CJK 编码）；支持 `CRLF / LF / CR` 换行符切换。
- **会话记忆与主题**：启动时自动恢复上次打开的文件标签、**未保存的新建草稿及未保存修改内容**（每 15 秒自动备份至 `AppData/backup/`，关闭窗口时不弹强制保存框，下次打开自动还原）、光标位置、滚动位置与分屏状态（可在“设置”中开关）；浅色/深色模式切换；通过 `QSettings` 保存窗口与编辑器配置。

## 本地构建与打包

### 1. 安装依赖

- **CMake** >= 3.21
- **C++20 编译器**（Windows: MSVC 2022 或 MinGW-w64；Linux: GCC 11+ / Clang 14+；macOS: Xcode Command Line Tools）
- **Qt 6**（`Widgets`，推荐同时安装 `Core5Compat` 以获得完整 GBK/Big5/Shift_JIS 支持）

#### Windows
```powershell
# 推荐通过 Qt 在线安装器或 winget 安装 CMake + Visual Studio Build Tools + NSIS
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:/Qt/6.8.1/msvc2022_64"
cmake --build build --config Release --parallel
windeployqt --no-translations --no-opengl-sw build/Release/notepad+-.exe
cpack --config build/CPackConfig.cmake -C Release -G NSIS -B release
```

#### Linux (Ubuntu / Debian)
```bash
sudo apt install cmake ninja-build g++ qt6-base-dev qt6-5compat-dev libgl1-mesa-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
cpack --config build/CPackConfig.cmake -G "DEB;TGZ" -B release
```

#### macOS
```bash
brew install cmake qt@6
cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix qt@6)" -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
macdeployqt "build/notepad+-.app" -always-overwrite
cpack --config build/CPackConfig.cmake -G DragNDrop -B release
```

### 2. 云端自动构建（GitHub Actions）

仓库已包含 [.github/workflows/build.yml](.github/workflows/build.yml)，推送到 GitHub 后会自动并行构建并上传三端安装包产物：
- **Windows x64**：NSIS 安装包（`.exe`）
- **Linux x64**：Debian 安装包（`.deb`）与压缩包（`.tar.gz`）
- **macOS arm64**：磁盘镜像（`.dmg`）

## 目录结构

```text
notepad+-/
├── CMakeLists.txt
├── .github/workflows/build.yml
├── resources/
│   ├── app.qrc
│   ├── app.rc
│   ├── icon.ico / icon.png
│   ├── Info.plist.in
│   └── notepad-pm.desktop.in
└── src/
    ├── main.cpp
    ├── mainwindow.hpp / mainwindow.cpp
    ├── codeeditor.hpp / codeeditor.cpp
    ├── finddialog.hpp / finddialog.cpp
    ├── highlighter.hpp / highlighter.cpp
    ├── languages.hpp / languages.cpp
    ├── encoding.hpp / encoding.cpp
    └── styles.hpp
```

## 许可与免责声明

- **本项目源码**：采用 [MIT License](LICENSE) 开源（含原创生成的应用图标）。
- **Qt 6（LGPLv3）**：本软件通过动态链接使用 Qt 6（`Qt6::Widgets` 与可选的 `Qt6::Core5Compat`），遵循 **LGPLv3** 许可。完整的第三方组件说明、Qt 源码获取方式及 LGPLv3/GPLv3 许可文本见 [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) 与 [licenses/](licenses/) 目录（已配置随三端安装包一并分发）。
- **非官方声明**：`notepad+-` 为独立编写的原生 C++ 文本编辑器，不包含官方 Notepad++ 的任何源码或图片资源，与官方 Notepad++ 项目无任何关联、隶属或背书关系。
