
#include "database.h"

#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <ctime>
#include <cstdlib>
#include <cstdint>

namespace {

class JsonParser {
public:
    explicit JsonParser(const std::string& input)
        : input_(input), pos_(0) {}

    bool parseValue(ContentEntry& entry) {
        skipWhitespace();

        if (!consume('{')) return false;

        while (true) {
            skipWhitespace();

            if (consume('}')) return true;

            std::string key;

            if (!parseString(key)) return false;

            skipWhitespace();

            if (!consume(':')) return false;

            skipWhitespace();

            if (key == "tags") {
                if (!parseStringArray(entry.tags)) return false;
            }
            else if (key == "id") {
                if (!parseString(entry.id)) return false;
            }
            else if (key == "name") {
                if (!parseString(entry.name)) return false;
            }
            else if (key == "type") {
                std::string value;
                if (!parseString(value)) return false;
                entry.type = value == "theme"
                    ? ContentType::Theme
                    : ContentType::Avatar;
            }
            else if (key == "category") {
                if (!parseString(entry.category)) return false;
            }
            else if (key == "subcategory") {
                if (!parseString(entry.subcategory)) return false;
            }
            else if (key == "animated") {
                if (!parseBool(entry.animated)) return false;
            }
            else if (key == "preview_url") {
                if (!parseString(entry.previewUrl)) return false;
            }
            else if (key == "download_url") {
                if (!parseString(entry.downloadUrl)) return false;
            }
            else if (key == "pkg_stub_url") {
                if (!parseString(entry.pkgStubUrl)) return false;
            }
            else if (key == "pkg_payload_url") {
                if (!parseString(entry.pkgPayloadUrl)) return false;
            }
            else if (key == "file_size") {
                if (!parseUint(entry.fileSize)) return false;
            }
            else if (key == "stub_size") {
                if (!parseUint(entry.stubSize)) return false;
            }
            else if (key == "payload_size") {
                if (!parseUint(entry.payloadSize)) return false;
            }
            else if (key == "file_format") {
                if (!parseString(entry.fileFormat)) return false;
            }
            else if (key == "source") {
                if (!parseString(entry.source)) return false;
            }
            else if (key == "install_method") {
                if (!parseString(entry.installMethod)) return false;
            }
            else if (key == "favorite") {
                if (!parseBool(entry.favorite)) return false;
            }
            else if (key == "install_state") {
                uint64_t value = 0;
                if (!parseUint(value)) return false;

                if (value <= static_cast<uint64_t>(InstallState::Error)) {
                    entry.installState = static_cast<InstallState>(value);
                }
            }
            else if (key == "local_path") {
                if (!parseString(entry.localPath)) return false;
            }
            else if (key == "local_stub_path") {
                if (!parseString(entry.localStubPath)) return false;
            }
            else if (key == "local_payload_path") {
                if (!parseString(entry.localPayloadPath)) return false;
            }
            else {
                if (!skipValue()) return false;
            }

            skipWhitespace();

            if (consume('}')) return true;

            if (!consume(',')) return false;
        }
    }

    bool parseRoot(
        std::unordered_map<std::string, ContentEntry>& entries,
        uint64_t& timestamp
    ) {
        skipWhitespace();

        if (!consume('{')) return false;

        while (true) {
            skipWhitespace();

            if (consume('}')) return true;

            std::string key;

            if (!parseString(key)) return false;

            skipWhitespace();

            if (!consume(':')) return false;

            skipWhitespace();

            if (key == "timestamp") {
                if (!parseUint(timestamp)) return false;
            }
            else if (key == "entries") {
                if (!parseEntries(entries)) return false;
            }
            else {
                if (!skipValue()) return false;
            }

            skipWhitespace();

            if (consume('}')) return true;

            if (!consume(',')) return false;
        }
    }

private:
    const std::string& input_;
    size_t pos_;

    void skipWhitespace() {
        while (pos_ < input_.size() &&
               std::isspace(static_cast<unsigned char>(input_[pos_]))) {
            ++pos_;
        }
    }

    bool consume(char c) {
        if (pos_ >= input_.size() || input_[pos_] != c) {
            return false;
        }

        ++pos_;
        return true;
    }

