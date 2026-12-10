#include "core/SectionStore.h"

#include <fstream>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>

#include "core/TextEncoding.h"
#include "core/TextUtil.h"

namespace {

constexpr const char* kHeader = "# Dashboard shortcuts v2";
constexpr const char* kDefaultSection = "General";
constexpr char kSeparator = '\t';

} // namespace

SectionStore::SectionStore(std::filesystem::path file)
    : file_(std::move(file))
{
}

std::vector<Section> SectionStore::Load() const
{
    std::vector<Section> sections;
    std::vector<Section> fallback;
    fallback.push_back(Section{TextEncoding::FromUtf8(kDefaultSection), {}});

    if (file_.empty()) {
        return fallback;
    }

    std::ifstream file(file_, std::ios::binary);
    if (!file) {
        return fallback;
    }

    std::ostringstream buffer;
    buffer << file.rdbuf();
    const std::string content = buffer.str();

    int current = -1;
    std::size_t start = 0;

    while (start < content.size()) {
        const std::size_t end = content.find('\n', start);
        const std::size_t length = (end == std::string::npos) ? std::string::npos : end - start;

        std::string line = content.substr(start, length);
        start = (end == std::string::npos) ? content.size() : end + 1;

        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        if (line.empty() || line[0] == '#') {
            continue;
        }

        if (line.front() == '[' && line.back() == ']') {
            std::wstring name = TextEncoding::FromUtf8(line.substr(1, line.size() - 2));
            name = TextUtil::SanitizeSectionName(name);
            if (name.empty()) {
                name = L"Section";
            }

            sections.push_back(Section{name, {}});
            current = static_cast<int>(sections.size()) - 1;
            continue;
        }

        const std::size_t separator = line.find(kSeparator);
        if (separator == std::string::npos) {
            continue;
        }

        Shortcut shortcut;
        shortcut.name = TextEncoding::FromUtf8(line.substr(0, separator));
        shortcut.target = TextEncoding::FromUtf8(line.substr(separator + 1));

        if (shortcut.target.empty()) {
            continue;
        }

        if (current < 0) {
            sections.push_back(Section{TextEncoding::FromUtf8(kDefaultSection), {}});
            current = static_cast<int>(sections.size()) - 1;
        }

        sections[static_cast<std::size_t>(current)].items.push_back(std::move(shortcut));
    }

    if (sections.empty()) {
        return fallback;
    }

    return sections;
}

bool SectionStore::Save(const std::vector<Section>& sections) const
{
    if (file_.empty()) {
        return false;
    }

    std::string content = kHeader;
    content += "\r\n";

    for (const Section& section : sections) {
        content += "[";
        content += TextEncoding::ToUtf8(TextUtil::SanitizeSectionName(section.name));
        content += "]\r\n";

        for (const Shortcut& shortcut : section.items) {
            content += TextEncoding::ToUtf8(shortcut.name);
            content += kSeparator;
            content += TextEncoding::ToUtf8(shortcut.target);
            content += "\r\n";
        }
    }

    std::filesystem::path temporary = file_;
    temporary += L".tmp";

    {
        std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
        if (!file) {
            return false;
        }

        file.write(content.data(), static_cast<std::streamsize>(content.size()));
        if (!file) {
            return false;
        }
    }

    std::error_code error;
    std::filesystem::rename(temporary, file_, error);
    if (error) {
        std::filesystem::remove(file_, error);
        error.clear();
        std::filesystem::rename(temporary, file_, error);
    }

    return !error;
}
