#pragma once

#include <string>

// Small text helpers.
class TextUtil {
public:
    static std::wstring Trim(const std::wstring& text);

    // Keeps a section name on one line and free of the bracket marks.
    static std::wstring SanitizeSectionName(const std::wstring& text);
};
