#pragma once

#include "../nebula.h"
#include "../db/database.h"

#include <orbis/UserService.h>
#include <functional>
#include <string>

// Installs standalone avatar files by copying them to AVATAR_DEST.
// PKG files are staged in PKG_INSTALL_DIR; this class does not start
// the PS4 package installer automatically.
class Installer {
public:
    explicit Installer(OrbisUserServiceUserId userId);

    bool installAvatar(const ContentEntry& entry,
                       std::function<void(bool, std::string)> cb);

    bool installTheme(const ContentEntry& entry,
                      std::function<void(bool, std::string)> cb);

    bool isPkgInstallPending(const std::string& contentId);

    void notify(const std::string& title, const std::string& msg);

private:
    OrbisUserServiceUserId userId_;

    bool copyFile(const std::string& src, const std::string& dst);
    bool launchPkgInstall(const std::string& pkgPath);
    void ensureDir(const std::string& path);
};