    bool parseString(std::string& output) {
        if (!consume('"')) return false;

        output.clear();

        while (pos_ < input_.size()) {
            char c = input_[pos_++];

            if (c == '"') return true;

            if (c == '\\') {
                if (pos_ >= input_.size()) return false;

                char escaped = input_[pos_++];

                switch (escaped) {
                    case '"': output += '"'; break;
                    case '\\': output += '\\'; break;
                    case '/': output += '/'; break;
                    case 'b': output += '\b'; break;
                    case 'f': output += '\f'; break;
                    case 'n': output += '\n'; break;
                    case 'r': output += '\r'; break;
                    case 't': output += '\t'; break;

                    case 'u': {
                        if (pos_ + 4 > input_.size()) return false;

                        unsigned int code = 0;

                        for (int i = 0; i < 4; ++i) {
                            char h = input_[pos_++];

                            code <<= 4;

                            if (h >= '0' && h <= '9') code |= h - '0';
                            else if (h >= 'a' && h <= 'f') code |= h - 'a' + 10;
                            else if (h >= 'A' && h <= 'F') code |= h - 'A' + 10;
                            else return false;
                        }

                        if (code <= 0x7F) {
                            output += static_cast<char>(code);
                        }
                        else if (code <= 0x7FF) {
                            output += static_cast<char>(0xC0 | (code >> 6));
                            output += static_cast<char>(0x80 | (code & 0x3F));
                        }
                        else {
                            output += static_cast<char>(0xE0 | (code >> 12));
                            output += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
                            output += static_cast<char>(0x80 | (code & 0x3F));
                        }

                        break;
                    }

                    default:
                        return false;
                }
            }
            else {
                output += c;
            }
        }

        return false;
    }

    bool parseBool(bool& value) {
        if (input_.compare(pos_, 4, "true") == 0) {
            pos_ += 4;
            value = true;
            return true;
        }

        if (input_.compare(pos_, 5, "false") == 0) {
            pos_ += 5;
            value = false;
            return true;
        }

        return false;
    }

    bool parseUint(uint64_t& value) {
        value = 0;

        size_t start = pos_;

        while (pos_ < input_.size() &&
               std::isdigit(static_cast<unsigned char>(input_[pos_]))) {
            unsigned int digit = input_[pos_] - '0';

            if (value > (UINT64_MAX - digit) / 10) return false;

            value = value * 10 + digit;
            ++pos_;
        }

        return pos_ > start;
    }

    bool parseStringArray(std::vector<std::string>& output) {
        if (!consume('[')) return false;

        skipWhitespace();

        if (consume(']')) return true;

        while (true) {
            skipWhitespace();

            std::string value;

            if (!parseString(value)) return false;

            output.push_back(value);

            skipWhitespace();

            if (consume(']')) return true;

            if (!consume(',')) return false;
        }
    }

    bool skipValue() {
        skipWhitespace();

        if (pos_ >= input_.size()) return false;

        if (input_[pos_] == '"') {
            std::string ignored;
            return parseString(ignored);
        }

        if (input_[pos_] == '{') {
            ++pos_;

            while (true) {
                skipWhitespace();

                if (consume('}')) return true;

                std::string key;

                if (!parseString(key)) return false;

                skipWhitespace();

                if (!consume(':')) return false;

                if (!skipValue()) return false;

                skipWhitespace();

                if (consume('}')) return true;

                if (!consume(',')) return false;
            }
        }

        if (input_[pos_] == '[') {
            ++pos_;

            while (true) {
                skipWhitespace();

                if (consume(']')) return true;

                if (!skipValue()) return false;

                skipWhitespace();

                if (consume(']')) return true;

                if (!consume(',')) return false;
            }
        }

        if (input_.compare(pos_, 4, "true") == 0) {
            pos_ += 4;
            return true;
        }

        if (input_.compare(pos_, 5, "false") == 0) {
            pos_ += 5;
            return true;
        }

        if (input_.compare(pos_, 4, "null") == 0) {
            pos_ += 4;
            return true;
        }

        while (pos_ < input_.size() &&
               (std::isdigit(static_cast<unsigned char>(input_[pos_])) ||
                input_[pos_] == '-' || input_[pos_] == '.' ||
                input_[pos_] == 'e' || input_[pos_] == 'E' ||
                input_[pos_] == '+')) {
            ++pos_;
        }

        return true;
    }

