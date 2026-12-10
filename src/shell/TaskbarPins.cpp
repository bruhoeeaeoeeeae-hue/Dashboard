#include "shell/TaskbarPins.h"

#include <windows.h>
#include <shlobj.h>
#include <shobjidl.h>

#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <string>
#include <utility>

namespace {

constexpr wchar_t kTaskBarFolder[] = L"Microsoft\\Internet Explorer\\Quick Launch\\User Pinned\\TaskBar";

std::filesystem::path PinnedFolder()
{
    PWSTR raw = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &raw)) || raw == nullptr) {
        return {};
    }

    std::filesystem::path path(raw);
    CoTaskMemFree(raw);
    return path / kTaskBarFolder;
}

bool HasLinkExtension(const std::filesystem::path& path)
{
    std::wstring extension = path.extension().wstring();
    std::transform(
        extension.begin(),
        extension.end(),
        extension.begin(),
        [](wchar_t letter) { return static_cast<wchar_t>(towlower(letter)); });

    return extension == L".lnk";
}

std::wstring ReadTarget(const std::filesystem::path& link)
{
    IShellLinkW* shellLink = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&shellLink)))) {
        return {};
    }

    std::wstring target;

    IPersistFile* file = nullptr;
    if (SUCCEEDED(shellLink->QueryInterface(IID_PPV_ARGS(&file)))) {
        if (SUCCEEDED(file->Load(link.c_str(), STGM_READ))) {
            wchar_t buffer[MAX_PATH * 4]{};
            if (SUCCEEDED(shellLink->GetPath(buffer, static_cast<int>(std::size(buffer)), nullptr, SLGP_RAWPATH))) {
                target = buffer;
            }
        }
        file->Release();
    }

    shellLink->Release();
    return target;
}

} // namespace

std::vector<Shortcut> TaskbarPins::Load()
{
    std::vector<Shortcut> pins;

    const std::filesystem::path folder = PinnedFolder();
    if (folder.empty()) {
        return pins;
    }

    std::error_code error;
    if (!std::filesystem::exists(folder, error)) {
        return pins;
    }

    for (const auto& entry : std::filesystem::directory_iterator(folder, error)) {
        if (entry.is_directory()) {
            continue;
        }

        const std::filesystem::path link = entry.path();
        if (!HasLinkExtension(link)) {
            continue;
        }

        const std::wstring target = ReadTarget(link);
        if (target.empty()) {
            continue;
        }

        Shortcut pin;
        pin.name = link.stem().wstring();
        pin.target = target;
        pins.push_back(std::move(pin));
    }

    return pins;
}
