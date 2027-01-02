
#include "SessionManager.h"

#include <QtGlobal>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QVariantMap>
#include <QStandardPaths>
#include <QRegularExpression>
#include <QProcess>

#ifdef Q_OS_LINUX
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusReply>
#include <QDBusVariant>
#include <unistd.h>
#include <sys/stat.h>
#endif

// Validate desktop session
bool DesktopSession::isValid() const
{
    return !id.trimmed().isEmpty() &&
           !name.trimmed().isEmpty() &&
           !executable.trimmed().isEmpty() &&
           !filePath.trimmed().isEmpty() &&
           (type == "Wayland" || type == "X11");
}

// Constructor
SessionManager::SessionManager(QObject *parent)
    : QObject(parent)
{
}

// Check operating system support
bool SessionManager::isSupported() const
{
#ifdef Q_OS_LINUX
    return true;
#else
    return false;
#endif
}

// Detect current desktop environment
QString SessionManager::currentDesktop() const
{
    if (!isSupported())
        return "N/A";

    QString desktop =
        qEnvironmentVariable("XDG_CURRENT_DESKTOP");

    if (desktop.isEmpty())
    {
        desktop =
            qEnvironmentVariable("DESKTOP_SESSION");
    }

    return desktop.isEmpty()
        ? "Unknown"
        : desktop;
}

// Detect current session
QString SessionManager::currentSession() const
{
    if (!isSupported())
        return "N/A";

    QString session =
        qEnvironmentVariable("DESKTOP_SESSION");

    if (session.isEmpty())
    {
        session =
            qEnvironmentVariable("XDG_SESSION_DESKTOP");
    }

    return session.isEmpty()
        ? "Unknown"
        : session;
}

// Detect current session type
QString SessionManager::currentSessionType() const
{
    if (!isSupported())
        return "N/A";

    QString type =
        qEnvironmentVariable("XDG_SESSION_TYPE")
            .trimmed().toLower();

    if (type == "wayland")
        return "Wayland";

    if (type == "x11")
        return "X11";

    if (type == "tty")
        return "TTY";

    return "Unknown";
}

// Parse a desktop session file
DesktopSession SessionManager::parseSessionFile(
    const QString &filePath,
    const QString &sessionType) const
{
    DesktopSession session;

    QFile file(filePath);

    if (!file.open(QIODevice::ReadOnly |
                   QIODevice::Text))
    {
        return {};
    }

    QFileInfo fileInfo(filePath);

    session.id = fileInfo.completeBaseName();
    session.type = sessionType;
    session.filePath = fileInfo.absoluteFilePath();

    QTextStream stream(&file);

    bool inDesktopEntry = false;
    bool hidden = false;
    bool noDisplay = false;

    QString tryExec;

    while (!stream.atEnd())
    {
        QString line = stream.readLine().trimmed();

        // Ignore comments and empty lines
        if (line.isEmpty() || line.startsWith('#'))
            continue;

        // Identify desktop entry section
        if (line.startsWith('[') &&
            line.endsWith(']'))
        {
            inDesktopEntry =
                (line == "[Desktop Entry]");

            continue;
        }

        if (!inDesktopEntry)
            continue;

        // Find key-value separator
        int separator = line.indexOf('=');

        if (separator < 0)
            continue;

        QString key =
            line.left(separator).trimmed();

        QString value =
            line.mid(separator + 1).trimmed();

        if (key == "Name")
        {
            session.name = value;
        }
        else if (key == "Comment")
        {
            session.description = value;
        }
        else if (key == "Exec")
        {
            session.executable = value;
        }
        else if (key == "TryExec")
        {
            tryExec = value;
        }
        else if (key == "Hidden")
        {
            hidden =
                value.compare(
                    "true",
                    Qt::CaseInsensitive
                ) == 0;
        }
        else if (key == "NoDisplay")
        {
            noDisplay =
                value.compare(
                    "true",
                    Qt::CaseInsensitive
                ) == 0;
        }
    }

    // Ignore hidden sessions
    if (hidden || noDisplay)
        return {};

    // A stale .desktop file is not an installed, usable session. TryExec
    // overrides the first executable token; never execute the command.
    if (tryExec.isEmpty()) {
        const auto tokens = QProcess::splitCommand(session.executable);
        if (tokens.isEmpty()) return {};
        tryExec = tokens.first();
    }
    if (!tryExec.isEmpty())
    {
        if (QDir::isAbsolutePath(tryExec))
        {
            QFileInfo executable(tryExec);

            if (!executable.isFile() ||
                !executable.isExecutable())
            {
                return {};
            }
        }
        else
        {
            if (QStandardPaths::findExecutable(tryExec,
                    {"/usr/bin", "/usr/sbin", "/bin", "/sbin", "/usr/local/bin"}).isEmpty())
            {
                return {};
            }
        }
    }

    // Validate parsed session
    if (!session.isValid())
        return {};

    return session;
}

