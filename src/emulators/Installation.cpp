#include "Installation.h"
#include "Payload.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <unistd.h>

namespace Emulators {
namespace {

QString runQuietly(const QString& program, const QStringList& arguments)
{
    QProcess process;
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("LC_ALL"), QStringLiteral("C"));
    process.setProcessEnvironment(environment);
    process.setStandardInputFile(QProcess::nullDevice());
    process.setStandardErrorFile(QProcess::nullDevice());
    process.start(program, arguments, QIODevice::ReadOnly);
    if (!process.waitForFinished(15000)) {
        process.kill();
        process.waitForFinished(1000);
        return {};
    }
    return QString::fromUtf8(process.readAllStandardOutput());
}

bool hasContents(const QString& path)
{
    const QFileInfo info(path);
    if (!info.isDir())
        return info.isFile() && info.size() > 0;
    return QDirIterator(path, QDir::AllEntries | QDir::NoDotAndDotDot).hasNext();
}

} // namespace

Installation locate(const Definition& emulator, const Host& host)
{
    Installation result;
    const Payload::Receipt receipt = Payload::read(host.store, emulator.id);
    if (receipt.valid()) {
        result.source = Source::Upstream;
        result.program = receipt.program;
        // An emulator that updated itself is no longer the build the
        // receipt describes.
        if (receipt.untouched) {
            result.version = receipt.version;
            result.published = receipt.published;
        }
        return result;
    }

    for (const QString& name : emulator.executables) {
        const QString program = host.find(name);
        if (!program.isEmpty()) {
            result.source = Source::External;
            result.program = program;
            return result;
        }
    }

    const QString flatpak = host.find(QStringLiteral("flatpak"));
    const QString app = emulator.package(Source::Flatpak);
    if (!flatpak.isEmpty() && !app.isEmpty()) {
        for (qsizetype i = 0; i < host.flatpakRoots.size(); ++i) {
            if (!QFileInfo::exists(host.flatpakRoots.at(i) + QStringLiteral("/app/") + app
                                   + QStringLiteral("/current")))
                continue;
            result.source = Source::Flatpak;
            result.program = flatpak;
            result.package = app;
            result.perUser = i == 0;
            return result;
        }
    }
    return result;
}

QHash<QString, QPair<QString, QString>> parsePacmanOwners(const QString& output)
{
    // "/usr/bin/dolphin-emu is owned by dolphin-emu 1:2609-1"
    static const QRegularExpression line(QStringLiteral("^(/.+) is owned by (\\S+) (\\S+)$"),
                                         QRegularExpression::MultilineOption);
    QHash<QString, QPair<QString, QString>> owners;
    auto matches = line.globalMatch(output);
    while (matches.hasNext()) {
        const auto match = matches.next();
        owners.insert(match.captured(1), { match.captured(2), match.captured(3) });
    }
    return owners;
}

QHash<QString, QPair<QString, bool>> parseFlatpakList(const QString& output)
{
    // application, version and installation, separated by tabs. The
    // version is empty for an app that does not declare one.
    QHash<QString, QPair<QString, bool>> apps;
    const QStringList lines = output.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const QString& line : lines) {
        const QStringList columns = line.split(QLatin1Char('\t'));
        if (columns.size() != 3)
            continue;
        const QString id = columns.at(0).trimmed();
        const bool user = columns.at(2).trimmed() == QLatin1String("user");
        if (user || !apps.contains(id))
            apps.insert(id, { columns.at(1).trimmed(), user });
    }
    return apps;
}

void identify(QHash<QString, Installation>& found, const Host& host)
{
    QStringList programs;
    bool flatpaks = false;
    for (const Installation& installation : std::as_const(found)) {
        if (installation.source == Source::External)
            programs.append(installation.program);
        flatpaks = flatpaks || installation.source == Source::Flatpak;
    }

    if (!programs.isEmpty() && host.usesPacman()) {
        const QString pacman = host.find(QStringLiteral("pacman"));
        const auto owners = parsePacmanOwners(
            runQuietly(pacman, QStringList{ QStringLiteral("-Qo"), QStringLiteral("--") } + programs));
        const QStringList foreign = owners.isEmpty() ? QStringList()
            : runQuietly(pacman, { QStringLiteral("-Qmq") }).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        for (Installation& installation : found) {
            const auto owner = owners.constFind(installation.program);
            if (installation.source != Source::External || owner == owners.constEnd())
                continue;
            installation.package = owner->first;
            installation.version = owner->second;
            installation.source = foreign.contains(owner->first) ? Source::Aur : Source::System;
        }
    }

    if (flatpaks) {
        const auto apps = parseFlatpakList(runQuietly(host.find(QStringLiteral("flatpak")),
            { QStringLiteral("list"), QStringLiteral("--app"),
              QStringLiteral("--columns=application,version,installation") }));
        for (Installation& installation : found)
            if (installation.source == Source::Flatpak)
                installation.version = apps.value(installation.package).first;
    }
}

