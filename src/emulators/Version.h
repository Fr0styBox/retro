#pragma once
#include <QString>

namespace Emulators {

// Negative when a is older than b, zero when equal, positive when newer.
// Understands "v2.8.2", "1:2609-1" and "0.1.r12640-1". A package release
// ("-1") only counts when both sides have one, so 2.8.2-1 equals v2.8.2.
int compareVersions(const QString& a, const QString& b);

} // namespace Emulators
