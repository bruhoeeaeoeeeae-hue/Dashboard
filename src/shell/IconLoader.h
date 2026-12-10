#pragma once

#include <windows.h>

#include <string>

// Gets the icon that Windows shows for an app or file.
class IconLoader {
public:
    // The caller must free the icon with DestroyIcon. Returns null when no icon is found.
    static HICON Load(const std::wstring& target);
};
