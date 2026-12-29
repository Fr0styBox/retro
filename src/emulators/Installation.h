#pragma once
#include "Registry.h"

#include <QHash>
#include <QString>
#include <QStringList>

namespace Emulators {

// One emulator as found on this machine.
struct Installation {
    Source source = Source::None;
    QString program;        // executable, or flatpak itself
    QString package;        // owning package or Flatpak id
    QString version;        // empty when nobody can say
    QString published;      // Upstream: ISO date of the release
    bool perUser = false;   // Flatpak: the user's installation

    explicit operator bool() const { return source != Source::None; }
};

// Look for an emulator using file checks only, so a launch can ask
// without waiting for a package manager. Order: what Retro installed,
// PATH, Flatpak.
Installation locate(const Definition& emulator, const Host& host);

// Ask the package managers who owns what was found and at which version.
// Runs programs and blocks; call it from a worker thread.
void identify(QHash<QString, Installation>& found, const Host& host);

// Parsers for the output identify() reads.
QHash<QString, QPair<QString, QString>> parsePacmanOwners(const QString& output);
QHash<QString, QPair<QString, bool>> parseFlatpakList(const QString& output);

// Is any process running this installation, whoever started it?
bool isRunning(const Installation& installation, const Host& host);

// A profile location for this installation: Flatpak keeps its own copy
// of each XDG folder. Empty for BesideGame.
QString resolve(const Location& location, const Installation& installation, const Host& host);

struct FirmwareState {
    bool present = false;
    QString path;           // where it is, or where it should go
};
FirmwareState firmwareState(const Firmware& firmware, const Installation& installation, const Host& host);
bool acceptsFirmware(const Firmware& firmware, const QString& file);

// One value from an INI or flat TOML file.
QString readSetting(const QString& path, const QString& section, const QString& key);

} // namespace Emulators
