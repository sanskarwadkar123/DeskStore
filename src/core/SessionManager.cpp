
#include "SessionManager.h"

#include <QtGlobal>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QVariantMap>
#include <QStandardPaths>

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

    // Verify TryExec when provided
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
            if (QStandardPaths::findExecutable(
                    tryExec).isEmpty())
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
