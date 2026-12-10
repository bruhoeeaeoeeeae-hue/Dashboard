#pragma once

#include <filesystem>

// Locations of the folders and files the app uses.
class AppPaths {
public:
    // %APPDATA%\Dashboard. Makes the folder if it is missing.
    static std::filesystem::path DataDirectory();

    // The file that holds the app shortcuts.
    static std::filesystem::path ShortcutFile();

    // The file that holds the folder shortcuts.
    static std::filesystem::path PlaceFile();
};
