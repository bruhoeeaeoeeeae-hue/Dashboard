#include "shell/ShortcutLauncher.h"

#include <windows.h>
#include <shellapi.h>

#include <cwctype>
#include <string>
#include <vector>

namespace {

std::wstring ExtensionOf(const std::wstring& path)
{
    const std::size_t dot = path.find_last_of(L'.');
    const std::size_t slash = path.find_last_of(L"\\/");

    if (dot == std::wstring::npos || (slash != std::wstring::npos && dot < slash)) {
        return {};
    }

    std::wstring extension = path.substr(dot);
    for (wchar_t& letter : extension) {
        letter = static_cast<wchar_t>(towlower(letter));
    }
    return extension;
}

// Starts an .exe without a console window. CREATE_NO_WINDOW creates a hidden
// console, so a console program does not open a black window. Windows ignores
// the flag for programs that draw their own window.
bool LaunchExecutable(const std::wstring& path)
{
    std::wstring commandLine = L"\"" + path + L"\"";
    std::vector<wchar_t> buffer(commandLine.begin(), commandLine.end());
    buffer.push_back(L'\0');

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_SHOWNORMAL;

    PROCESS_INFORMATION process{};
    const BOOL created = CreateProcessW(
        path.c_str(),
        buffer.data(),
        nullptr,
        nullptr,
        FALSE,
        CREATE_NO_WINDOW,
        nullptr,
        nullptr,
        &startup,
        &process);

    if (created == FALSE) {
        return false;
    }

    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return true;
}

// Used for shortcuts and documents, which Windows must open through its shell.
bool LaunchWithShell(const std::wstring& path)
{
    SHELLEXECUTEINFOW info{};
    info.cbSize = sizeof(info);
    info.fMask = SEE_MASK_NO_CONSOLE;
    info.lpVerb = L"open";
    info.lpFile = path.c_str();
    info.nShow = SW_SHOWNORMAL;

    if (ShellExecuteExW(&info) != FALSE) {
        return true;
    }

    const HINSTANCE fallback = ShellExecuteW(
        nullptr, L"open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);

    return reinterpret_cast<INT_PTR>(fallback) > 32;
}

} // namespace

bool ShortcutLauncher::Launch(const Shortcut& shortcut)
{
    if (shortcut.target.empty()) {
        return false;
    }

    if (ExtensionOf(shortcut.target) == L".exe" && LaunchExecutable(shortcut.target)) {
        return true;
    }

    return LaunchWithShell(shortcut.target);
}

bool ShortcutLauncher::OpenFolder(const std::wstring& path)
{
    if (path.empty()) {
        return false;
    }

    const HINSTANCE result = ShellExecuteW(
        nullptr, L"open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);

    return reinterpret_cast<INT_PTR>(result) > 32;
}
