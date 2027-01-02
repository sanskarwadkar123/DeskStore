#include <QtTest>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include "../src/services/PackageOperationPolicy.h"
#include "../src/core/DistributionProfile.h"
#include "../src/helper/TrustedStateDirectory.h"
#include <QTemporaryDir>
#ifdef Q_OS_LINUX
#include <sys/stat.h>
#include <unistd.h>
#endif

using namespace PackageOperationPolicy;

class PackageOperationPolicyTests : public QObject
{
    Q_OBJECT
private slots:
    void supportedDistroFamilies_data()
    {
        QTest::addColumn<QByteArray>("osRelease");
        QTest::addColumn<QString>("profile");
        QTest::addColumn<QString>("manager");
        QTest::newRow("ubuntu") << QByteArray("ID=ubuntu\nID_LIKE=debian\n") << QString("ubuntu") << QString("apt");
        QTest::newRow("debian") << QByteArray("ID=debian\n") << QString("debian") << QString("apt");
        QTest::newRow("mint") << QByteArray("ID=linuxmint\nID_LIKE=\"ubuntu debian\"\n") << QString("ubuntu") << QString("apt");
        QTest::newRow("lmde") << QByteArray("ID=linuxmint\nID_LIKE='debian'\n") << QString("debian") << QString("apt");
        QTest::newRow("zorin") << QByteArray("ID=zorin\nID_LIKE=\"ubuntu debian\"\n") << QString("ubuntu") << QString("apt");
        QTest::newRow("debian-derived") << QByteArray("ID=kali\nID_LIKE=debian\n") << QString("debian") << QString("apt");
        QTest::newRow("arch") << QByteArray("ID=arch\n") << QString("arch") << QString("pacman");
        QTest::newRow("omarchy") << QByteArray("ID=omarchy\nID_LIKE=arch\n") << QString("arch") << QString("pacman");
        QTest::newRow("manjaro") << QByteArray("ID=manjaro\nID_LIKE=arch\n") << QString("arch") << QString("pacman");
        QTest::newRow("cachyos") << QByteArray("ID=cachyos\nID_LIKE=arch\n") << QString("arch") << QString("pacman");
        QTest::newRow("fedora") << QByteArray("ID=fedora\nVARIANT_ID=workstation\n") << QString("fedora") << QString("dnf");
        QTest::newRow("nobara") << QByteArray("ID=nobara\nID_LIKE=fedora\n") << QString("fedora") << QString("dnf");
        QTest::newRow("ultramarine") << QByteArray("ID=ultramarine\nID_LIKE=fedora\n") << QString("fedora") << QString("dnf");
        QTest::newRow("opensuse-tumbleweed") << QByteArray("ID=opensuse-tumbleweed\nID_LIKE=opensuse\n") << QString("opensuse") << QString("zypper");
        QTest::newRow("opensuse-leap") << QByteArray("ID=opensuse-leap\nID_LIKE=opensuse\n") << QString("opensuse") << QString("zypper");
        QTest::newRow("opensuse-leap-15") << QByteArray("ID=opensuse-leap\nVERSION_ID=\"15.6\"\nID_LIKE=opensuse\n") << QString("opensuse-plasma5") << QString("zypper");
        QTest::newRow("opensuse-leap-16") << QByteArray("ID=opensuse-leap\nVERSION_ID=\"16.0\"\nID_LIKE=opensuse\n") << QString("opensuse") << QString("zypper");
        QTest::newRow("opensuse-slowroll") << QByteArray("ID=opensuse-slowroll\nID_LIKE=opensuse\n") << QString("opensuse") << QString("zypper");
    }
    void supportedDistroFamilies()
    {
        QFETCH(QByteArray, osRelease);
        QFETCH(QString, profile);
        QFETCH(QString, manager);
        const auto info = DistributionProfile::fromOsRelease(osRelease);
        QCOMPARE(info.profile, profile);
        QCOMPARE(info.manager, manager);
        QVERIFY(info.blockedReason.isEmpty());
        for (const QString &id : {QString("kde-plasma"), QString("gnome"), QString("xfce")})
            QVERIFY(!targets(info.profile, id).isEmpty());
    }
    void unsupportedOrImmutableDistros()
    {
        for (const auto &release : {"ID=fedora\nVARIANT_ID=silverblue\n", "ID=bazzite\nID_LIKE=fedora\n",
                                    "ID=rocky\nID_LIKE=\"rhel fedora\"\n", "ID=unknown\n",
                                    "ID=unknown\nID_LIKE=\"arch debian\"\n", "ID=$(cmd)\nID_LIKE=arch\n",
                                    "ID=opensuse-microos\nID_LIKE=opensuse\n", "ID=opensuse-aeon\nID_LIKE=opensuse\n", "ID=sles\nID_LIKE=suse\n"}) {
            const auto info = DistributionProfile::fromOsRelease(release);
            QVERIFY(info.profile.isEmpty());
            QVERIFY(!info.blockedReason.isEmpty());
        }
        QVERIFY(DistributionProfile::fromOsRelease("ID=fedora\n", true).profile.isEmpty());
    }

