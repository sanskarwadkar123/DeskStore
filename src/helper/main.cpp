#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLockFile>
#include <QProcess>
#include <QProcessEnvironment>
#include <QSaveFile>
#include <QSysInfo>
#include <QTextStream>
#include "../services/PackageOperationPolicy.h"
#include "../core/DistributionProfile.h"
#include "TrustedStateDirectory.h"

#ifdef Q_OS_LINUX
#include <sys/stat.h>
#include <unistd.h>
#endif

using namespace PackageOperationPolicy;

static int fail(const QString &message)
{
    QTextStream(stderr) << "DeskStore helper: " << message << Qt::endl;
    return 1;
}

namespace {
const QString stateDirectory = "/var/lib/deskstore";

bool securePath(const QString &path, bool directory)
{
#ifdef Q_OS_LINUX
    struct stat st{};
    return ::lstat(QFile::encodeName(path).constData(), &st) == 0
        && st.st_uid == 0 && !(st.st_mode & (S_IWGRP | S_IWOTH))
        && (directory ? S_ISDIR(st.st_mode) : S_ISREG(st.st_mode));
#else
    Q_UNUSED(path);
    Q_UNUSED(directory);
    return false;
#endif
}

QProcessEnvironment cleanEnvironment()
{
    QProcessEnvironment environment;
    environment.insert("PATH", "/usr/sbin:/usr/bin:/sbin:/bin");
    environment.insert("HOME", "/root");
    environment.insert("LC_ALL", "C");
    environment.insert("DEBIAN_FRONTEND", "noninteractive");
    environment.insert("APT_LISTCHANGES_FRONTEND", "none");
    return environment;
}

bool query(const QString &program, const QStringList &arguments, QString &output)
{
    if (!trustedExecutable(program)) return false;
    QProcess process;
    process.setProcessEnvironment(cleanEnvironment());
    process.setWorkingDirectory("/");
    process.start(program, arguments);
    if (!process.waitForStarted(5000)) return false;
    process.closeWriteChannel();
    if (!process.waitForFinished(30000)) {
        process.kill(); // read-only query, never a package transaction
        process.waitForFinished();
        return false;
    }
    output = QString::fromUtf8(process.readAllStandardOutput());
    return process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0;
}

bool installedPackages(const QString &distribution, QStringList &packages)
{
    QString output;
    const bool arch = distribution == "arch";
    const bool rpm = distribution == "fedora" || distribution == "opensuse" || distribution == "opensuse-plasma5";
    if (arch) {
        if (!query("/usr/bin/pacman", {"-Qq"}, output)) return false;
    } else if (rpm) {
        if (!query("/usr/bin/rpm", {"-qa", "--queryformat", "%{NAME}\\n"}, output)) return false;
    } else if (!query("/usr/bin/dpkg-query", {"-W", "-f=${Package}\\t${db:Status-Status}\\n"}, output)) {
        return false;
    }

    for (const auto &line : output.split('\n', Qt::SkipEmptyParts)) {
        const auto fields = line.split('\t');
        if (arch || rpm || (fields.size() == 2 && fields.at(1).trimmed() == "installed")) {
            const auto name = fields.first().trimmed();
            if (!name.isEmpty()) packages.append(name);
        }
    }
    packages.removeDuplicates();
    return !packages.isEmpty();
}

bool resolveTargets(const QString &distribution, const QStringList &requested, QStringList &packages)
{
    for (const auto &name : requested) {
        if (!archGroup(distribution, name)) {
            packages.append(name);
            continue;
        }
        QString output;
        if (!query("/usr/bin/pacman", {"-Sgq", "--", name}, output)) return false;
        const auto members = output.split('\n', Qt::SkipEmptyParts);
        if (members.isEmpty()) return false;
        for (const auto &member : members) packages.append(member.trimmed());
    }
    packages.removeDuplicates();
    for (const auto &name : packages) if (!validTarget(name)) return false;
    return !packages.isEmpty();
}

bool readLedger(const QString &path, QStringList &packages)
{
    if (!QFileInfo::exists(path)) return !QFileInfo(path).isSymLink();
    if (!securePath(path, false)) return false;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() > 1024 * 1024) return false;
    for (const auto &name : QString::fromUtf8(file.readAll()).split('\n', Qt::SkipEmptyParts)) {
        if (!validTarget(name)) return false;
        packages.append(name);
    }
    packages.removeDuplicates();
    return true;
}

bool writeLedger(const QString &path, const QStringList &packages)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) return false;
    const auto data = (packages.join('\n') + '\n').toUtf8();
    return file.write(data) == data.size() && file.commit();
}

