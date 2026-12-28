#pragma once
#include <QString>
#include <QStringList>

namespace Emulators {

// Where an emulator can come from. External means "found on PATH, but no
// package manager Retro knows about owns it", so Retro may launch it and
// never changes it.
enum class Source { None, System, Upstream, Aur, Flatpak, External };

QString sourceKey(Source source);
QString sourceLabel(Source source);
Source sourceFromKey(const QString& key);

// The machine Retro is running on, reduced to what emulator management
// asks about. A plain value, so tests can describe any machine.
struct Host {
    QString os;             // "linux", "windows", "macos"
    QString distro;         // os-release ID
    QStringList like;       // os-release ID_LIKE
    QString arch;           // "x86_64"
    QString home;
    QString configHome;     // XDG_CONFIG_HOME or its default
    QString dataHome;       // XDG_DATA_HOME or its default
    bool configHomeSet = false; // XDG_CONFIG_HOME was exported
    QString store;          // emulators Retro downloaded itself
    QStringList path;       // absolute PATH entries only
    QStringList dataDirs;   // where icons are looked up
    QStringList flatpakRoots; // the user's installation, then the system's
    QString proc = QStringLiteral("/proc");

    static Host current();

    QString find(const QString& program) const;
    QString findIcon(const QStringList& names) const;
    bool usesPacman() const;
    QString aurHelper() const;
    // Can this source install anything here? "why" explains a no.
    bool supports(Source source, QString* why = nullptr) const;
};

} // namespace Emulators
