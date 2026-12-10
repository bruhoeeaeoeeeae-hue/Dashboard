#include "ShortcutStore.h"

#include <fstream>
#include <sstream>
#include <string>
#include <system_error>

#include "AppPaths.h"
#include "TextEncoding.h"

namespace {

constexpr const char* kHeader = "# Dashboard shortcuts v1";
constexpr char kSeparator = '\t';

} // namespace

std::vector<Shortcut> ShortcutStore::Load() const
{
    std::vector<Shortcut> shortcuts;

    const std::filesystem::path path = AppPaths::ShortcutFile();
    if (path.empty()) {
        return shortcuts;
    }

    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return shortcuts;
    }

    std::ostringstream buffer;
    buffer << file.rdbuf();
    const std::string content = buffer.str();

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

        const std::size_t separator = line.find(kSeparator);
        if (separator == std::string::npos) {
            continue;
        }

        Shortcut shortcut;
        shortcut.name = TextEncoding::FromUtf8(line.substr(0, separator));
        shortcut.target = TextEncoding::FromUtf8(line.substr(separator + 1));

        if (!shortcut.target.empty()) {
            shortcuts.push_back(std::move(shortcut));
        }
    }

    return shortcuts;
}

bool ShortcutStore::Save(const std::vector<Shortcut>& shortcuts) const
{
    const std::filesystem::path path = AppPaths::ShortcutFile();
    if (path.empty()) {
        return false;
    }

    std::string content = kHeader;
    content += "\r\n";

    for (const Shortcut& shortcut : shortcuts) {
        content += TextEncoding::ToUtf8(shortcut.name);
        content += kSeparator;
        content += TextEncoding::ToUtf8(shortcut.target);
        content += "\r\n";
    }

    std::filesystem::path temporary = path;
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
    std::filesystem::rename(temporary, path, error);
    if (error) {
        std::filesystem::remove(path, error);
        error.clear();
        std::filesystem::rename(temporary, path, error);
    }

    return !error;
}