bool desktopInUse(const QString &id)
{
    const QStringList processNames = id == "kde-plasma"
        ? QStringList{"plasmashell", "kwin_wayland", "kwin_x11", "startplasma-way"}
        : (id == "gnome" ? QStringList{"gnome-shell", "gnome-session-b"}
                         : QStringList{"xfce4-session", "xfwm4", "xfce4-panel"});
    QDir proc("/proc");
    const auto entries = proc.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    bool observedProcess = false;
    for (const auto &entry : entries) {
        bool numeric = false;
        entry.toUInt(&numeric);
        if (!numeric) continue;
        QFile comm(proc.filePath(entry + "/comm"));
        if (!comm.open(QIODevice::ReadOnly)) continue; // process may have exited
        observedProcess = true;
        if (processNames.contains(QString::fromUtf8(comm.readAll()).trimmed())) return true;
    }
    return !observedProcess; // Fail closed if process inspection is unavailable.
}

bool runTransaction(const PackageCommand &command)
{
    if (!trustedExecutable(command.program) || command.arguments.isEmpty()) return false;
    QTextStream(stdout) << "Executing " << command.program << " "
                        << command.arguments.join(' ') << Qt::endl;
    QProcess process;
    process.setProcessEnvironment(cleanEnvironment());
    process.setWorkingDirectory("/");
    process.setProcessChannelMode(QProcess::ForwardedChannels);
    process.setStandardInputFile(QProcess::nullDevice());
    process.start(command.program, command.arguments);
    if (!process.waitForStarted(5000)) return false;
    // Never terminate a running package manager; wait for its own result.
    if (!process.waitForFinished(-1)) return false;
    return process.exitStatus() == QProcess::NormalExit
        && transactionSucceeded(command.program, process.exitCode());
}
} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    const auto args = app.arguments();
    if (args.size() != 3 || (args.at(1) != "install" && args.at(1) != "remove"))
        return fail("Expected a fixed install/remove action and a catalog ID.");
    bool uidValid = false;
    const auto caller = qEnvironmentVariable("PKEXEC_UID").toUInt(&uidValid);
#ifdef Q_OS_LINUX
    if (::geteuid() != 0 || !uidValid || caller == 0)
        return fail("Run through pkexec from an unprivileged graphical session.");
#else
    Q_UNUSED(caller);
    return fail("Available only on Linux.");
#endif
    const auto detected = DistributionProfile::detect();
    const QString distribution = detected.profile;
    if (distribution.isEmpty()) return fail(detected.blockedReason);
    const QString id = args.at(2);
    const auto requested = targets(distribution, id);
    if (requested.isEmpty()) return fail("Unsupported distribution or environment ID.");
    QTextStream(stdout) << authorizedMarker.constData() << Qt::endl;

    const auto stateError = TrustedStateDirectory::ensure("/var/lib", "deskstore", 0);
    if (!stateError.isEmpty()) return fail(stateError);
    QLockFile lock(stateDirectory + "/transaction.lock");
    lock.setStaleLockTime(0);
    if (!lock.tryLock()) return fail("A DeskStore package transaction is already active.");

    const QString ledger = stateDirectory + "/" + distribution + "-" + id + ".packages";
    QStringList owned, before;
    if (!readLedger(ledger, owned) || !installedPackages(distribution, before))
        return fail("Could not verify managed packages or installed package state.");

    if (args.at(1) == "remove") {
        if (desktopInUse(id)) return fail("The desktop appears to be running or cannot be safely checked. Log into another desktop first.");
        const auto packages = removable(owned, before);
        if (packages.isEmpty()) return fail("No packages recorded as installed by DeskStore; pre-existing packages will not be removed.");
        if (!runTransaction(removeCommand(distribution, packages)))
            return fail("Removal failed. No recursive removal or dependency override was attempted.");
        QStringList after;
        if (!installedPackages(distribution, after) || !writeLedger(ledger, removable(owned, after)))
            return fail("Removal ran, but its result could not be recorded. Inspect the package manager.");
        for (const auto &package : packages)
            if (after.contains(package)) return fail("Some requested packages remain installed.");
        return 0;
    }

    QStringList resolved;
    if (!resolveTargets(distribution, requested, resolved)) return fail("Could not resolve catalog packages.");
    // Avoid claiming packages that predated DeskStore.
    QStringList missing;
    for (const auto &package : resolved) if (!before.contains(package)) missing.append(package);
    if (missing.isEmpty()) {
        QTextStream(stdout) << "Requested packages are already installed." << Qt::endl;
        return 0;
    }
    if (!runTransaction(installCommand(distribution, missing)))
        return fail("Installation failed; inspect the package manager output. Partial changes are not automatically removed.");
    QStringList after;
    if (!installedPackages(distribution, after)) return fail("Installation ran, but installed state could not be verified.");
    auto managed = removable(owned, after);
    managed.append(newlyInstalled(resolved, before, after));
    managed.removeDuplicates();
    if (!writeLedger(ledger, managed)) return fail("Installation ran, but managed packages could not be recorded.");
    for (const auto &package : resolved)
        if (!after.contains(package)) return fail("Some requested packages remain missing.");
    return 0;
}
