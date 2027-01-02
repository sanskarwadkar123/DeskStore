#include "DistributionProfile.h"

#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QRegularExpression>
#include <QStringList>

namespace DistributionProfile
{
Info fromOsRelease(const QByteArray &contents, bool ostreeBooted)
{
    QHash<QString, QString> values;
    for (auto line : QString::fromUtf8(contents).split('\n')) {
        line = line.trimmed();
        if (line.isEmpty() || line.startsWith('#')) continue;
        const auto equals = line.indexOf('=');
        if (equals <= 0) continue;
        const auto key = line.left(equals);
        if (key != "ID" && key != "ID_LIKE" && key != "VARIANT_ID" && key != "VERSION_ID") continue;
        auto value = line.mid(equals + 1).trimmed();
        if (value.size() >= 2 && ((value.startsWith('"') && value.endsWith('"'))
            || (value.startsWith('\'') && value.endsWith('\''))))
            value = value.mid(1, value.size() - 2);
        values.insert(key, value.toLower());
    }

    Info info;
    info.id = values.value("ID");
    const auto variant = values.value("VARIANT_ID");
    const auto like = values.value("ID_LIKE").split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    static const QRegularExpression token("\\A[a-z0-9][a-z0-9._-]*\\z");
    if (!token.match(info.id).hasMatch()) {
        info.id.clear();
        info.blockedReason = "Missing or invalid system distribution ID.";
        return info;
    }

    const QStringList immutableIds{"bazzite", "bluefin", "aurora", "silverblue", "kinoite", "ublue", "coreos", "opensuse-microos", "microos", "aeon", "kalpa", "opensuse-aeon", "opensuse-kalpa", "opensuse-leap-micro", "sl-micro"};
    const QStringList immutableVariants{"silverblue", "kinoite", "sericea", "onyx", "coreos", "iot", "atomic", "sway-atomic", "budgie-atomic", "bootc", "microos", "transactional", "aeon", "kalpa"};
    if (ostreeBooted || immutableIds.contains(info.id) || immutableVariants.contains(variant)
        || variant.contains("atomic") || variant.contains("ostree")) {
        info.blockedReason = "Immutable/image-based Linux deployments are not supported by the package transaction engine.";
        return info;
    }

    const QStringList enterprise{"rhel", "centos", "rocky", "almalinux", "ol", "scientific"};
    if (enterprise.contains(info.id) || like.contains("rhel") || like.contains("centos")) {
        info.manager = "dnf";
        info.blockedReason = "Enterprise Linux package catalogs are not yet supported.";
        return info;
    }
    if (info.id == "opensuse" || info.id == "opensuse-leap" || info.id == "opensuse-tumbleweed" || info.id == "opensuse-slowroll") {
        info.manager = "zypper";
        const auto version = values.value("VERSION_ID");
        info.profile = (info.id == "opensuse-leap" || info.id == "opensuse")
            && (version == "15" || version.startsWith("15.")) ? "opensuse-plasma5" : "opensuse";
        return info;
    }
    if (info.id.startsWith("opensuse-") || info.id == "sles"
        || like.contains("suse") || like.contains("opensuse")) {
        info.manager = "zypper";
        info.blockedReason = "This SUSE distribution does not have a verified package catalog.";
        return info;
    }

    // Prefer a distribution's explicit base. Mint LMDE therefore uses Debian,
    // while ordinary Mint (ID_LIKE="ubuntu debian") uses Ubuntu packages.
    if (info.id == "ubuntu" || info.id == "debian" || info.id == "arch" || info.id == "fedora") {
        info.profile = info.id;
    } else {
        const bool deb = like.contains("ubuntu") || like.contains("debian");
        const bool arch = like.contains("arch") || like.contains("archlinux");
        const bool fedora = like.contains("fedora");
        if (int(deb) + int(arch) + int(fedora) > 1) {
            info.blockedReason = "Conflicting distribution family identifiers.";
            return info;
        }
        if (deb) info.profile = like.contains("ubuntu") ? "ubuntu" : "debian";
        else if (arch) info.profile = "arch";
        else if (fedora) info.profile = "fedora";
        else if (like.isEmpty()) {
            // Known aliases for distributions that omit ID_LIKE.
            if (QStringList{"linuxmint", "zorin", "pop", "elementary", "neon"}.contains(info.id)) info.profile = "ubuntu";
            else if (QStringList{"lmde", "kali", "mx", "devuan"}.contains(info.id)) info.profile = "debian";
            else if (QStringList{"archlinux", "endeavouros", "manjaro", "cachyos", "garuda", "omarchy"}.contains(info.id)) info.profile = "arch";
            else if (QStringList{"nobara", "ultramarine"}.contains(info.id)) info.profile = "fedora";
        }
    }
    if (info.profile == "ubuntu" || info.profile == "debian") info.manager = "apt";
    else if (info.profile == "arch") info.manager = "pacman";
    else if (info.profile == "fedora") info.manager = "dnf";
    else info.blockedReason = "No supported native package family was detected.";
    return info;
}

Info detect()
{
#ifdef Q_OS_LINUX
    const QString path = QFileInfo::exists("/etc/os-release") ? "/etc/os-release" : "/usr/lib/os-release";
    QFile file(path);
    if (file.open(QIODevice::ReadOnly) && file.size() <= 65536)
        return fromOsRelease(file.readAll(), QFileInfo::exists("/run/ostree-booted"));
#endif
    Info info;
    info.blockedReason = "Linux distribution information is unavailable.";
    return info;
}
}
