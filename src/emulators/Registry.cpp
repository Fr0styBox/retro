#include "Registry.h"

#include <QRegularExpression>
#include <QSet>
#include <QUrl>

namespace Emulators {
namespace {

using Base = Location::Base;

Method system(const QString& package) { return { Source::System, package, {} }; }
Method aur(const QString& package) { return { Source::Aur, package, {} }; }
Method flatpak(const QString& id) { return { Source::Flatpak, id, {} }; }
Method upstream(const QString& repository, const QString& asset,
                Release::Version version = Release::Version::Tag, const QString& member = {})
{
    return { Source::Upstream, {}, { repository, asset, member, version } };
}

Location config(const QStringList& paths) { return { Base::Config, paths }; }
Location data(const QStringList& paths) { return { Base::Data, paths }; }
Location home(const QStringList& paths) { return { Base::Home, paths }; }

QList<Definition> buildDefinitions()
{
    const QString file = QStringLiteral("{file}");
    const QString full = QStringLiteral("{fullscreen}");
    QList<Definition> all;
    const auto add = [&all](const char* id, const char* name, const char* website,
                            const char* repository) -> Definition& {
        Definition d;
        d.id = QString::fromLatin1(id);
        d.name = QString::fromLatin1(name);
        d.website = QString::fromLatin1(website);
        d.repository = QString::fromLatin1(repository);
        d.systems = { QStringLiteral("linux") };
        all.append(d);
        return all.last();
    };

    {
        // SourMesen/Mesen2 was archived in 2026 and points to MesenCE.
        auto& d = add("mesen", "Mesen", "https://github.com/nesdev-org/MesenCE",
                      "https://github.com/nesdev-org/MesenCE");
        d.methods = { upstream("nesdev-org/MesenCE", R"(\AMesen_[0-9.]+_Linux_x64\.zip\z)",
                               Release::Version::Tag, "Mesen"),
                      aur("mesen-ce") };
        d.executables = { "Mesen", "mesen" };
        d.icons = { "Mesen", "mesen" };
        d.launch = { full, file };
        d.fullscreen = { "--fullscreen" };
        d.saves = { config({ "MesenCE/Saves", "Mesen2/Saves" }) };
        d.states = { config({ "MesenCE/SaveStates", "Mesen2/SaveStates" }) };
        d.config = { config({ "MesenCE", "Mesen2" }) };
        d.controllers = { config({ "MesenCE/settings.json", "Mesen2/settings.json" }) };
        d.limitations = "Needs SDL2 from your distribution. The first time, it asks where to keep its data; "
                        "choose your user profile.";
    }
    {
        // Upstream publishes no Linux build.
        auto& d = add("sameboy", "SameBoy", "https://sameboy.github.io/",
                      "https://github.com/LIJI32/SameBoy");
        d.methods = { flatpak("io.github.sameboy.SameBoy"), aur("sameboy") };
        d.executables = { "sameboy" };
        d.icons = { "io.github.sameboy.SameBoy", "sameboy" };
        d.launch = { full, file };
        d.fullscreen = { "--fullscreen" };
        d.savesBesideGame = true;
        d.config = { data({ "SameBoy" }) };
        d.controllers = { data({ "SameBoy/prefs.bin" }) };
        d.limitations = "Cannot open zipped games.";
    }
    {
        // The 1.63 AppImage predates GitHub's published checksums, so it
        // is not offered.
        auto& d = add("snes9x", "Snes9x", "https://www.snes9x.com/",
                      "https://github.com/snes9xgit/snes9x");
        d.methods = { system("snes9x-gtk"), flatpak("com.snes9x.Snes9x") };
        d.executables = { "snes9x-gtk" };
        d.icons = { "com.snes9x.Snes9x", "snes9x" };
        d.launch = { file };
        d.savesBesideGame = true;
        d.config = { config({ "snes9x" }) };
        d.controllers = { config({ "snes9x/snes9x.conf" }) };
        d.limitations = "Has no fullscreen option on the command line. Turn on fullscreen after "
                        "opening a game in its own preferences.";
    }
    {
        // "latest" is a rolling tag that always holds the stable build.
        auto& d = add("duckstation", "DuckStation", "https://www.duckstation.org/",
                      "https://github.com/stenzek/duckstation");
        d.methods = { upstream("stenzek/duckstation", R"(\ADuckStation-x64\.AppImage\z)",
                               Release::Version::Date),
                      flatpak("org.duckstation.DuckStation"), aur("duckstation-qt-bin") };
        d.executables = { "duckstation-qt", "duckstation" };
        d.icons = { "org.duckstation.DuckStation", "duckstation-qt", "duckstation" };
        d.launch = { "-batch", full, "--", file };
        d.fullscreen = { "-fullscreen" };
        d.saves = { { Base::ConfigIfSet, { "duckstation/memcards" } } };
        d.states = { { Base::ConfigIfSet, { "duckstation/savestates" } } };
        d.config = { { Base::ConfigIfSet, { "duckstation" } } };
        d.controllers = { { Base::ConfigIfSet, { "duckstation/inputprofiles" } } };
        Firmware bios;
        bios.name = "PlayStation BIOS";
        bios.help = "A BIOS image dumped from your own console.";
        bios.check = Firmware::Check::FileOfSize;
        bios.location = { Base::ConfigIfSet, { "duckstation/bios" } };
        d.limitations = "Shows its own setup the first time.";
        bios.sizes = { 0x80000, 0x400000, 0x3E66F0 };
        bios.settings = { Base::ConfigIfSet, { "duckstation/settings.ini" } };
        bios.section = "BIOS";
        bios.key = "SearchDirectory";
        bios.import = Firmware::Import::Copy;
        d.firmware = { bios };
    }
    {
        auto& d = add("rmg", "Rosalie's Mupen GUI", "https://github.com/Rosalie241/RMG",
                      "https://github.com/Rosalie241/RMG");
        d.methods = { upstream("Rosalie241/RMG", R"(\ARMG-Portable-Linux64-.+\.AppImage\z)"),
                      flatpak("com.github.Rosalie241.RMG"), aur("rmg") };
        d.executables = { "RMG" };
        d.icons = { "com.github.Rosalie241.RMG" };
        d.launch = { full, "--nogui", "--quit-after-emulation", file };
        d.fullscreen = { "--fullscreen" };
        d.saves = { data({ "RMG/Save/Game" }) };
        d.states = { data({ "RMG/Save/State" }) };
        d.config = { config({ "RMG" }) };
        d.controllers = { config({ "RMG/mupen64plus.cfg" }) };
        d.limitations = "Games on 64DD disks have to be opened from RMG.";
    }
    {
        auto& d = add("pcsx2", "PCSX2", "https://pcsx2.net/", "https://github.com/PCSX2/pcsx2");
        d.methods = { upstream("PCSX2/pcsx2", R"(\Apcsx2-v[0-9.]+-linux-appimage-x64-Qt\.AppImage\z)"),
                      flatpak("net.pcsx2.PCSX2"), aur("pcsx2") };
        d.executables = { "pcsx2-qt", "pcsx2" };
        d.icons = { "net.pcsx2.PCSX2", "PCSX2" };
        d.launch = { "-batch", full, "--", file };
        d.fullscreen = { "-fullscreen" };
        d.saves = { config({ "PCSX2/memcards" }) };
        d.states = { config({ "PCSX2/sstates" }) };
        d.config = { config({ "PCSX2" }) };
        d.controllers = { config({ "PCSX2/inputprofiles" }) };
        Firmware bios;
        bios.name = "PlayStation 2 BIOS";
        bios.help = "A BIOS image dumped from your own console. Choose it in PCSX2 the first time.";
        bios.check = Firmware::Check::FileOfSize;
        bios.location = config({ "PCSX2/bios" });
        d.limitations = "Shows its own setup the first time.";
        bios.minimumSize = 4 * 1024 * 1024;
        bios.maximumSize = 8 * 1024 * 1024;
        bios.settings = config({ "PCSX2/inis/PCSX2.ini" });
        bios.section = "Folders";
        bios.key = "Bios";
        bios.import = Firmware::Import::Copy;
        d.firmware = { bios };
    }
    {
        auto& d = add("mgba", "mGBA", "https://mgba.io/", "https://github.com/mgba-emu/mgba");
        d.methods = { system("mgba-qt"),
                      upstream("mgba-emu/mgba", R"(\AmGBA-[0-9.]+-appimage-x64\.appimage\z)"),
                      flatpak("io.mgba.mGBA") };
        d.executables = { "mgba-qt" };
        d.icons = { "io.mgba.mGBA" };
        d.launch = { full, file };
        d.fullscreen = { "-f" };
        d.savesBesideGame = true;
        d.config = { config({ "mgba" }) };
        d.controllers = { config({ "mgba/config.ini" }) };
    }
    {
        // Dolphin's own AppImage comes without a published checksum.
        // The package is dolphin-emu; "dolphin" is KDE's file manager.
        auto& d = add("dolphin", "Dolphin", "https://dolphin-emu.org/",
                      "https://github.com/dolphin-emu/dolphin");
        d.methods = { system("dolphin-emu"), flatpak("org.DolphinEmu.dolphin-emu") };
        d.executables = { "dolphin-emu" };
        d.icons = { "org.DolphinEmu.dolphin-emu", "dolphin-emu" };
        d.launch = { "--batch", full, "--exec", file };
        d.fullscreen = { "--config", "Dolphin.Display.Fullscreen=True" };
        d.saves = { data({ "dolphin-emu/GC" }), data({ "dolphin-emu/Wii" }) };
        d.states = { data({ "dolphin-emu/StateSaves" }) };
        d.config = { config({ "dolphin-emu" }) };
        d.controllers = { config({ "dolphin-emu/Profiles" }) };
    }
    {
        auto& d = add("xemu", "xemu", "https://xemu.app/", "https://github.com/xemu-project/xemu");
        d.methods = { upstream("xemu-project/xemu", R"(\Axemu-[0-9.]+-x86_64\.AppImage\z)"),
                      flatpak("app.xemu.xemu"), aur("xemu-bin") };
        d.executables = { "xemu" };
        d.icons = { "app.xemu.xemu", "xemu" };
        d.launch = { full, "-dvd_path", file };
        d.fullscreen = { "-full-screen" };
        d.saves = { data({ "xemu/xemu" }) };
        d.config = { data({ "xemu/xemu" }) };
        d.controllers = { data({ "xemu/xemu/xemu.toml" }) };
        const auto image = [](const char* name, const char* key) {
            Firmware f;
            f.name = name;
            f.help = "Open xemu and choose the file under Settings, System.";
            f.check = Firmware::Check::Setting;
            f.settings = data({ "xemu/xemu/xemu.toml" });
            f.section = "sys.files";
            f.key = key;
            return f;
        };
        d.firmware = { image("MCPX boot ROM", "bootrom_path"), image("Flash ROM (BIOS)", "flashrom_path"),
                       image("Hard disk image", "hdd_path") };
        d.limitations = "Plays XISO images. Full disc dumps have to be converted first. Saves live "
                        "inside the hard disk image.";
    }
    {
        auto& d = add("melonds", "melonDS", "https://melonds.kuribo64.net/",
                      "https://github.com/melonDS-emu/melonDS");
        d.methods = { upstream("melonDS-emu/melonDS", R"(\AmelonDS-[0-9.]+-appimage-x86_64\.zip\z)",
                               Release::Version::Tag, "melonDS-x86_64.AppImage"),
                      flatpak("net.kuribo64.melonDS"), aur("melonds") };
        d.executables = { "melonDS" };
        d.icons = { "net.kuribo64.melonDS" };
        d.launch = { full, file };
        d.fullscreen = { "--fullscreen" };
        d.savesBesideGame = true;
        d.config = { config({ "melonDS" }) };
        d.controllers = { config({ "melonDS/melonDS.toml" }) };
        d.limitations = "DSi software needs firmware files, which you choose in melonDS.";
    }
    {
        auto& d = add("ppsspp", "PPSSPP", "https://www.ppsspp.org/", "https://github.com/hrydgard/ppsspp");
        d.methods = { system("ppsspp"),
                      upstream("hrydgard/ppsspp", R"(\APPSSPP-v[0-9.]+-anylinux-x86_64\.AppImage\z)"),
                      flatpak("org.ppsspp.PPSSPP") };
        d.executables = { "PPSSPPSDL" };
        d.icons = { "org.ppsspp.PPSSPP", "ppsspp" };
        d.launch = { full, "--pause-menu-exit", file };
        d.fullscreen = { "--fullscreen" };
        d.saves = { config({ "ppsspp/PSP/SAVEDATA" }) };
        d.states = { config({ "ppsspp/PSP/PPSSPP_STATE" }) };
        d.config = { config({ "ppsspp/PSP/SYSTEM" }) };
        d.controllers = { config({ "ppsspp/PSP/SYSTEM/controls.ini" }) };
    }
    {
        // Canary publishes a native Linux build, so Wine is not needed.
        // Every commit is a release tagged by its hash.
        auto& d = add("xenia", "Xenia Canary", "https://xenia.jp/",
                      "https://github.com/xenia-canary/xenia-canary");
        d.methods = { upstream("xenia-canary/xenia-canary", R"(\Axenia_canary_linux\.AppImage\z)",
                               Release::Version::Date),
                      aur("xenia-canary-bin") };
        d.executables = { "xenia_canary", "xenia-canary" };
        d.icons = { "xenia-canary", "xenia_canary" };
        d.launch = { full, file };
        d.fullscreen = { "--fullscreen=true" };
        d.saves = { data({ "Xenia/content" }) };
        d.config = { data({ "Xenia" }) };
        d.controllers = { data({ "Xenia/xenia-canary.config.toml" }) };
        d.limitations = "Experimental. Needs an X11 or XWayland display and a Vulkan driver.";
    }
    {
        auto& d = add("rpcs3", "RPCS3", "https://rpcs3.net/", "https://github.com/RPCS3/rpcs3");
        d.methods = { upstream("RPCS3/rpcs3-binaries-linux", R"(\Arpcs3-v[0-9.]+-[0-9]+-[0-9a-f]+_linux64\.AppImage\z)",
                               Release::Version::Name),
                      flatpak("net.rpcs3.RPCS3"), aur("rpcs3-bin") };
        d.executables = { "rpcs3" };
        d.icons = { "net.rpcs3.RPCS3", "rpcs3" };
        d.launch = { "--no-gui", full, file };
        d.fullscreen = { "--fullscreen" };
        d.saves = { config({ "rpcs3/dev_hdd0/home/00000001/savedata" }) };
        d.states = { config({ "rpcs3/savestates" }) };
        d.config = { config({ "rpcs3" }) };
        d.controllers = { config({ "rpcs3/input_configs" }) };
        Firmware system;
        system.name = "PlayStation 3 system software";
        system.help = "PS3UPDAT.PUP, the update file Sony publishes for the console.";
        system.location = config({ "rpcs3/dev_flash/vsh/etc/version.txt" });
        system.import = Firmware::Import::Emulator;
        system.importArguments = { "--installfw", file };
        d.firmware = { system };
        d.titles = config({ "rpcs3/dev_hdd0/game" });
        d.installPackage = { "--installpkg", file };
        d.packageHelp = "Install it in RPCS3 and close RPCS3 when it has finished. The game then starts from "
                        "this same entry, so there is nothing to add to your library. Keep the PKG file.";
    }
    {
        auto& d = add("azahar", "Azahar", "https://azahar-emu.org/", "https://github.com/azahar-emu/azahar");
        d.methods = { upstream("azahar-emu/azahar", R"(\Aazahar\.AppImage\z)"),
                      flatpak("org.azahar_emu.Azahar"), aur("azahar") };
        d.executables = { "azahar" };
        d.icons = { "org.azahar_emu.Azahar", "azahar" };
        d.launch = { full, file };
        d.fullscreen = { "-f" };
        d.saves = { data({ "azahar-emu/sdmc" }), data({ "azahar-emu/nand" }) };
        d.states = { data({ "azahar-emu/states" }) };
        d.config = { config({ "azahar-emu" }) };
        d.controllers = { config({ "azahar-emu/qt-config.ini" }) };
        d.titles = data({ "azahar-emu/sdmc/Nintendo 3DS/00000000000000000000000000000000/"
                          "00000000000000000000000000000000/title" });
        d.installPackage = { "--install", file };
        d.packageHelp = "Install it in Azahar and close Azahar when it has finished. The game then starts from "
                        "this same entry, so there is nothing to add to your library. Keep the CIA file.";
        d.limitations = "Plays decrypted games only.";
    }
    {
        // Vita3K-builds keeps each numbered build; the main repository
        // only has one tag that moves.
        auto& d = add("vita3k", "Vita3K", "https://vita3k.org/", "https://github.com/Vita3K/Vita3K");
        d.methods = { upstream("Vita3K/Vita3K-builds", R"(\AVita3K-x86_64\.AppImage\z)"), aur("vita3k-bin") };
        d.executables = { "vita3k", "Vita3K" };
        d.icons = { "vita3k", "Vita3K" };
        d.launch = { full, "-r", "{title}" };
        d.launchFile = { full, file };
        d.fullscreen = { "--fullscreen" };
        d.saves = { data({ "Vita3K/Vita3K/ux0/user/00/savedata" }) };
        d.config = { config({ "Vita3K" }) };
        d.controllers = { config({ "Vita3K/config.yml" }) };
        Firmware system;
        system.name = "PlayStation Vita system software";
        system.help = "PSVUPDAT.PUP, the update file Sony publishes for the console. Vita3K also asks "
                      "for the separate font package.";
        system.location = data({ "Vita3K/Vita3K/os0" });
        system.import = Firmware::Import::Emulator;
        system.importArguments = { "--firmware", file };
        d.firmware = { system };
        d.titles = data({ "Vita3K/Vita3K/ux0/app" });
        d.packageHelp = "Open Vita3K, choose File, then Install .pkg, and select this file. Vita3K asks for the "
                        "zRIF licence of your own copy. Close Vita3K when it has finished. The game then starts "
                        "from this same entry, so there is nothing to add to your library. Keep the PKG file.";
        d.limitations = "Experimental. Games run from Vita3K's own storage once they are installed. Shows a "
                        "welcome window until you turn it off.";
    }
    {
        auto& d = add("cemu", "Cemu", "https://cemu.info/", "https://github.com/cemu-project/Cemu");
        d.methods = { upstream("cemu-project/Cemu", R"(\ACemu-[0-9.]+-x86_64\.AppImage\z)"),
                      flatpak("info.cemu.Cemu"), aur("cemu-bin") };
        d.executables = { "cemu", "Cemu" };
        d.icons = { "info.cemu.Cemu" };
        d.launch = { full, "--game", file };
        d.fullscreen = { "--fullscreen" };
        d.saves = { data({ "Cemu/mlc01/usr/save" }) };
        d.config = { config({ "Cemu" }) };
        d.controllers = { config({ "Cemu/controllerProfiles" }) };
        Firmware keys;
        keys.name = "Disc keys (keys.txt)";
        keys.required = false;
        keys.help = "Only for encrypted WUD and WUX images, using keys from your own discs.";
        keys.location = data({ "Cemu/keys.txt" });
        keys.import = Firmware::Import::Copy;
        keys.importName = "keys.txt";
        d.firmware = { keys };
        d.limitations = "Shows its own setup the first time. Has no save states.";
    }
    {
        auto& d = add("shadps4", "shadPS4", "https://shadps4.net/", "https://github.com/shadps4-emu/shadPS4");
        d.methods = { upstream("shadps4-emu/shadPS4", R"(\Ashadps4-linux-sdl-[0-9.]+\.zip\z)",
                               Release::Version::Tag, "Shadps4-sdl.AppImage"),
                      flatpak("net.shadps4.shadPS4"), aur("shadps4-bin") };
        d.executables = { "shadps4" };
        d.icons = { "net.shadps4.shadPS4" };
        d.launch = { full, "--game", file };
        d.fullscreen = { "--fullscreen", "true" };
        d.open = { "--big-picture" };
        d.saves = { data({ "shadPS4/home" }) };
        d.config = { data({ "shadPS4" }) };
        d.controllers = { data({ "shadPS4/input_config" }) };
        Firmware modules;
        modules.name = "System modules";
        modules.required = false;
        modules.help = "Some games need modules from your own console in the sys_modules folder.";
        modules.location = data({ "shadPS4/sys_modules" });
        d.firmware = { modules };
        d.limitations = "Experimental. Has no save states.";
    }
    {
        // GitHub removed Eden after a DMCA notice, and the project's own
        // downloads have no checksum, so those are not offered.
        auto& d = add("eden", "Eden", "https://eden-emu.dev/", "https://git.eden-emu.dev/eden-emu/eden");
        d.methods = { flatpak("dev.eden_emu.eden"), aur("eden") };
        d.executables = { "eden" };
        d.icons = { "dev.eden_emu.eden" };
        d.launch = { full, "-g", file };
        d.fullscreen = { "-f" };
        d.saves = { data({ "eden/nand/user/save" }) };
        d.config = { config({ "eden" }) };
        d.controllers = { config({ "eden/input" }) };
        Firmware keys;
        keys.name = "Console keys (prod.keys)";
        keys.help = "Keys dumped from your own console.";
        keys.location = data({ "eden/keys/prod.keys" });
        keys.import = Firmware::Import::Copy;
        keys.importName = "prod.keys";
        Firmware system;
        system.name = "System firmware";
        system.required = false;
        system.help = "Some games need it. Install it from Eden's Tools menu.";
        system.location = data({ "eden/nand/system/Contents/registered" });
        d.firmware = { keys, system };
        d.limitations = "Has no save states.";
    }

    {
        // Finds a game by the name of its ZIP, which has to be the name
        // MAME gives that set, and looks for it in the ROM's own folder.
        auto& d = add("mame", "MAME", "https://www.mamedev.org/", "https://github.com/mamedev/mame");
        d.methods = { system("mame"), flatpak("org.mamedev.MAME") };
        d.executables = { "mame" };
        d.icons = { "org.mamedev.MAME", "mame" };
        d.launch = { full, "-skip_gameinfo", "-rompath", "{folder}", "{name}" };
        d.fullscreen = { "-nowindow" };
        d.windowed = { "-window" };
        d.saves = { home({ ".mame/nvram" }) };
        d.states = { home({ ".mame/sta" }) };
        d.config = { home({ ".mame" }) };
        d.controllers = { home({ ".mame/cfg" }) };
        d.exits = {
            { 2, "MAME found no complete set for %1. The file is missing parts, or was made for another MAME version." },
            { 5, "MAME knows no game called %1. The file has to keep the short name MAME uses for that game." } };
        d.limitations = "Each ZIP has to be a complete set for this version of MAME and keep its short name, "
                        "such as dkong.zip.";
    }
    {
        // The AUR packages are out of date and the project's own builds
        // have no checksum.
        auto& d = add("blastem", "BlastEm", "https://www.retrodev.com/blastem/",
                      "https://www.retrodev.com/repos/blastem");
        d.methods = { flatpak("com.retrodev.blastem") };
        d.executables = { "blastem" };
        d.icons = { "com.retrodev.blastem", "blastem" };
        d.launch = { full, file };
        d.fullscreen = { "-f" };
        d.saves = { data({ "blastem" }) };
        d.states = { data({ "blastem" }) };
        d.config = { config({ "blastem" }) };
        d.controllers = { config({ "blastem/blastem.cfg" }) };
    }

    // Checked on 28 December 2026 on Arch Linux; docs/EMULATORS.md says
    // how. Add an emulator only after repeating it.
    const QStringList plays{ "mesen", "sameboy", "snes9x", "mgba", "dolphin", "melonds", "ppsspp", "azahar",
                             "rmg", "mame", "blastem" };
    const QStringList starts{ "duckstation", "pcsx2", "xemu", "xenia", "rpcs3", "vita3k", "cemu",
                              "shadps4", "eden" };
    for (Definition& d : all)
        d.evidence = plays.contains(d.id) ? Definition::Evidence::Plays
            : starts.contains(d.id) ? Definition::Evidence::Starts : Definition::Evidence::Unverified;
    return all;
}

QList<Console> buildConsoles()
{
    const QStringList discs{ "iso", "gcm", "gcz", "ciso", "rvz", "wia", "dol", "elf", "m3u" };
    return {
        { "nes", "Nintendo Entertainment System", { "famicom", "fc" }, "mesen",
          { "nes", "unf", "unif", "zip", "7z" }, {}, {} },
        { "gb", "Game Boy", { "gameboy", "dmg" }, "sameboy", { "gb", "gbc" }, {}, {} },
        { "snes", "Super Nintendo", { "sfc", "superfamicom", "supernintendo" }, "snes9x",
          { "sfc", "smc", "fig", "swc", "bs", "zip" }, {}, {} },
        { "ps1", "PlayStation", { "psx", "playstation" }, "duckstation",
          { "cue", "bin", "img", "iso", "chd", "pbp", "ecm", "mds", "ccd", "m3u" }, {}, {} },
        { "n64", "Nintendo 64", { "nintendo64" }, "rmg", { "z64", "n64", "v64", "zip", "7z" }, {}, {} },
        { "gbc", "Game Boy Color", { "gameboycolor" }, "sameboy", { "gbc", "gb" }, {}, {} },
        { "ps2", "PlayStation 2", { "playstation2" }, "pcsx2",
          { "iso", "chd", "cso", "zso", "bin", "img", "mdf", "gz" }, {}, {} },
        { "gba", "Game Boy Advance", { "gameboyadvance" }, "mgba", { "gba", "agb", "zip", "7z" }, {}, {} },
        { "gamecube", "GameCube", { "gc", "ngc", "gcn" }, "dolphin", discs + QStringList{ "tgc" }, {}, {} },
        { "xbox", "Xbox", {}, "xemu", { "iso", "xiso" }, {}, {} },
        { "nds", "Nintendo DS", { "ds", "nintendods" }, "melonds",
          { "nds", "srl", "dsi", "ids", "zip", "7z", "rar" }, {}, {} },
        { "psp", "PlayStation Portable", { "playstationportable" }, "ppsspp",
          { "iso", "cso", "chd", "pbp", "elf", "prx" }, {}, {} },
        { "xbox360", "Xbox 360", { "x360" }, "xenia", { "iso", "xex", "zar" }, {}, {} },
        { "ps3", "PlayStation 3", { "playstation3" }, "rpcs3", { "bin", "self", "elf", "iso" }, { "pkg" }, {} },
        { "wii", "Wii", { "nintendowii" }, "dolphin", discs + QStringList{ "wbfs", "wad", "nfs" }, {}, {} },
        { "n3ds", "Nintendo 3DS", { "3ds", "nintendo3ds" }, "azahar",
          { "3ds", "cci", "cxi", "app", "3dsx", "zcci", "zcxi", "z3dsx", "elf", "axf" },
          { "cia" }, { { "zcia", "Azahar has to install ZCIA files first. Open Azahar from Emulators and install it there." } } },
        { "psvita", "PlayStation Vita", { "vita", "playstationvita" }, "vita3k", { "bin", "vpk", "zip" }, { "pkg" }, {} },
        { "wiiu", "Wii U", { "nintendowiiu" }, "cemu", { "wua", "wud", "wux", "wuhb", "rpx", "iso" }, {}, {} },
        { "ps4", "PlayStation 4", { "playstation4" }, "shadps4", { "bin", "elf", "oelf" }, {},
          { { "pkg", "shadPS4 cannot open PKG files. Add the eboot.bin of an extracted game instead." } } },
        { "switch", "Nintendo Switch", { "ns", "nintendoswitch" }, "eden", { "nsp", "xci", "nca", "nro", "nso" }, {},
          { { "nsz", "Eden cannot open compressed NSZ files. Convert it to NSP first." },
            { "xcz", "Eden cannot open compressed XCZ files. Convert it to XCI first." } } },
        { "arcade", "Arcade", { "mame" }, "mame", { "zip", "7z" }, {}, {} },
        { "megadrive", "Mega Drive", { "genesis", "md", "segamegadrive", "segagenesis" }, "blastem",
          { "md", "gen", "smd", "bin", "zip" }, {}, {} }
    };
}

} // namespace

const Method* Definition::method(Source source) const
{
    for (const Method& method : methods)
        if (method.source == source)
            return &method;
    return nullptr;
}

QString Definition::package(Source source) const
{
    const Method* found = method(source);
    return found ? found->package : QString();
}

const QList<Definition>& definitions()
{
    static const QList<Definition> all = buildDefinitions();
    return all;
}

const QList<Console>& consoles()
{
    static const QList<Console> all = buildConsoles();
    return all;
}

const Definition* definition(const QString& id)
{
    for (const Definition& d : definitions())
        if (d.id == id)
            return &d;
    return nullptr;
}

const Console* console(const QString& id)
{
    const QString key = id.toLower();
    for (const Console& c : consoles())
        if (c.id == key || c.aliases.contains(key))
            return &c;
    return nullptr;
}

QList<const Console*> consolesOf(const QString& emulator)
{
    QList<const Console*> result;
    for (const Console& c : consoles())
        if (c.emulator == emulator)
            result.append(&c);
    return result;
}

QStringList validateRegistry()
{
    QStringList problems;
    QSet<QString> ids, packages;
    for (const Definition& d : definitions()) {
        const auto problem = [&problems, &d](const QString& text) {
            problems.append(d.id + QStringLiteral(": ") + text);
        };
        if (d.id.isEmpty() || ids.contains(d.id))
            problem(QStringLiteral("id is empty or repeated"));
        ids.insert(d.id);
        for (const QString& address : { d.website, d.repository }) {
            const QUrl url(address, QUrl::StrictMode);
            if (!url.isValid() || url.scheme() != QLatin1String("https") || url.host().isEmpty())
                problem(QStringLiteral("needs https links: ") + address);
        }
        if (d.name.isEmpty() || d.systems.isEmpty() || d.executables.isEmpty() || d.config.isEmpty())
            problem(QStringLiteral("is incomplete"));
        if (d.methods.isEmpty())
            problem(QStringLiteral("cannot be installed"));
        if (d.saves.isEmpty() && !d.savesBesideGame)
            problem(QStringLiteral("does not say where saves are"));

        const QStringList forms = d.launchFile.isEmpty() ? QStringList{ d.launch.join(QLatin1Char('\n')) }
            : QStringList{ d.launch.join(QLatin1Char('\n')), d.launchFile.join(QLatin1Char('\n')) };
        for (const QString& form : forms) {
            if (!form.contains(QLatin1String("{file}")) && !form.contains(QLatin1String("{title}"))
                && !(form.contains(QLatin1String("{folder}")) && form.contains(QLatin1String("{name}"))))
                problem(QStringLiteral("does not pass the game"));
            if (form.contains(QLatin1String("{fullscreen}")) == d.fullscreen.isEmpty()
                || (d.fullscreen.isEmpty() && !d.windowed.isEmpty()))
                problem(QStringLiteral("fullscreen arguments and their place disagree"));
        }

        QSet<Source> sources;
        for (const Method& m : d.methods) {
            if (sources.contains(m.source))
                problem(QStringLiteral("repeats an installation source"));
            sources.insert(m.source);
            if (m.source == Source::Upstream) {
                if (!QRegularExpression(m.release.asset).isValid() || m.release.asset.isEmpty()
                    || m.release.repository.count(QLatin1Char('/')) != 1)
                    problem(QStringLiteral("has an invalid upstream release"));
            } else if (m.package.isEmpty() || packages.contains(sourceKey(m.source) + m.package)) {
                problem(QStringLiteral("has an empty or shared package name"));
            }
            packages.insert(sourceKey(m.source) + m.package);
        }
        for (const Firmware& f : d.firmware) {
            if (f.name.isEmpty() || f.help.isEmpty())
                problem(QStringLiteral("has undescribed firmware"));
            if (f.check == Firmware::Check::Setting ? f.key.isEmpty() : f.location.paths.isEmpty())
                problem(QStringLiteral("has firmware that cannot be checked"));
            if (f.import == Firmware::Import::Emulator && !f.importArguments.contains(QStringLiteral("{file}")))
                problem(QStringLiteral("has a firmware import without a file"));
        }
        if (consolesOf(d.id).isEmpty())
            problem(QStringLiteral("plays nothing"));
    }

    QSet<QString> names;
    for (const Console& c : consoles()) {
        if (!definition(c.emulator))
            problems.append(c.id + QStringLiteral(": unknown emulator ") + c.emulator);
        if (c.formats.isEmpty())
            problems.append(c.id + QStringLiteral(": lists no file types"));
        for (const QString& name : QStringList{ c.id } + c.aliases) {
            if (names.contains(name) || name != name.toLower())
                problems.append(c.id + QStringLiteral(": repeated or upper-case name ") + name);
            names.insert(name);
        }
        const Definition* player = definition(c.emulator);
        for (const QString& package : c.packages) {
            if (c.formats.contains(package) || c.blocked.contains(package))
                problems.append(c.id + QStringLiteral(": installs what it also plays or refuses: ") + package);
            if (player && (player->titles.paths.isEmpty() || player->packageHelp.isEmpty()))
                problems.append(c.id + QStringLiteral(": does not say how to install ") + package);
        }
        for (auto it = c.blocked.constBegin(); it != c.blocked.constEnd(); ++it)
            if (c.formats.contains(it.key()))
                problems.append(c.id + QStringLiteral(": both plays and refuses ") + it.key());
    }
    return problems;
}

} // namespace Emulators
