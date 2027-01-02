#include "PackageOperationPolicy.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>

#ifdef Q_OS_LINUX
#include <sys/stat.h>
#endif

namespace PackageOperationPolicy
{
QStringList targets(const QString &distribution, const QString &id)
{
    // The privileged helper uses this immutable allowlist, never a user-provided catalog.
    if (distribution != "ubuntu" && distribution != "debian" && distribution != "arch" && distribution != "fedora" && distribution != "opensuse" && distribution != "opensuse-plasma5")
        return {};
    if (distribution == "opensuse" || distribution == "opensuse-plasma5") {
        if (id == "kde-plasma") return distribution == "opensuse-plasma5"
            ? QStringList{"plasma5-desktop", "plasma5-workspace", "plasma5-session"}
            : QStringList{"plasma6-desktop", "plasma6-workspace", "plasma6-session"};
        if (id == "gnome") return {"gnome-shell", "gnome-session"};
        if (id == "xfce") return {"xfce4-session", "xfwm4", "xfce4-panel", "xfdesktop"};
        return {};
    }
    if (distribution == "fedora") {
        if (id == "kde-plasma") return {"plasma-desktop", "plasma-workspace"};
        if (id == "gnome") return {"gnome-shell", "gnome-session", "gnome-session-wayland-session"};
        if (id == "xfce") return {"xfce4-session", "xfwm4", "xfce4-panel", "xfdesktop"};
        return {};
    }
    if (id == "kde-plasma")
        return {distribution == "arch" ? "plasma-meta" : "kde-plasma-desktop",
                "plasma-desktop", "plasma-workspace"};
    if (id == "gnome") {
        if (distribution == "arch") return {"gnome"};
        if (distribution == "debian") return {"gnome-core", "gnome-shell", "gnome-session"};
        return {"gnome-shell", "gnome-session"};
    }
    if (id == "xfce") return distribution == "arch" ? QStringList{"xfce4"}
        : QStringList{"xfce4", "xfce4-session", "xfwm4"};
    return {};
}

bool validTarget(const QString &name)
{
    static const QRegularExpression pattern(QStringLiteral("\\A[a-z0-9][a-z0-9._+@-]*[a-z0-9._@]\\z|\\A[a-z0-9]\\z"));
    return pattern.match(name).hasMatch();
}

bool archGroup(const QString &distribution, const QString &target)
{
    return distribution == "arch" && (target == "gnome" || target == "xfce4");
}

QStringList newlyInstalled(const QStringList &requested, const QStringList &before,
                           const QStringList &after)
{
    QStringList result;
    for (const auto &name : requested)
        if (validTarget(name) && !before.contains(name) && after.contains(name))
            result.append(name);
    result.removeDuplicates();
    return result;
}

QStringList removable(const QStringList &owned, const QStringList &installed)
{
    QStringList result;
    for (const auto &name : owned)
        if (validTarget(name) && installed.contains(name)) result.append(name);
    result.removeDuplicates();
    return result;
}

static bool validPackages(const QStringList &packages)
{
    if (packages.isEmpty()) return false;
    for (const auto &name : packages) if (!validTarget(name)) return false;
    return true;
}

PackageCommand installCommand(const QString &distribution, const QStringList &packages)
{
    if (!validPackages(packages)) return {};
    PackageCommand command;
    if (distribution == "arch")
        command = {"/usr/bin/pacman", {"-S", "--needed", "--noconfirm", "--"}};
    else if (distribution == "ubuntu" || distribution == "debian")
        command = {"/usr/bin/apt-get", {"-o", "DPkg::Lock::Timeout=60", "--assume-yes", "--no-remove", "install", "--"}};
    else if (distribution == "fedora")
        command = {"/usr/bin/dnf", {"--assumeyes", "--setopt=obsoletes=0", "install", "--"}};
    else if (distribution == "opensuse" || distribution == "opensuse-plasma5")
        command = {"/usr/bin/zypper", {"--non-interactive", "install", "--no-force-resolution", "--no-allow-vendor-change", "--no-allow-name-change", "--no-allow-arch-change", "--no-allow-downgrade", "--"}};
    else return {};
    command.arguments.append(packages);
    return command;
}

PackageCommand removeCommand(const QString &distribution, const QStringList &packages)
{
    if (!validPackages(packages)) return {};
    PackageCommand command;
    if (distribution == "arch")
        command = {"/usr/bin/pacman", {"-R", "--noconfirm", "--"}};
    else if (distribution == "ubuntu" || distribution == "debian")
        // dpkg refuses reverse dependency breakage instead of resolving it by removing other packages.
        command = {"/usr/bin/dpkg", {"--remove", "--"}};
    else if (distribution == "fedora" || distribution == "opensuse" || distribution == "opensuse-plasma5")
        // RPM exact-target erase refuses broken dependencies without cascading removal.
        command = {"/usr/bin/rpm", {"-e", "--"}};
    else return {};
    command.arguments.append(packages);
    return command;
}

bool transactionSucceeded(const QString &program, int exitCode)
{
    // Zypper informational success statuses: reboot or restart recommended.
    // The helper still verifies the native package database afterwards.
    return exitCode == 0 || (program == "/usr/bin/zypper" && (exitCode == 102 || exitCode == 103));
}

QString installationStatus(const QStringList &required, const QStringList &installed)
{
    if (required.isEmpty() || installed.isEmpty()) return "Unknown";
    int count = 0;
    for (const auto &name : required) if (installed.contains(name)) ++count;
    if (count == required.size()) return "Installed";
    return count == 0 ? "Not Installed" : "Partially Installed";
}

bool trustedExecutable(const QString &path)
{
#ifdef Q_OS_LINUX
    const QFileInfo info(path);
    if (!info.isAbsolute() || !info.isFile() || !info.isExecutable()) return false;
    const auto secure = [](const QString &name, bool directory) {
        struct stat st{};
        if (::stat(QFile::encodeName(name).constData(), &st) != 0) return false;
        return st.st_uid == 0 && !(st.st_mode & (S_IWGRP | S_IWOTH))
            && (directory ? S_ISDIR(st.st_mode) : S_ISREG(st.st_mode));
    };
    if (!secure(path, false)) return false;
    for (QString dir : {info.absolutePath(), QFileInfo(info.canonicalFilePath()).absolutePath()}) {
        for (;;) {
            if (!secure(dir, true)) return false;
            if (dir == "/") break;
            dir = QFileInfo(dir).absolutePath();
        }
    }
    return true;
#else
    Q_UNUSED(path);
    return false;
#endif
}
}
