#pragma once

#include <QString>

namespace TrustedStateDirectory {
// The helper passes the fixed /var/lib/deskstore path and root UID.
// Returns an actionable error rather than trusting an unsafe directory.
QString ensure(const QString &parent, const QString &name, unsigned int owner);
// Internal/testable child creation; caller must already trust the parent.
QString ensurePrivateChild(const QString &parent, const QString &name, unsigned int owner);
}
