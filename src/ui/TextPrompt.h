#pragma once

#include <windows.h>

#include <optional>
#include <string>

// A small window with one text box and OK and Cancel buttons.
class TextPrompt {
public:
    // Returns nothing when the user cancels.
    static std::optional<std::wstring> Show(
        HWND owner,
        HINSTANCE instance,
        const std::wstring& title,
        const std::wstring& initial);
};
