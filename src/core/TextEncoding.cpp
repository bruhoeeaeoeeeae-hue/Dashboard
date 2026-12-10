#include "core/TextEncoding.h"

#include <windows.h>

#include <cstddef>

std::string TextEncoding::ToUtf8(const std::wstring& text)
{
    if (text.empty()) {
        return {};
    }

    const int length = static_cast<int>(text.size());
    const int size = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), length, nullptr, 0, nullptr, nullptr);
    if (size <= 0) {
        return {};
    }

    std::string result(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.c_str(), length, result.data(), size, nullptr, nullptr);
    return result;
}

std::wstring TextEncoding::FromUtf8(const std::string& text)
{
    if (text.empty()) {
        return {};
    }

    const int length = static_cast<int>(text.size());
    const int size = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), length, nullptr, 0);
    if (size <= 0) {
        return {};
    }

    std::wstring result(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), length, result.data(), size);
    return result;
}
