#pragma once

#include <filesystem>
#include <vector>

#include "core/Section.h"

// Reads and writes the sections of one page in one file.
class SectionStore {
public:
    explicit SectionStore(std::filesystem::path file);

    // Always returns at least one section, named "General".
    // Older files without sections are read into "General".
    std::vector<Section> Load() const;

    bool Save(const std::vector<Section>& sections) const;

private:
    std::filesystem::path file_;
};
