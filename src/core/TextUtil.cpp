#include "core/TextUtil.h"

namespace {

bool IsSpace(wchar_t letter)
{
    return letter == L' ' || letter == L'\t' || letter == L'\r' || letter == L'\n';
}

} // namespace

std::wstring TextUtil::Trim(const std::wstring& text)
{
    std::size_t first = 0;
    std::size_t last = text.size();

    while (first < last && IsSpace(text[first])) {
        ++first;
    }
    while (last > first && IsSpace(text[last - 1])) {
        --last;
    }

    return text.substr(first, last - first);
}

std::wstring TextUtil::SanitizeSectionName(const std::wstring& text)
{
    std::wstring result = Trim(text);

    for (wchar_t& letter : result) {
        if (letter == L'[' || letter == L']') {
            letter = L'(';
        } else if (letter == L'\r' || letter == L'\n' || letter == L'\t') {
            letter = L' ';
        }
    }

    return result;
}
