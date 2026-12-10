#pragma once

#include <string>

#include "core/Shortcut.h"

// Opens the target of a shortcut.
class ShortcutLauncher {
public:
    // Starts an app or opens a file.
    static bool Launch(const Shortcut& shortcut);

    // Opens a folder in File Explorer.
    static bool OpenFolder(const std::wstring& path);
};
