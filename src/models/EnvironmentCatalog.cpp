
#include "EnvironmentCatalog.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QJsonParseError>
#include <QSet>

// Convert JSON array into QStringList
static QStringList toStringList(const QJsonArray &array)
{
    QStringList list;

    for (const QJsonValue &value : array)
    {
        if (value.isString())
            list.append(value.toString());
    }

    return list;
}

// Load desktop environments from JSON
bool EnvironmentCatalog::load(const QString &filePath)
{
    m_lastError.clear();

    QFile file(filePath);

    // Check whether file can be opened
    if (!file.open(QIODevice::ReadOnly))
    {
        m_lastError = "Unable to open catalog: "
                    + file.errorString();

        return false;
    }

    // Read JSON data
    QByteArray data = file.readAll();
    file.close();

    // Parse JSON
    QJsonParseError parseError;

    QJsonDocument document =
        QJsonDocument::fromJson(data, &parseError);

    if (parseError.error != QJsonParseError::NoError)
    {
        m_lastError = parseError.errorString();
        return false;
    }

    // Root element must be an array
    if (!document.isArray())
    {
        m_lastError = "Catalog must contain a JSON array.";
        return false;
    }

    QJsonArray array = document.array();

    QList<DesktopEnvironment> loadedEnvironments;
    QSet<QString> loadedIds;

    // Read every desktop environment
    for (const QJsonValue &value : array)
    {
        if (!value.isObject())
        {
            m_lastError = "Invalid catalog entry.";
            return false;
        }

        QJsonObject object = value.toObject();

        DesktopEnvironment environment;

        // Basic information
        environment.id =
            object.value("id").toString().trimmed().toLower();

        environment.name =
            object.value("name").toString();

        environment.description =
            object.value("description").toString();

        environment.category =
            object.value("category").toString();

        // Visual information
        environment.icon =
            object.value("icon").toString();

        environment.screenshot =
            object.value("screenshot").toString();

        environment.website =
            object.value("website").toString();

        // Session compatibility
        environment.sessionTypes = toStringList(
            object.value("sessionTypes").toArray()
        );

        // Supported distributions
        environment.supportedDistros = toStringList(
            object.value("supportedDistros").toArray()
        );

        // Distribution-specific packages
        QJsonObject packageObject =
            object.value("packages").toObject();

        for (auto it = packageObject.begin();
             it != packageObject.end();
             ++it)
        {
            environment.packages.insert(
                it.key().trimmed().toLower(),
                toStringList(it.value().toArray())
            );
        }

        // Validate required information
        if (!environment.isValid())
        {
            m_lastError = "Invalid desktop environment: "
                        + environment.id;

            return false;
        }

        // Prevent duplicate IDs
        if (loadedIds.contains(environment.id))
        {
            m_lastError = "Duplicate environment ID: "
                        + environment.id;

            return false;
        }

        loadedIds.insert(environment.id);

        loadedEnvironments.append(environment);
    }

    // Replace catalog only after successful loading
    m_environments = loadedEnvironments;

    return true;
}

// Return all desktop environments
QList<DesktopEnvironment> EnvironmentCatalog::all() const
{
    return m_environments;
}

// Find desktop environment by ID
DesktopEnvironment EnvironmentCatalog::findById(
    const QString &id
) const
{
    QString searchId = id.trimmed().toLower();

    for (const DesktopEnvironment &environment : m_environments)
    {
        if (environment.id == searchId)
            return environment;
    }

    return {};
}

// Filter by Linux distribution
QList<DesktopEnvironment> EnvironmentCatalog::forDistribution(
    const QString &distribution
) const
{
    QList<DesktopEnvironment> result;

    for (const DesktopEnvironment &environment : m_environments)
    {
        if (environment.supportsDistribution(distribution))
        {
            result.append(environment);
        }
    }

    return result;
}

// Return total number of environments
int EnvironmentCatalog::count() const
{
    return static_cast<int>(m_environments.size());
}

// Return last error message
QString EnvironmentCatalog::lastError() const
{
    return m_lastError;
}