    bool parseEntries(
        std::unordered_map<std::string, ContentEntry>& entries
    ) {
        if (!consume('[')) return false;

        skipWhitespace();

        if (consume(']')) return true;

        while (true) {
            ContentEntry entry;

            if (!parseValue(entry)) return false;

            if (!entry.id.empty()) {
                entries[entry.id] = entry;
            }

            skipWhitespace();

            if (consume(']')) return true;

            if (!consume(',')) return false;
        }
    }
};

std::string escapeJson(const std::string& value) {
    std::string output;

    for (unsigned char c : value) {
        switch (c) {
            case '"': output += "\\\""; break;
            case '\\': output += "\\\\"; break;
            case '\b': output += "\\b"; break;
            case '\f': output += "\\f"; break;
            case '\n': output += "\\n"; break;
            case '\r': output += "\\r"; break;
            case '\t': output += "\\t"; break;

            default:
                if (c < 0x20) {
                    const char hex[] = "0123456789abcdef";

                    output += "\\u00";
                    output += hex[(c >> 4) & 0x0F];
                    output += hex[c & 0x0F];
                }
                else {
                    output += static_cast<char>(c);
                }
        }
    }

    return output;
}

void writeString(
    std::ostringstream& output,
    const std::string& key,
    const std::string& value
) {
    output << "\"" << key << "\":\""
           << escapeJson(value) << "\"";
}

} // namespace

Database::Database() {}

void Database::load(const std::string& path) {
    dbPath_ = path;

    std::ifstream file(path.c_str());

    if (!file) return;

    std::ostringstream buffer;
    buffer << file.rdbuf();

    std::unordered_map<std::string, ContentEntry> loaded;
    uint64_t timestamp = 0;

    JsonParser parser(buffer.str());

    if (!parser.parseRoot(loaded, timestamp)) {
        return;
    }

    entries_.swap(loaded);
    manifestTimestamp_ = timestamp;
}

void Database::save(const std::string& path) {
    dbPath_ = path;

    std::ofstream file(path.c_str());

    if (!file) return;

    file << serializeJson();
}

void Database::importManifest(const std::string& jsonText) {
    std::unordered_map<std::string, ContentEntry> imported;
    uint64_t timestamp = 0;

    JsonParser parser(jsonText);

    if (!parser.parseRoot(imported, timestamp)) {
        return;
    }

    for (auto& item : imported) {
        auto old = entries_.find(item.first);

        if (old != entries_.end()) {
            ContentEntry& current = item.second;
            const ContentEntry& previous = old->second;

            current.installState = previous.installState;
            current.favorite = previous.favorite;

            current.localPath = previous.localPath;
            current.localStubPath = previous.localStubPath;
            current.localPayloadPath = previous.localPayloadPath;
        }
    }

    entries_.swap(imported);

    manifestTimestamp_ = static_cast<uint64_t>(time(nullptr));

    if (!dbPath_.empty()) {
        save(dbPath_);
    }
}

bool Database::isStale() const {
    if (manifestTimestamp_ == 0) return true;

    uint64_t now = static_cast<uint64_t>(time(nullptr));

    if (now < manifestTimestamp_) return true;

    return (now - manifestTimestamp_) > 86400;
}

std::string Database::serializeJson() const {
    std::ostringstream output;

    output << "{\"timestamp\":" << manifestTimestamp_
           << ",\"entries\":[";

    bool first = true;

    for (const auto& item : entries_) {
        const ContentEntry& e = item.second;

        if (!first) output << ",";

        first = false;

        output << "{";

        writeString(output, "id", e.id);
        output << ",";

        writeString(output, "name", e.name);
        output << ",";

        writeString(
            output,
            "type",
            e.type == ContentType::Theme ? "theme" : "avatar"
        );

        output << ",";

        writeString(output, "category", e.category);
        output << ",";

        writeString(output, "subcategory", e.subcategory);

        output << ",\"animated\":"
               << (e.animated ? "true" : "false");

        output << ",";

        writeString(output, "preview_url", e.previewUrl);
        output << ",";

        writeString(output, "download_url", e.downloadUrl);
        output << ",";

        writeString(output, "pkg_stub_url", e.pkgStubUrl);
        output << ",";

        writeString(output, "pkg_payload_url", e.pkgPayloadUrl);

        output << ",\"file_size\":" << e.fileSize;
        output << ",\"stub_size\":" << e.stubSize;
        output << ",\"payload_size\":" << e.payloadSize;

        output << ",";

        writeString(output, "file_format", e.fileFormat);
        output << ",";

        writeString(output, "source", e.source);
        output << ",";

        writeString(output, "install_method", e.installMethod);

        output << ",\"install_state\":"
               << static_cast<int>(e.installState);

        output << ",\"favorite\":"
               << (e.favorite ? "true" : "false");

        output << ",";

        writeString(output, "local_path", e.localPath);
        output << ",";

        writeString(output, "local_stub_path", e.localStubPath);
        output << ",";

        writeString(output, "local_payload_path", e.localPayloadPath);

        output << ",\"tags\":[";

        for (size_t i = 0; i < e.tags.size(); ++i) {
            if (i) output << ",";

            output << "\""
                   << escapeJson(e.tags[i])
                   << "\"";
        }

        output << "]}";
    }

    output << "]}";

    return output.str();
}

