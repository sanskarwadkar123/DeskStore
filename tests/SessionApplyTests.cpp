#include <QtTest>
#include "../src/core/SessionManager.h"

class SessionApplyTests : public QObject
{
    Q_OBJECT
private slots:
    void validX11()
    {
        const DesktopSession valid{"xfce", "XFCE", "", "X11", "startxfce4", "/usr/share/xsessions/xfce.desktop"};
        QVERIFY(SessionManager::isApplicableSession({valid}, "xfce"));
        QVERIFY(!SessionManager::isApplicableSession({valid}, "gnome"));
        QVERIFY(!SessionManager::isApplicableSession({valid}, "../xfce"));
        QVERIFY(!SessionManager::isApplicableSession({valid}, "xfce;echo"));
        QVERIFY(!SessionManager::isApplicableSession({valid}, "xfce\n"));
    }

    void rejectsAmbiguousAndWrongType()
    {
        const DesktopSession x11{"plasma", "Plasma", "", "X11", "startplasma-x11", "/usr/share/xsessions/plasma.desktop"};
        const DesktopSession wayland{"plasma", "Plasma", "", "Wayland", "startplasma-wayland", "/usr/share/wayland-sessions/plasma.desktop"};
        QVERIFY(!SessionManager::isApplicableSession({x11, wayland}, "plasma"));
        QVERIFY(!SessionManager::isApplicableSession({wayland}, "plasma"));
        auto invalid = x11;
        invalid.filePath = "/tmp/plasma.desktop";
        QVERIFY(!SessionManager::isApplicableSession({invalid}, "plasma"));
    }

    void rejectsInvalidSession()
    {
        DesktopSession session{"xfce", "XFCE", "", "X11", "", "/usr/share/xsessions/xfce.desktop"};
        QVERIFY(!SessionManager::isApplicableSession({session}, "xfce"));
        QVERIFY(!SessionManager::isApplicableSession({}, ""));
    }

    void environmentRequiresCompletePackagesAndUsableSession()
    {
        const DesktopSession xfce{"xfce", "XFCE", "", "X11", "startxfce4", "/usr/share/xsessions/xfce.desktop"};
        const DesktopSession plasma{"plasmawayland", "Plasma", "", "Wayland", "startplasma-wayland", "/usr/share/wayland-sessions/plasmawayland.desktop"};
        QVERIFY(SessionManager::canApplyEnvironment("Installed", {xfce}, "xfce"));
        QVERIFY(SessionManager::canApplyEnvironment("Installed", {plasma}, "kde-plasma"));
        for (const auto &status : {"Not Installed", "Partially Installed", "Unknown", "Unsupported"})
            QVERIFY(!SessionManager::canApplyEnvironment(status, {xfce}, "xfce"));
        QVERIFY(!SessionManager::canApplyEnvironment("Installed", {}, "xfce"));
        QVERIFY(!SessionManager::canApplyEnvironment("Installed", {xfce}, "gnome"));
        auto stale = xfce;
        stale.executable.clear();
        QVERIFY(!SessionManager::canApplyEnvironment("Installed", {stale}, "xfce"));
    }

#ifndef Q_OS_LINUX
    void unsupportedPlatform()
    {
        SessionManager manager;
        QVERIFY(!manager.applySession("xfce").value("success").toBool());
    }
#endif
};

QTEST_GUILESS_MAIN(SessionApplyTests)
#include "SessionApplyTests.moc"
