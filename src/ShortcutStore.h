#pragma once

#include <vector>

#include "Shortcut.h"

// Reads and writes the shortcut list on disk.
class ShortcutStore {
public:
    // Returns an empty list when the file is missing or cannot be read.
    std::vector<Shortcut> Load() const;

    bool Save(const std::vector<Shortcut>& shortcuts) const;
};
