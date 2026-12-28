#pragma once
#include "Installation.h"

#include <QString>

// Games that come as an installer: PlayStation 3 and Vita PKG files and
// Nintendo 3DS CIA files. An emulator installs them into its own storage
// and plays that copy. Both formats name the title they hold, so Retro
// can find the installed copy and start it from the library entry.
namespace Emulators {

struct Package {
    enum class Format { None, Ps3, Vita, Ctr };
    Format format = Format::None;
    QString title;          // NPEB00037, PCSD00001 or 0004000000076500
    QString contentId;      // PlayStation: also the name of its licence file
    quint32 program = 0;    // 3DS: the content that holds the game
    bool licensed = false;  // PlayStation: does not run without a licence
    bool encrypted = false; // 3DS: only installs with the console's keys

    explicit operator bool() const { return format != Format::None; }
};

// Reads the header only. Empty when the file is not such a package.
Package readPackage(const QString& file);

// The program the emulator installed from this package, or empty.
QString installedProgram(const Package& package, const Definition& emulator,
                         const Installation& installation, const Host& host);

// PlayStation 3: a paid game whose licence RPCS3 has not been given.
bool missingLicence(const Package& package, const Installation& installation, const Host& host);

} // namespace Emulators
