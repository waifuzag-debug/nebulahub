
#pragma once

#include "../nebula.h"

#include <string>
#include <vector>
#include <unordered_map>
#include <cstdint>

struct ContentEntry {
    std::string id;
    std::string name;

    ContentType type = ContentType::Avatar;

    std::string category;
    std::string subcategory;

    bool animated = false;

    std::string previewUrl;
    std::string downloadUrl;

    std::string pkgStubUrl;
    std::string pkgPayloadUrl;

    uint64_t fileSize = 0;
    uint64_t stubSize = 0;
    uint64_t payloadSize = 0;

    std::string fileFormat;
    std::string source;
    std::string installMethod;

    std::vector<std::string> tags;

    InstallState installState = InstallState::None;

    bool favorite = false;

    std::string localPath;
    std::string localStubPath;
    std::string localPayloadPath;
};

class Database {
public:
    Database();

    void load(const std::string& path);
    void save(const std::string& path);

    void importManifest(const std::string& jsonText);

    bool isStale() const;

    std::vector<ContentEntry*> all();

    std::vector<ContentEntry*> byType(ContentType type);

    std::vector<ContentEntry*> byCategory(
        ContentType type,
        const std::string& category
    );

    std::vector<ContentEntry*> favorites();

    std::vector<ContentEntry*> installed();

    std::vector<ContentEntry*> search(
        const std::string& query,
        ContentType filter,
        bool animatedOnly
    );

    ContentEntry* byId(const std::string& id);

    void toggleFavorite(const std::string& id);

    void setInstallState(
        const std::string& id,
        InstallState state,
        const std::string& localPath = ""
    );

    std::vector<std::string> avatarCategories();

    std::vector<std::string> themeCategories();

    size_t totalAvatars() const;

    size_t totalThemes() const;

private:
    std::unordered_map<std::string, ContentEntry> entries_;

    std::string dbPath_;

    uint64_t manifestTimestamp_ = 0;

    void parseJson(const std::string& json);

    std::string serializeJson() const;

    static std::string lower(const std::string& value);

    static bool contains(
        const std::string& haystack,
        const std::string& needle
    );
};
