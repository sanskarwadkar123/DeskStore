#include "TrustedStateDirectory.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>

#ifdef Q_OS_LINUX
#include <sys/stat.h>
#include <unistd.h>
#include <cerrno>
#include <cstring>
#endif

QString TrustedStateDirectory::ensure(const QString &parent, const QString &name, unsigned int owner)
{
#ifdef Q_OS_LINUX
    // The fixed production parent and all ancestors must be real, root-owned
    // directories with no group/other write permission. Never follow symlinks.
    if (!QDir::isAbsolutePath(parent) || name.isEmpty() || name == "." || name == ".."
        || name.contains('/') || name.contains(QChar::Null))
        return "Invalid trusted state directory path.";
    struct stat st{};
    for (QString path = QDir::cleanPath(parent);;) {
        if (::lstat(QFile::encodeName(path).constData(), &st) != 0)
            return QString("Cannot inspect %1: %2").arg(path, QString::fromLocal8Bit(std::strerror(errno)));
        // Production owner is root; a writable ancestor is never accepted.
        if (!S_ISDIR(st.st_mode) || st.st_uid != owner || (st.st_mode & 0022))
            return QString("Unsafe state parent %1 (expected a non-writable-by-others, owner-controlled directory).").arg(path);
        if (path == "/") break;
        path = QFileInfo(path).absolutePath();
    }
    return ensurePrivateChild(parent, name, owner);
#else
    Q_UNUSED(parent); Q_UNUSED(name); Q_UNUSED(owner);
    return "Trusted state directories require Linux.";
#endif
}

QString TrustedStateDirectory::ensurePrivateChild(const QString &parent, const QString &name, unsigned int owner)
{
#ifdef Q_OS_LINUX
    if (!QDir::isAbsolutePath(parent) || name.isEmpty() || name == "." || name == ".."
        || name.contains('/') || name.contains(QChar::Null)) return "Invalid trusted state directory path.";
    struct stat st{};
    const QString path = QDir(parent).filePath(name);
    const QByteArray native = QFile::encodeName(path);
    if (::mkdir(native.constData(), 0700) != 0 && errno != EEXIST)
        return QString("Cannot create %1: %2").arg(path, QString::fromLocal8Bit(std::strerror(errno)));
    if (::lstat(native.constData(), &st) != 0 || !S_ISDIR(st.st_mode) || st.st_uid != owner)
        return QString("Unsafe state directory %1 (not an owner-controlled real directory).").arg(path);
    if (st.st_mode & 0022) {
        // Older builds could create a group-writable directory. Only replace
        // an EMPTY one; never trust, delete, or chmod its existing ledger data.
        if (::rmdir(native.constData()) != 0)
            return QString("Unsafe non-empty state directory %1; administrator inspection is required.").arg(path);
        if (::mkdir(native.constData(), 0700) != 0)
            return QString("Cannot recreate private state directory %1: %2").arg(path, QString::fromLocal8Bit(std::strerror(errno)));
    }
    if (::lstat(native.constData(), &st) != 0 || !S_ISDIR(st.st_mode) || st.st_uid != owner || (st.st_mode & 0022))
        return QString("Could not verify secure state directory %1.").arg(path);
    return {};
#else
    Q_UNUSED(parent); Q_UNUSED(name); Q_UNUSED(owner);
    return "Trusted state directories require Linux.";
#endif
}