std::string Database::lower(const std::string& value) {
    std::string output = value;

    for (char& c : output) {
        c = static_cast<char>(
            std::tolower(static_cast<unsigned char>(c))
        );
    }

    return output;
}

bool Database::contains(
    const std::string& haystack,
    const std::string& needle
) {
    if (needle.empty()) return true;

    return lower(haystack).find(lower(needle)) != std::string::npos;
}

std::vector<ContentEntry*> Database::all() {
    std::vector<ContentEntry*> output;

    for (auto& item : entries_) {
        output.push_back(&item.second);
    }

    return output;
}

std::vector<ContentEntry*> Database::byType(ContentType type) {
    std::vector<ContentEntry*> output;

    for (auto& item : entries_) {
        if (item.second.type == type) {
            output.push_back(&item.second);
        }
    }

    return output;
}

std::vector<ContentEntry*> Database::byCategory(
    ContentType type,
    const std::string& category
) {
    std::vector<ContentEntry*> output;

    for (auto& item : entries_) {
        const ContentEntry& entry = item.second;

        if (entry.type == type &&
            lower(entry.category) == lower(category)) {
            output.push_back(&item.second);
        }
    }

    return output;
}

std::vector<ContentEntry*> Database::favorites() {
    std::vector<ContentEntry*> output;

    for (auto& item : entries_) {
        if (item.second.favorite) {
            output.push_back(&item.second);
        }
    }

    return output;
}

std::vector<ContentEntry*> Database::installed() {
    std::vector<ContentEntry*> output;

    for (auto& item : entries_) {
        if (item.second.installState == InstallState::Done) {
            output.push_back(&item.second);
        }
    }

    return output;
}

std::vector<ContentEntry*> Database::search(
    const std::string& query,
    ContentType filter,
    bool animatedOnly
) {
    std::vector<ContentEntry*> output;

    const bool allTypes = static_cast<int>(filter) == 255;

    for (auto& item : entries_) {
        ContentEntry& entry = item.second;

        if (!allTypes && entry.type != filter) {
            continue;
        }

        if (animatedOnly && !entry.animated) {
            continue;
        }

        bool match =
            contains(entry.name, query) ||
            contains(entry.category, query) ||
            contains(entry.subcategory, query);

        if (!match) {
            for (const std::string& tag : entry.tags) {
                if (contains(tag, query)) {
                    match = true;
                    break;
                }
            }
        }

        if (match) {
            output.push_back(&entry);
        }
    }

    std::sort(
        output.begin(),
        output.end(),
        [](const ContentEntry* a, const ContentEntry* b) {
            return a->name < b->name;
        }
    );

    return output;
}

ContentEntry* Database::byId(const std::string& id) {
    auto it = entries_.find(id);

    return it != entries_.end()
        ? &it->second
        : nullptr;
}

void Database::toggleFavorite(const std::string& id) {
    ContentEntry* entry = byId(id);

    if (entry) {
        entry->favorite = !entry->favorite;
    }
}

void Database::setInstallState(
    const std::string& id,
    InstallState state,
    const std::string& localPath
) {
    ContentEntry* entry = byId(id);

    if (!entry) return;

    entry->installState = state;

    if (!localPath.empty()) {
        entry->localPath = localPath;
    }
}

size_t Database::totalAvatars() const {
    size_t count = 0;

    for (const auto& item : entries_) {
        if (item.second.type == ContentType::Avatar) {
            ++count;
        }
    }

    return count;
}

size_t Database::totalThemes() const {
    size_t count = 0;

    for (const auto& item : entries_) {
        if (item.second.type == ContentType::Theme) {
            ++count;
        }
    }

    return count;
}

std::vector<std::string> Database::avatarCategories() {
    std::vector<std::string> categories;

    for (const auto& item : entries_) {
        const ContentEntry& entry = item.second;

        if (entry.type != ContentType::Avatar) continue;

        if (std::find(
            categories.begin(),
            categories.end(),
            entry.category
        ) == categories.end()) {
            categories.push_back(entry.category);
        }
    }

    std::sort(categories.begin(), categories.end());

    return categories;
}

std::vector<std::string> Database::themeCategories() {
    std::vector<std::string> categories;

    for (const auto& item : entries_) {
        const ContentEntry& entry = item.second;

        if (entry.type != ContentType::Theme) continue;

        if (std::find(
            categories.begin(),
            categories.end(),
            entry.category
        ) == categories.end()) {
            categories.push_back(entry.category);
        }
    }

    std::sort(categories.begin(), categories.end());

    return categories;
}
