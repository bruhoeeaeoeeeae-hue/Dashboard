#include "shell/AddShortcutDialog.h"

#include <commdlg.h>

#include <filesystem>
#include <vector>

std::optional<Shortcut> AddShortcutDialog::Show(HWND owner)
{
    std::vector<wchar_t> buffer(32768, L'\0');

    OPENFILENAMEW dialog{};
    dialog.lStructSize = static_cast<DWORD>(sizeof(dialog));
    dialog.hwndOwner = owner;
    dialog.lpstrFilter = L"Apps and files (*.exe;*.lnk;*.bat;*.cmd)\0*.exe;*.lnk;*.bat;*.cmd\0All files (*.*)\0*.*\0";
    dialog.lpstrFile = buffer.data();
    dialog.nMaxFile = static_cast<DWORD>(buffer.size());
    dialog.lpstrTitle = L"Choose an app or file";
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_EXPLORER;

    if (GetOpenFileNameW(&dialog) == FALSE) {
        return std::nullopt;
    }

    const std::filesystem::path chosen(buffer.data());

    Shortcut shortcut;
    shortcut.name = chosen.stem().wstring();
    if (shortcut.name.empty()) {
        shortcut.name = chosen.filename().wstring();
    }
    shortcut.target = chosen.wstring();

    return shortcut;
}
