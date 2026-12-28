#pragma once
#include "Host.h"

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

// The one place that says which emulators Retro knows, what they play,
// where they come from and how they are started. Everything else asks
// here. Sources for each value are recorded in docs/EMULATORS.md.
namespace Emulators {

// A build published on GitHub. The API reports a SHA-256 for each file,
// and Retro refuses to install one without it.
struct Release {
    // Which field names the version. Rolling releases reuse one tag or
    // tag by commit, so their publication date is the version.
    enum class Version { Tag, Name, Date };

    QString repository;     // "owner/name"
    QString asset;          // pattern for the file name
    QString member;         // executable inside a zip, empty for a bare one
    Version version = Version::Tag;
};

struct Method {
    Source source = Source::None;
    QString package;        // pacman, AUR or Flatpak name
    Release release;        // Upstream only
};

// A folder or file an emulator keeps under the user's profile. The
// first path that exists wins, else the first is where it will appear.
struct Location {
    enum class Base {
        Config,             // XDG_CONFIG_HOME
        Data,               // XDG_DATA_HOME
        Home,               // the home folder
        ConfigIfSet,        // XDG_CONFIG_HOME when exported, else data
        BesideGame          // next to the ROM; nothing to resolve
    };
    Base base = Base::Config;
    QStringList paths;
};

struct Firmware {
    enum class Check {
        FileOfSize,         // any file in the folder with a known size
        Exists,             // the named file, or a folder with something in it
        Setting             // a path set in the emulator's own config file
    };
    enum class Import {
        None,               // the emulator has to be told itself
        Copy,               // Retro copies the file to the location
        Emulator            // the emulator installs the file
    };

    QString name;
    bool required = true;
    QString help;
    Check check = Check::Exists;
    Location location;
    QList<qint64> sizes;    // FileOfSize: accepted exact sizes, or…
    qint64 minimumSize = 0; // …an accepted range
    qint64 maximumSize = 0;
    // Setting, and an override of location for the other checks.
    Location settings;
    QString section, key;
    Import import = Import::None;
    QString importName;     // Copy: the name to store it under
    QStringList importArguments; // Emulator: {file} is the chosen file
};

struct Definition {
    // How far the integration has been checked. Kept honest here so the
    // interface and the documentation cannot disagree.
    enum class Evidence {
        Unverified,         // written from upstream's source and docs
        Starts,             // the released build runs and accepts the arguments
        Plays               // Retro launched a test program in it and returned
    };

    QString id;
    QString name;
    QString website;
    QString repository;
    QStringList systems;    // operating systems Retro can manage it on
    QList<Method> methods;  // in order of preference
    QStringList executables;
    QStringList icons;

    // {file} is the ROM, {folder} its folder, {name} its name without the
    // extension and {title} the title ID in its path. When an argument
    // needs a title ID the ROM has not got, launchFile is used.
    QStringList launch;
    QStringList launchFile;
    QStringList fullscreen; // inserted at {fullscreen}; empty if unsupported
    QStringList windowed;   // the same with fullscreen off, if it needs saying
    QStringList open;       // arguments to open without a game

    QList<Location> saves, states, config, controllers;
    bool savesBesideGame = false;
    QList<Firmware> firmware;
    // Games that come as an installer: where the emulator puts them, how
    // to hand it one (empty when only its own menu can) and what to say.
    Location titles;
    QStringList installPackage;
    QString packageHelp;
    // Exit statuses worth explaining. %1 is the name of the game's file.
    QHash<int, QString> exits;
    QString limitations;
    Evidence evidence = Evidence::Unverified;

    const Method* method(Source source) const;
    QString package(Source source) const;
};

struct Console {
    QString id;
    QString name;
    QStringList aliases;    // other ids libraries use for it
    QString emulator;
    QStringList formats;    // file extensions that start directly
    QStringList packages;   // file extensions the emulator installs first
    QHash<QString, QString> blocked; // extension → why it cannot, and what to do
};

const QList<Definition>& definitions();
const QList<Console>& consoles();
const Definition* definition(const QString& id);
// By id or alias, ignoring case.
const Console* console(const QString& id);
QList<const Console*> consolesOf(const QString& emulator);

// Everything wrong with the tables, for the test that keeps them sound.
QStringList validateRegistry();

} // namespace Emulators