// Scan a session directory
QList<DesktopSession> SessionManager::scanDirectory(
    const QString &directory,
    const QString &sessionType) const
{
    QList<DesktopSession> sessions;

    QDir sessionDirectory(directory);

    if (!sessionDirectory.exists())
        return sessions;

    QFileInfoList files =
        sessionDirectory.entryInfoList(
            QStringList{"*.desktop"},
            QDir::Files | QDir::Readable,
            QDir::Name
        );

    for (const QFileInfo &file : files)
    {
        DesktopSession session =
            parseSessionFile(
                file.absoluteFilePath(),
                sessionType
            );

        if (session.isValid())
        {
            sessions.append(session);
        }
    }

    return sessions;
}

// Discover installed desktop sessions
QList<DesktopSession>
SessionManager::installedSessions() const
{
    QList<DesktopSession> sessions;

    if (!isSupported())
        return sessions;

    // Discover X11 sessions
    sessions.append(
        scanDirectory(
            "/usr/share/xsessions",
            "X11"
        )
    );

    // Discover Wayland sessions
    sessions.append(
        scanDirectory(
            "/usr/share/wayland-sessions",
            "Wayland"
        )
    );

    return sessions;
}

// Convert session data for QML
QVariantList SessionManager::availableSessions() const
{
    QVariantList result;

    const auto sessions = installedSessions();

    for (const DesktopSession &session : sessions)
    {
        QVariantMap item;

        item["id"] = session.id;
        item["name"] = session.name;
        item["description"] = session.description;
        item["type"] = session.type;
        item["executable"] = session.executable;
        item["filePath"] = session.filePath;

        result.append(item);
    }

    return result;
}

// Count installed sessions
int SessionManager::sessionCount() const
{
    return static_cast<int>(
        installedSessions().size()
    );
}

// Check Wayland session availability
bool SessionManager::hasWaylandSessions() const
{
    const auto sessions = installedSessions();

    for (const DesktopSession &session : sessions)
    {
        if (session.type == "Wayland")
            return true;
    }

    return false;
}

// Check X11 session availability
bool SessionManager::hasX11Sessions() const
{
    const auto sessions = installedSessions();

    for (const DesktopSession &session : sessions)
    {
        if (session.type == "X11")
            return true;
    }

    return false;
}

bool SessionManager::isApplicableSession(const QList<DesktopSession> &sessions,
                                         const QString &id)
{
    static const QRegularExpression safeId(QStringLiteral("\\A[A-Za-z0-9][A-Za-z0-9_.-]{0,127}\\z"));
    if (!safeId.match(id).hasMatch()) return false;
    int matches = 0;
    bool x11 = false;
    for (const auto &session : sessions) {
        if (session.id != id) continue;
        ++matches;
        x11 = session.isValid() && session.type == "X11" &&
              session.filePath == QStringLiteral("/usr/share/xsessions/") + id + ".desktop";
    }
    return matches == 1 && x11;
}

bool SessionManager::matchesEnvironment(const QString &environmentId, const QString &sessionId)
{
    if (environmentId == "kde-plasma") return QStringList{"plasma", "plasmax11", "plasmawayland", "plasma-x11", "plasma-wayland"}.contains(sessionId);
    if (environmentId == "gnome") return QStringList{"gnome", "gnome-xorg", "gnome-wayland"}.contains(sessionId);
    if (environmentId == "xfce") return QStringList{"xfce", "xfce4", "xfce-wayland", "xfce4-wayland"}.contains(sessionId);
    return false;
}

