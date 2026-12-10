#pragma once

#include <vector>

#include "core/Shortcut.h"

// Reads the shortcuts that are pinned to the Windows taskbar.
class TaskbarPins {
public:
    // Returns one shortcut per pinned link that points to a file.
    // Links to Store apps have no file path and are left out.
    static std::vector<Shortcut> Load();
};
