#pragma once

#include <string>

// Converting text between UTF-8 (files) and UTF-16 (Windows API).
class TextEncoding {
public:
    static std::string ToUtf8(const std::wstring& text);
    static std::wstring FromUtf8(const std::string& text);
};
