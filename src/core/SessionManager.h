
#pragma once

#include <QObject>
#include <QString>
#include <QList>
#include <QVariantList>
#include <QVariantMap>

// Represents a desktop session
struct DesktopSession
{
    QString id;
    QString name;
    QString description;
    QString type;
    QString executable;
    QString filePath;

    bool isValid() const;
};

// Manages Linux desktop sessions
class SessionManager : public QObject
{
    Q_OBJECT

public:
    explicit SessionManager(
        QObject *parent = nullptr
    );

    Q_INVOKABLE bool isSupported() const;

    Q_INVOKABLE QString currentDesktop() const;

    Q_INVOKABLE QString currentSession() const;

    Q_INVOKABLE QString currentSessionType() const;

    QList<DesktopSession> installedSessions() const;

    Q_INVOKABLE QVariantList availableSessions() const;

    Q_INVOKABLE int sessionCount() const;

    Q_INVOKABLE bool hasWaylandSessions() const;

    Q_INVOKABLE bool hasX11Sessions() const;

    // Only select installed, unambiguous X11 session IDs; never launch Exec.
    static bool isApplicableSession(const QList<DesktopSession> &sessions,
                                    const QString &id);
    static bool matchesEnvironment(const QString &environmentId, const QString &sessionId);
    static bool canApplyEnvironment(const QString &installationStatus,
                                    const QList<DesktopSession> &sessions, const QString &environmentId);
    QVariantMap applySession(const QString &id) const;

private:
    QList<DesktopSession> scanDirectory(
        const QString &directory,
        const QString &sessionType
    ) const;

    DesktopSession parseSessionFile(
        const QString &filePath,
        const QString &sessionType
    ) const;
};
