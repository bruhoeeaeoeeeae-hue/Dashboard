#pragma once

#include <windows.h>

#include <optional>
#include <string>

// Asks the user to pick one folder.
class FolderPicker {
public:
    // Returns nothing when the user cancels the picker.
    static std::optional<std::wstring> Show(HWND owner);
};
