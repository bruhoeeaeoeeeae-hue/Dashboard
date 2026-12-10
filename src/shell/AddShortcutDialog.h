#pragma once

#include <windows.h>

#include <optional>

#include "core/Shortcut.h"

// Asks the user to pick an app or file and turns it into a shortcut.
class AddShortcutDialog {
public:
    // Returns nothing when the user cancels the picker.
    static std::optional<Shortcut> Show(HWND owner);
};
