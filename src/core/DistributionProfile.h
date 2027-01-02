#pragma once

#include <QByteArray>
#include <QString>

namespace DistributionProfile
{
struct Info
{
    QString id;             // Actual OS-release ID, for display
    QString profile;        // Trusted package catalog (including openSUSE Plasma 5/6 variants)
    QString manager;        // Native package manager; may be preview-only
    QString blockedReason;
};

// Pure resolver for tests. No shell expansion, no external commands.
Info fromOsRelease(const QByteArray &contents, bool ostreeBooted = false);
// Reads the system's fixed os-release files, and detects immutable deployments.
Info detect();
}