    void embeddedCatalogMatchesHelperAllowlist()
    {
        QFile file(":/data/environments.json");
        QVERIFY(file.open(QIODevice::ReadOnly));
        const auto document = QJsonDocument::fromJson(file.readAll());
        QVERIFY(document.isArray());
        QCOMPARE(document.array().size(), 3);
        for (const auto value : document.array()) {
            const auto environment = value.toObject();
            const auto id = environment.value("id").toString();
            const auto catalogPackages = environment.value("packages").toObject();
            for (const auto distro : environment.value("supportedDistros").toArray()) {
                QStringList packages;
                for (const auto package : catalogPackages.value(distro.toString()).toArray())
                    packages.append(package.toString());
                QCOMPARE(targets(distro.toString(), id), packages);
            }
        }
    }

    void allCatalogTargets()
    {
        for (const QString &distro : {QString("arch"), QString("ubuntu"), QString("debian"), QString("fedora"), QString("opensuse"), QString("opensuse-plasma5")})
            for (const QString &id : {QString("kde-plasma"), QString("gnome"), QString("xfce")})
                QVERIFY(!targets(distro, id).isEmpty());
        QVERIFY(targets("rhel", "gnome").isEmpty());
        QVERIFY(targets("arch", "--root").isEmpty());
        QVERIFY(targets("arch", "../../gnome").isEmpty());
        QVERIFY(archGroup("arch", "gnome"));
        QVERIFY(archGroup("arch", "xfce4"));
        QVERIFY(!archGroup("arch", "plasma-meta"));
        QCOMPARE(targets("opensuse-plasma5", "kde-plasma"), QStringList({"plasma5-desktop", "plasma5-workspace", "plasma5-session"}));
    }
    void rejectInjectedPackageArguments()
    {
        for (const auto &name : {"--root", "-Rdd", "a;sh", "foo/bar", "foo bar", "foo+", "foo-", "$(cmd)"}) {
            QVERIFY(!validTarget(name));
            QVERIFY(installCommand("ubuntu", {name}).program.isEmpty());
            QVERIFY(removeCommand("arch", {name}).program.isEmpty());
        }
        QVERIFY(installCommand("unknown", {"gnome-shell"}).program.isEmpty());
        QVERIFY(removeCommand("ubuntu", {}).program.isEmpty());
    }
    void narrowCommands()
    {
        const auto apt = installCommand("ubuntu", {"gnome-shell"});
        QCOMPARE(apt.program, QString("/usr/bin/apt-get"));
        QVERIFY(apt.arguments.contains("--no-remove"));
        QVERIFY(apt.arguments.contains("DPkg::Lock::Timeout=60"));
        QCOMPARE(removeCommand("debian", {"xfce4"}).program, QString("/usr/bin/dpkg"));
        const auto pacman = removeCommand("arch", {"plasma-meta"});
        QCOMPARE(pacman.arguments, QStringList({"-R", "--noconfirm", "--", "plasma-meta"}));
        const auto dnf = installCommand("fedora", {"gnome-shell"});
        QCOMPARE(dnf.program, QString("/usr/bin/dnf"));
        QVERIFY(dnf.arguments.contains("--setopt=obsoletes=0"));
        QVERIFY(!dnf.arguments.contains("--allowerasing"));
        const auto rpm = removeCommand("fedora", {"gnome-shell"});
        QCOMPARE(rpm.program, QString("/usr/bin/rpm"));
        QCOMPARE(rpm.arguments, QStringList({"-e", "--", "gnome-shell"}));
        const auto zypper = installCommand("opensuse", {"plasma6-session"});
        QCOMPARE(zypper.program, QString("/usr/bin/zypper"));
        QVERIFY(zypper.arguments.contains("--no-force-resolution"));
        QVERIFY(zypper.arguments.contains("--no-allow-vendor-change"));
        QVERIFY(!zypper.arguments.contains("--no-gpg-checks"));
        QCOMPARE(removeCommand("opensuse", {"plasma6-session"}).arguments, QStringList({"-e", "--", "plasma6-session"}));
        QVERIFY(transactionSucceeded(zypper.program, 102));
        QVERIFY(transactionSucceeded(zypper.program, 103));
        QVERIFY(!transactionSucceeded(zypper.program, 107));
        QVERIFY(!transactionSucceeded(apt.program, 102));
    }
    void verifiedInstallationStatus()
    {
        QCOMPARE(installationStatus({"a", "b"}, {"a", "b", "dependency"}), QString("Installed"));
        QCOMPARE(installationStatus({"a", "b"}, {"a"}), QString("Partially Installed"));
        QCOMPARE(installationStatus({"a", "b"}, {"dependency"}), QString("Not Installed"));
        QCOMPARE(installationStatus({"a"}, {}), QString("Unknown"));
        QCOMPARE(installationStatus({}, {"a"}), QString("Unknown"));
    }
    void privateStateDirectory()
    {
#ifdef Q_OS_LINUX
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const auto owner = static_cast<unsigned int>(getuid());
        const auto path = temporary.filePath("state");
        const auto native = QFile::encodeName(path);
        QVERIFY(TrustedStateDirectory::ensurePrivateChild(temporary.path(), "state", owner).isEmpty());
        struct stat info{};
        QVERIFY(::lstat(native.constData(), &info) == 0);
        QCOMPARE(info.st_mode & 0777, 0700);
        QVERIFY(::chmod(native.constData(), 0775) == 0);
        QVERIFY(TrustedStateDirectory::ensurePrivateChild(temporary.path(), "state", owner).isEmpty());
        QVERIFY(::lstat(native.constData(), &info) == 0);
        QCOMPARE(info.st_mode & 0777, 0700);
        QFile ledger(path + "/ledger");
        QVERIFY(ledger.open(QIODevice::WriteOnly));
        ledger.write("keep me"); ledger.close();
        QVERIFY(::chmod(native.constData(), 0775) == 0);
        QVERIFY(!TrustedStateDirectory::ensurePrivateChild(temporary.path(), "state", owner).isEmpty());
        QVERIFY(QFileInfo::exists(ledger.fileName()));
        QVERIFY(::symlink(native.constData(), QFile::encodeName(temporary.filePath("alias")).constData()) == 0);
        QVERIFY(!TrustedStateDirectory::ensurePrivateChild(temporary.path(), "alias", owner).isEmpty());
        QVERIFY(!TrustedStateDirectory::ensurePrivateChild(temporary.path(), "../unsafe", owner).isEmpty());
#else
        QVERIFY(!TrustedStateDirectory::ensure("/var/lib", "deskstore", 0).isEmpty());
#endif
    }
    void onlyNewRequestedPackagesAreManaged()
    {
        QCOMPARE(newlyInstalled({"preexisting", "new-package", "failed"}, {"preexisting"},
                                {"preexisting", "new-package", "dependency"}), QStringList({"new-package"}));
        QCOMPARE(removable({"new-package", "missing"}, {"preexisting", "new-package"}), QStringList({"new-package"}));
        QVERIFY(removable({}, {"preexisting"}).isEmpty());
    }
};

QTEST_GUILESS_MAIN(PackageOperationPolicyTests)
#include "PackageOperationPolicyTests.moc"