bool isRunning(const Installation& installation, const Host& host)
{
    if (!installation)
        return false;
    if (installation.source == Source::Flatpak) {
        const QStringList apps = runQuietly(installation.program,
            { QStringLiteral("ps"), QStringLiteral("--columns=application") }).split(QLatin1Char('\n'));
        return apps.contains(installation.package);
    }

    const QString program = QFileInfo(installation.program).canonicalFilePath();
    if (program.isEmpty())
        return false;
    const QByteArray wanted = QFile::encodeName(program);
    const QByteArray given = QFile::encodeName(installation.program);
    const QStringList processes = QDir(host.proc).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString& process : processes) {
        if (!process.front().isDigit() || process.toLongLong() == ::getpid())
            continue;
        const QString base = host.proc + QLatin1Char('/') + process;
        if (QFile::symLinkTarget(base + QStringLiteral("/exe")) == program)
            return true;
        const auto fields = [&base](const char* name) {
            QFile file(base + QLatin1String(name));
            return file.open(QIODevice::ReadOnly) ? file.read(256 * 1024).split('\0') : QList<QByteArray>();
        };
        // A wrapper script runs as its interpreter with the script as an
        // argument. An AppImage runs from a mount and names itself in the
        // environment.
        const QList<QByteArray> arguments = fields("/cmdline").mid(0, 2);
        if (arguments.contains(wanted) || arguments.contains(given))
            return true;
        if (fields("/environ").contains("APPIMAGE=" + wanted))
            return true;
    }
    return false;
}

QString resolve(const Location& location, const Installation& installation, const Host& host)
{
    if (location.base == Location::Base::BesideGame || location.paths.isEmpty())
        return {};
    QString config = host.configHome, data = host.dataHome, home = host.home;
    bool configSet = host.configHomeSet;
    if (installation.source == Source::Flatpak) {
        const QString root = host.home + QStringLiteral("/.var/app/") + installation.package;
        home = root;
        config = root + QStringLiteral("/config");
        data = root + QStringLiteral("/data");
        configSet = true; // Flatpak always exports it
    }
    const bool useConfig = location.base == Location::Base::Config
        || (location.base == Location::Base::ConfigIfSet && configSet);
    // Emulators that fall back do so to ~/.local/share itself.
    const QString base = useConfig ? config
        : location.base == Location::Base::Home ? home
        : location.base == Location::Base::ConfigIfSet ? host.home + QStringLiteral("/.local/share") : data;
    for (const QString& path : location.paths) {
        const QString full = base + QLatin1Char('/') + path;
        if (QFileInfo::exists(full))
            return full;
    }
    return base + QLatin1Char('/') + location.paths.first();
}

QString readSetting(const QString& path, const QString& section, const QString& key)
{
    QFile file(path);
    if (!QFileInfo(file).isFile() || !file.open(QIODevice::ReadOnly))
        return {};
    const QStringList lines = QString::fromUtf8(file.read(4 * 1024 * 1024)).split(QLatin1Char('\n'));
    QString current;
    for (const QString& raw : lines) {
        const QString line = raw.trimmed();
        if (line.startsWith(QLatin1Char('[')) && line.endsWith(QLatin1Char(']'))) {
            current = line.mid(1, line.size() - 2).trimmed();
            continue;
        }
        const qsizetype equals = line.indexOf(QLatin1Char('='));
        if (current != section || equals < 0 || line.left(equals).trimmed() != key)
            continue;
        QString value = line.mid(equals + 1).trimmed();
        if (value.size() > 1 && (value.front() == QLatin1Char('"') || value.front() == QLatin1Char('\''))
            && value.back() == value.front()) {
            const bool escaped = value.front() == QLatin1Char('"');
            value = value.mid(1, value.size() - 2);
            if (escaped)
                value.replace(QLatin1String("\\\\"), QLatin1String("\\"));
        }
        return value;
    }
    return {};
}

bool acceptsFirmware(const Firmware& firmware, const QString& path)
{
    const QFileInfo file(path);
    if (!file.isFile() || !file.isReadable() || file.size() == 0)
        return false;
    if (firmware.check != Firmware::Check::FileOfSize)
        return true;
    return firmware.sizes.contains(file.size())
        || (firmware.maximumSize > 0 && file.size() >= firmware.minimumSize
            && file.size() <= firmware.maximumSize);
}

FirmwareState firmwareState(const Firmware& firmware, const Installation& installation, const Host& host)
{
    FirmwareState state;
    if (firmware.check == Firmware::Check::Setting) {
        state.path = readSetting(resolve(firmware.settings, installation, host), firmware.section, firmware.key);
        state.present = !state.path.isEmpty() && QFileInfo(state.path).isFile();
        return state;
    }

    state.path = resolve(firmware.location, installation, host);
    if (!firmware.key.isEmpty()) {
        const QString settings = resolve(firmware.settings, installation, host);
        const QString chosen = readSetting(settings, firmware.section, firmware.key);
        // Relative folders start at the emulator's own data folder, which
        // is the parent of the default one.
        if (!chosen.isEmpty())
            state.path = QDir::cleanPath(QFileInfo(state.path).absoluteDir().absoluteFilePath(chosen));
    }
    if (firmware.check == Firmware::Check::Exists) {
        state.present = hasContents(state.path);
        return state;
    }
    QDirIterator files(state.path, QDir::Files | QDir::Readable);
    while (files.hasNext() && !state.present)
        state.present = acceptsFirmware(firmware, files.next());
    return state;
}

} // namespace Emulators
