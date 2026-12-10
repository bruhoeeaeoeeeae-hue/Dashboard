#include "ShortcutLauncher.h"

#include <windows.h>
#include <shellapi.h>

bool ShortcutLauncher::Launch(const Shortcut& shortcut)
{
    if (shortcut.target.empty()) {
        return false;
    }

    const HINSTANCE result = ShellExecuteW(
        nullptr, L"open", shortcut.target.c_str(), nullptr, nullptr, SW_SHOWNORMAL);

    return reinterpret_cast<INT_PTR>(result) > 32;
}
