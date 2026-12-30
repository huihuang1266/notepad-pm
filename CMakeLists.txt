cmake_minimum_required(VERSION 3.21)

project(notepad_pm VERSION 0.2.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network PrintSupport)
find_package(Qt6 QUIET COMPONENTS Core5Compat)

set(APP_SOURCES
    src/main.cpp
    src/encoding.hpp
    src/encoding.cpp
    src/languages.hpp
    src/languages.cpp
    src/highlighter.hpp
    src/highlighter.cpp
    src/codeeditor.hpp
    src/codeeditor.cpp
    src/icons.hpp
    src/icons.cpp
    src/finddialog.hpp
    src/finddialog.cpp
    src/updater.hpp
    src/updater.cpp
    src/mainwindow.hpp
    src/mainwindow.cpp
    resources/app.qrc
)

if(WIN32)
    list(APPEND APP_SOURCES resources/app.rc)
endif()

qt_add_executable(notepad_pm MANUAL_FINALIZATION
    ${APP_SOURCES}
)

# Output executable named literally "notepad+-" ("notepad+-.exe" on Windows, "notepad+-.app" on macOS)
set_target_properties(notepad_pm PROPERTIES
    OUTPUT_NAME "notepad+-"
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.notepadpm.app"
    MACOSX_BUNDLE_BUNDLE_NAME "notepad+-"
    MACOSX_BUNDLE_EXECUTABLE_NAME "notepad+-"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/resources/Info.plist.in"
)

target_include_directories(notepad_pm PRIVATE src)
target_link_libraries(notepad_pm PRIVATE Qt6::Widgets Qt6::Network Qt6::PrintSupport)

if(Qt6Core5Compat_FOUND)
    target_link_libraries(notepad_pm PRIVATE Qt6::Core5Compat)
    target_compile_definitions(notepad_pm PRIVATE NOTEPADPM_HAS_CORE5COMPAT=1)
    message(STATUS "Qt6::Core5Compat found: full GBK/GB18030/Big5/Shift_JIS/Windows-1252 support enabled.")
else()
    message(WARNING "Qt6::Core5Compat not found: building with UTF-8/UTF-16/ISO-8859-1 encoding support only.")
endif()

if(MSVC)
    target_compile_options(notepad_pm PRIVATE /W4 /utf-8)
else()
    target_compile_options(notepad_pm PRIVATE -Wall -Wextra -Wpedantic)
endif()

qt_finalize_executable(notepad_pm)

# Install rules
include(GNUInstallDirs)

if(APPLE)
    install(TARGETS notepad_pm
        BUNDLE DESTINATION .
    )
    install(FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE"
        "${CMAKE_CURRENT_SOURCE_DIR}/THIRD_PARTY_LICENSES.md"
        DESTINATION "notepad+-.app/Contents/Resources"
    )
    install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/licenses"
        DESTINATION "notepad+-.app/Contents/Resources"
    )
elseif(WIN32)
    install(TARGETS notepad_pm
        RUNTIME DESTINATION .
    )
    install(FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE"
        "${CMAKE_CURRENT_SOURCE_DIR}/THIRD_PARTY_LICENSES.md"
        DESTINATION .
    )
    install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/licenses"
        DESTINATION .
    )
    # Deploy Qt runtime DLLs into the staged install directory for CPack (NSIS/ZIP)
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${Qt6_DIR}/../../../bin")
    if(WINDEPLOYQT_EXECUTABLE)
        install(CODE "
            execute_process(
                COMMAND \"${WINDEPLOYQT_EXECUTABLE}\" --no-translations --no-opengl-sw \"\${CMAKE_INSTALL_PREFIX}/notepad+-.exe\"
                RESULT_VARIABLE _wdq_res
            )
            if(NOT _wdq_res EQUAL 0)
                message(WARNING \"windeployqt exited with code \${_wdq_res}\")
            endif()
        ")
    endif()
else()
    install(TARGETS notepad_pm
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
    )
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/notepad-pm.desktop.in"
        "${CMAKE_CURRENT_BINARY_DIR}/notepad-pm.desktop"
        @ONLY
    )
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/notepad-pm.desktop"
        DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/applications"
    )
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/resources/icon.png"
        DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/256x256/apps"
        RENAME "notepad-pm.png"
    )
    install(FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE"
        "${CMAKE_CURRENT_SOURCE_DIR}/THIRD_PARTY_LICENSES.md"
        DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/doc/notepad-pm"
    )
    install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/licenses"
        DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/doc/notepad-pm"
    )
endif()

# Cross-platform CPack packaging
set(CPACK_PACKAGE_NAME "notepad+-")
set(CPACK_PACKAGE_VENDOR "notepad+-")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Cross-platform native C++20 / Qt 6 text editor")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_VERSION_MAJOR "${PROJECT_VERSION_MAJOR}")
set(CPACK_PACKAGE_VERSION_MINOR "${PROJECT_VERSION_MINOR}")
set(CPACK_PACKAGE_VERSION_PATCH "${PROJECT_VERSION_PATCH}")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "notepad+-")

if(WIN32)
    set(CPACK_GENERATOR "NSIS;ZIP")
    set(CPACK_NSIS_DISPLAY_NAME "notepad+-")
    set(CPACK_NSIS_PACKAGE_NAME "notepad+-")
    set(CPACK_NSIS_INSTALL_ROOT "$LOCALAPPDATA\\\\Programs")
    set(CPACK_NSIS_MODIFY_PATH OFF)
    set(CPACK_NSIS_MUI_ICON "${CMAKE_CURRENT_SOURCE_DIR}/resources/icon.ico")
    set(CPACK_NSIS_MUI_UNIICON "${CMAKE_CURRENT_SOURCE_DIR}/resources/icon.ico")
    set(CPACK_NSIS_CREATE_ICONS_EXTRA
        "CreateShortCut '$SMPROGRAMS\\\\$STARTMENU_FOLDER\\\\notepad+-.lnk' '$INSTDIR\\\\notepad+-.exe'\n"
        "CreateShortCut '$DESKTOP\\\\notepad+-.lnk' '$INSTDIR\\\\notepad+-.exe'"
    )
    set(CPACK_NSIS_DELETE_ICONS_EXTRA
        "Delete '$SMPROGRAMS\\\\$MUI_TEMP\\\\notepad+-.lnk'\n"
        "Delete '$DESKTOP\\\\notepad+-.lnk'"
    )
elseif(APPLE)
    set(CPACK_GENERATOR "DragNDrop")
    set(CPACK_DMG_VOLUME_NAME "notepad+-")
else()
    set(CPACK_GENERATOR "DEB;TGZ")
    set(CPACK_DEBIAN_PACKAGE_NAME "notepad-pm")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "notepad+-")
    if(Qt6Core5Compat_FOUND)
        set(CPACK_DEBIAN_PACKAGE_DEPENDS "libqt6widgets6 | libqt6widgets6t64, libqt6network6 | libqt6network6t64, libqt6printsupport6 | libqt6printsupport6t64, libqt6core5compat6")
    else()
        set(CPACK_DEBIAN_PACKAGE_DEPENDS "libqt6widgets6 | libqt6widgets6t64, libqt6network6 | libqt6network6t64, libqt6printsupport6 | libqt6printsupport6t64")
    endif()
    set(CPACK_DEBIAN_PACKAGE_SECTION "editors")
endif()

include(CPack)
