#pragma once

#include <string>

// A saved shortcut: the shown name and the path it opens.
struct Shortcut {
    std::wstring name;
    std::wstring target;
};
