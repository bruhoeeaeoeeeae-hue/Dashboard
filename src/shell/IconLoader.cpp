#include "shell/IconLoader.h"

#include <shellapi.h>

HICON IconLoader::Load(const std::wstring& target)
{
    if (target.empty()) {
        return nullptr;
    }

    SHFILEINFOW info{};
    const DWORD_PTR result = SHGetFileInfoW(
        target.c_str(), 0, &info, sizeof(info), SHGFI_ICON | SHGFI_LARGEICON);

    if (result == 0) {
        return nullptr;
    }

    return info.hIcon;
}
