cmake_minimum_required(VERSION 3.20)

project(Dashboard VERSION 0.3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(Dashboard WIN32
    src/main.cpp
    src/MainWindow.cpp
    src/Sidebar.cpp
    src/TileGridView.cpp
    src/NavIcon.cpp
    src/ShortcutStore.cpp
    src/ShortcutLauncher.cpp
    src/AddShortcutDialog.cpp
    src/FolderPicker.cpp
    src/AppPaths.cpp
    src/TextEncoding.cpp
    src/IconLoader.cpp
)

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
