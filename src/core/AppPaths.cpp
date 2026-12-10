#include "core/AppPaths.h"

#include <windows.h>
#include <shlobj.h>

#include <system_error>

namespace {

std::filesystem::path RoamingAppData()
{
    PWSTR raw = nullptr;
    const HRESULT result = SHGetKnownFolderPath(FOLDERID_RoamingAppData, KF_FLAG_CREATE, nullptr, &raw);
    if (FAILED(result) || raw == nullptr) {
        return {};
    }

    std::filesystem::path path(raw);
    CoTaskMemFree(raw);
    return path;
}

} // namespace

std::filesystem::path AppPaths::DataDirectory()
{
    const std::filesystem::path base = RoamingAppData();
    if (base.empty()) {
        return {};
    }

    const std::filesystem::path directory = base / L"Dashboard";
    std::error_code error;
    std::filesystem::create_directories(directory, error);
    return directory;
}

std::filesystem::path AppPaths::ShortcutFile()
{
    const std::filesystem::path directory = DataDirectory();
    if (directory.empty()) {
        return {};
    }

    return directory / L"shortcuts.txt";
}

std::filesystem::path AppPaths::PlaceFile()
{
    const std::filesystem::path directory = DataDirectory();
    if (directory.empty()) {
        return {};
    }

    return directory / L"places.txt";
}