bool SessionManager::canApplyEnvironment(const QString &installationStatus,
                                         const QList<DesktopSession> &sessions, const QString &environmentId)
{
    if (installationStatus != "Installed") return false;
    for (const auto &session : sessions)
        if (session.isValid() && matchesEnvironment(environmentId, session.id)) return true;
    return false;
}

QVariantMap SessionManager::applySession(const QString &id) const
{
    const auto result = [](bool success, const QString &message) {
        return QVariantMap{{"success", success}, {"message", message}};
    };
#ifdef Q_OS_LINUX
    if (getuid() == 0 || geteuid() != getuid())
        return result(false, "Run DeskStore as your normal desktop user.");
    if (!isApplicableSession(installedSessions(), id))
        return result(false, "This session is not an unambiguous installed X11 session. Select it manually at the login screen.");

    // Validate the actual system-owned session entry. Never pass its Exec to a shell.
    const auto path = QStringLiteral("/usr/share/xsessions/") + id + ".desktop";
    struct stat info {};
    if (stat("/usr/share/xsessions", &info) != 0 || !S_ISDIR(info.st_mode) ||
        info.st_uid != 0 || (info.st_mode & 0022))
        return result(false, "The system sessions directory is not trusted.");
    if (lstat(QFile::encodeName(path).constData(), &info) != 0 ||
        !S_ISREG(info.st_mode) || info.st_uid != 0 || (info.st_mode & 0022))
        return result(false, "The session file is not a trusted regular system file.");

    // Restrict the first implementation to a running LightDM. Other display
    // managers may store/override session preferences differently.
    const auto bus = QDBusConnection::systemBus();
    if (!bus.isConnected() || !bus.interface())
        return result(false, "System D-Bus is unavailable. Choose the session at login.");
    const QDBusReply<uint> pid = bus.interface()->servicePid("org.freedesktop.DisplayManager");
    if (!pid.isValid() || pid.value() == 0)
        return result(false, "No supported display manager is available. Choose the session at login.");
    QFile manager(QStringLiteral("/proc/%1/comm").arg(pid.value()));
    if (!manager.open(QIODevice::ReadOnly) || manager.readAll().trimmed() != "lightdm")
        return result(false, "Automatic Apply currently supports LightDM only. Choose the session at login.");

    const QString service = QStringLiteral("org.freedesktop.Accounts");
    const QString userInterface = QStringLiteral("org.freedesktop.Accounts.User");
    auto lookup = QDBusMessage::createMethodCall(service, "/org/freedesktop/Accounts", service, "FindUserById");
    lookup << static_cast<qlonglong>(getuid());
    const QDBusReply<QDBusObjectPath> user = bus.call(lookup, QDBus::Block, 5000);
    if (!user.isValid() || user.value().path() != QStringLiteral("/org/freedesktop/Accounts/User%1").arg(getuid()))
        return result(false, "AccountsService could not resolve your current user. Choose the session at login.");

    auto set = QDBusMessage::createMethodCall(service, user.value().path(), userInterface, "SetXSession");
    set << id;
    const auto reply = bus.call(set, QDBus::Block, 10000);
    if (reply.type() != QDBusMessage::ReplyMessage)
        return result(false, "AccountsService did not confirm the change. Check the selected session at login: " + reply.errorMessage());

    auto get = QDBusMessage::createMethodCall(service, user.value().path(), "org.freedesktop.DBus.Properties", "Get");
    get << userInterface << QStringLiteral("XSession");
    const QDBusReply<QDBusVariant> current = bus.call(get, QDBus::Block, 5000);
    if (!current.isValid() || current.value().variant().toString() != id)
        return result(false, "The session preference could not be verified. Check the session selector at login.");
    return result(true, "Next-login preference saved. Save your work and log out manually; confirm the session at the login screen.");
#else
    Q_UNUSED(id);
    return result(false, "Applying a desktop session requires Linux.");
#endif
}
