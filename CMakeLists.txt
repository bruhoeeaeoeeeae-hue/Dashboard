cmake_minimum_required(VERSION 3.20)

project(Dashboard VERSION 0.5.0 LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(Dashboard WIN32
    resources/app.rc
    src/main.cpp
    src/ui/MainWindow.cpp
    src/ui/Sidebar.cpp
    src/ui/SectionsView.cpp
    src/ui/NavIcon.cpp
    src/ui/TextPrompt.cpp
    src/core/SectionStore.cpp
    src/core/AppPaths.cpp
    src/core/TextEncoding.cpp
    src/core/TextUtil.cpp
    src/shell/ShortcutLauncher.cpp
    src/shell/TaskbarPins.cpp
    src/shell/AddShortcutDialog.cpp
    src/shell/FolderPicker.cpp
    src/shell/IconLoader.cpp
)

target_include_directories(Dashboard PRIVATE src)

target_compile_definitions(Dashboard PRIVATE
    UNICODE
    _UNICODE
    NOMINMAX
    WIN32_LEAN_AND_MEAN
)

target_link_libraries(Dashboard PRIVATE
    shell32
    comdlg32
    ole32
    uuid
)

if(MSVC)
    target_compile_options(Dashboard PRIVATE /W4 /permissive-)
else()
    target_compile_options(Dashboard PRIVATE -Wall -Wextra)
endif()
