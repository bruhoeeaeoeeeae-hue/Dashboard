#include "shell/IconLoader.h"

#include <shellapi.h>

namespace {

constexpr int kIconSize = 32;

} // namespace

HICON IconLoader::Load(const std::wstring& target)
{
    if (target.empty()) {
        return nullptr;
    }

    // Read the icon straight from the file. The Windows icon cache can give
    // back the generic document icon after taskbar pins change.
    HICON direct = nullptr;
    UINT id = 0;
    if (PrivateExtractIconsW(
            target.c_str(), 0, kIconSize, kIconSize, &direct, &id, 1, LR_DEFAULTCOLOR) == 1
        && direct != nullptr) {
        return direct;
    }

    // Shortcuts and other files without their own icon go through the shell.
    SHFILEINFOW info{};
    const DWORD_PTR result = SHGetFileInfoW(
        target.c_str(), 0, &info, sizeof(info), SHGFI_ICON | SHGFI_LARGEICON);

    if (result != 0 && info.hIcon != nullptr) {
        return info.hIcon;
    }

    HICON large = nullptr;
    if (ExtractIconExW(target.c_str(), 0, &large, nullptr, 1) > 0 && large != nullptr) {
        return large;
    }

    return nullptr;
}
