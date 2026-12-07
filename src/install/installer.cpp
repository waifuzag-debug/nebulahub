// NEBULA HUB — Installer
// Avatar files are copied to AVATAR_DEST.
// PKGs are staged in PKG_INSTALL_DIR. The PS4 package installation
// must still be started by the user through the supported GoldHEN UI.

#include "installer.h"

#include <cstdio>
#include <sys/stat.h>
#include <unistd.h>

Installer::Installer(OrbisUserServiceUserId userId) : userId_(userId) {
    ensureDir(AVATAR_DEST);
    ensureDir(PKG_INSTALL_DIR);
}

void Installer::ensureDir(const std::string& path) {
    if (mkdir(path.c_str(), 0755) != 0) {
        struct stat st{};
        if (stat(path.c_str(), &st) != 0 || !S_ISDIR(st.st_mode)) {
            printf("[NEBULA HUB] Could not create directory: %s\n", path.c_str());
        }
    }
}

bool Installer::copyFile(const std::string& src, const std::string& dst) {
    FILE* fin = fopen(src.c_str(), "rb");
    if (!fin) return false;

    FILE* fout = fopen(dst.c_str(), "wb");
    if (!fout) {
        fclose(fin);
        return false;
    }

    char buffer[64 * 1024];
    bool ok = true;
    size_t count = 0;

    while ((count = fread(buffer, 1, sizeof(buffer), fin)) > 0) {
        if (fwrite(buffer, 1, count, fout) != count) {
            ok = false;
            break;
        }
    }

    if (ferror(fin)) ok = false;
    if (fflush(fout) != 0) ok = false;
    if (fclose(fin) != 0) ok = false;
    if (fclose(fout) != 0) ok = false;

    if (!ok) {
        unlink(dst.c_str());
        return false;
    }

    struct stat sourceStat{};
    struct stat destinationStat{};
    if (stat(src.c_str(), &sourceStat) != 0 ||
        stat(dst.c_str(), &destinationStat) != 0 ||
        !S_ISREG(destinationStat.st_mode) ||
        sourceStat.st_size != destinationStat.st_size ||
        destinationStat.st_size <= 0) {
        unlink(dst.c_str());
        return false;
    }

    return true;
}

bool Installer::installAvatar(const ContentEntry& entry,
                              std::function<void(bool, std::string)> cb) {
    if (entry.localPath.empty()) {
        cb(false, "File not downloaded");
        return false;
    }

    if (entry.fileFormat == "xavatar_fpkg") {
        const std::string filename = entry.id + ".pkg";
        const std::string destination = std::string(PKG_INSTALL_DIR) + filename;

        if (!copyFile(entry.localPath, destination)) {
            cb(false, "Could not stage avatar PKG");
            return false;
        }

        const std::string message =
            "Avatar PKG copied to /data/pkg/. Open GoldHEN Package Installer "
            "to start installation; it was not installed automatically.";
        notify("NEBULA HUB", message);
        cb(true, destination);
        return true;
    }

    const std::string filename = entry.id + ".xavatar";
    const std::string destination = std::string(AVATAR_DEST) + filename;

    if (!copyFile(entry.localPath, destination)) {
        cb(false, "Avatar copy failed");
        return false;
    }

    notify("NEBULA HUB",
           std::string("Avatar copied. Open Avatar Changer to apply: ") + entry.name);
    cb(true, destination);
    return true;
}

bool Installer::installTheme(const ContentEntry& entry,
                             std::function<void(bool, std::string)> cb) {
    if (entry.localStubPath.empty() || entry.localPayloadPath.empty()) {
        cb(false, "Theme files not downloaded");
        return false;
    }

    const std::string stub =
        std::string(PKG_INSTALL_DIR) + entry.id + "_1.pkg";
    const std::string payload =
        std::string(PKG_INSTALL_DIR) + entry.id + "_2.pkg";

    if (!copyFile(entry.localStubPath, stub)) {
        cb(false, "Could not copy theme stub PKG");
        return false;
    }

    if (!copyFile(entry.localPayloadPath, payload)) {
        unlink(stub.c_str());
        cb(false, "Could not copy theme payload PKG");
        return false;
    }

    const std::string message =
        "Theme PKG files copied to /data/pkg/. Open GoldHEN Package Installer "
        "to start installation; installation was not started automatically.";
    notify("NEBULA HUB", message);
    cb(true, stub);
    return true;
}

// This function verifies that a non-empty PKG exists at the staging path.
// It deliberately does not claim that the PS4 package installer was launched.
bool Installer::launchPkgInstall(const std::string& pkgPath) {
    struct stat st{};
    return stat(pkgPath.c_str(), &st) == 0 &&
           S_ISREG(st.st_mode) &&
           st.st_size > 0;
}

bool Installer::isPkgInstallPending(const std::string& contentId) {
    const std::string stub =
        std::string(PKG_INSTALL_DIR) + contentId + "_1.pkg";
    struct stat st{};
    return stat(stub.c_str(), &st) == 0 &&
           S_ISREG(st.st_mode) &&
           st.st_size > 0;
}

void Installer::notify(const std::string& title, const std::string& msg) {
    printf("[NEBULA HUB] %s: %s\n", title.c_str(), msg.c_str());
}
