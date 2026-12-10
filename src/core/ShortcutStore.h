#pragma once

#include <filesystem>
#include <vector>

#include "core/Shortcut.h"

// Reads and writes a list of shortcuts in one file.
class ShortcutStore {
public:
    explicit ShortcutStore(std::filesystem::path file);

    // Returns an empty list when the file is missing or cannot be read.
    std::vector<Shortcut> Load() const;

    bool Save(const std::vector<Shortcut>& shortcuts) const;

private:
    std::filesystem::path file_;
};
