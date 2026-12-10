#pragma once

#include <string>
#include <vector>

#include "core/Shortcut.h"

// A named group of shortcuts on one page.
struct Section {
    std::wstring name;
    std::vector<Shortcut> items;
};
