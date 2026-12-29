#include "Package.h"

#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QtEndian>

namespace Emulators {
namespace {

template <typename T> T big(const QByteArray& data, qsizetype at)
{
    return at >= 0 && at + qsizetype(sizeof(T)) <= data.size() ? qFromBigEndian<T>(data.constData() + at) : T(0);
}

template <typename T> T little(const QByteArray& data, qsizetype at)
{
    return at >= 0 && at + qsizetype(sizeof(T)) <= data.size() ? qFromLittleEndian<T>(data.constData() + at) : T(0);
}

QByteArray readAt(QFile& file, qint64 offset, qint64 size)
{
    return file.seek(offset) ? file.read(size) : QByteArray();
}

Package readPkg(QFile& file)
{
    Package package;
    const QByteArray header = readAt(file, 0, 0x80);
    const quint16 type = big<quint16>(header, 6);
    // "EP0102-NPEB00037_00-INTIRM9P00000000"
    static const QRegularExpression pattern(
        QStringLiteral("\\A[A-Z]{2}[0-9]{4}-([A-Z]{4}[0-9]{5})_[0-9]{2}-[A-Z0-9]{16}\\z"));
    const QString id = QString::fromLatin1(header.mid(0x30, 36));
    const auto match = pattern.match(id);
    if (!header.startsWith("\x7FPKG") || (type != 1 && type != 2) || !match.hasMatch())
        return package;
    package.format = type == 1 ? Package::Format::Ps3 : Package::Format::Vita;
    package.contentId = id;
    package.title = match.captured(1);

    // A list of numbered values. The first says which kind of licence it
    // takes: 1 and 2 are bought games, 3 is free.
    const QByteArray list = readAt(file, big<quint32>(header, 8), 0x1000);
    qsizetype at = 0;
    for (quint32 i = 0; i < qMin<quint32>(big<quint32>(header, 12), 64); ++i) {
        const quint32 size = big<quint32>(list, at + 4);
        if (big<quint32>(list, at) == 1) {
            const quint32 kind = big<quint32>(list, at + 8);
            package.licensed = kind == 1 || kind == 2;
            break;
        }
        if (size > 0x1000)
            break;
        at += 8 + size;
    }
    return package;
}

Package readCia(QFile& file)
{
    const auto aligned = [](qint64 size) { return (size + 63) & ~qint64(63); };
    const QByteArray header = readAt(file, 0, 0x20);
    if (little<quint32>(header, 0) != 0x2020)
        return {};
    const qint64 offset = aligned(0x2020) + aligned(little<quint32>(header, 8))
        + aligned(little<quint32>(header, 12));
    // The title metadata: a signature, a fixed header, 64 records and
    // then one record for each content. The first content is the game.
    const QByteArray metadata = readAt(file, offset, 0xB34);
    if (big<quint32>(metadata, 0) != 0x10004 || metadata.size() < 0xB34)
        return {};
    Package package;
    package.format = Package::Format::Ctr;
    package.title = QStringLiteral("%1").arg(big<quint64>(metadata, 0x18C), 16, 16, QLatin1Char('0'));
    package.program = big<quint32>(metadata, 0xB04);
    package.encrypted = big<quint16>(metadata, 0xB0A) & 1;
    return package;
}

} // namespace

Package readPackage(const QString& path)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    QFile file(path);
    if ((suffix != QLatin1String("pkg") && suffix != QLatin1String("cia")) || !file.open(QIODevice::ReadOnly))
        return {};
    return suffix == QLatin1String("pkg") ? readPkg(file) : readCia(file);
}

QString installedProgram(const Package& package, const Definition& emulator,
                         const Installation& installation, const Host& host)
{
    if (!package || !installation || emulator.titles.paths.isEmpty())
        return {};
    const QString root = resolve(emulator.titles, installation, host);
    QString path;
    switch (package.format) {
    case Package::Format::Ps3:
        path = root + QLatin1Char('/') + package.title + QStringLiteral("/USRDIR/EBOOT.BIN");
        break;
    case Package::Format::Vita:
        path = root + QLatin1Char('/') + package.title + QStringLiteral("/eboot.bin");
        break;
    case Package::Format::Ctr:
        path = root + QStringLiteral("/%1/%2/content/%3.app")
                          .arg(package.title.left(8), package.title.mid(8))
                          .arg(package.program, 8, 16, QLatin1Char('0'));
        break;
    case Package::Format::None:
        return {};
    }
    return QFileInfo(path).isFile() ? path : QString();
}

bool missingLicence(const Package& package, const Installation& installation, const Host& host)
{
    if (package.format != Package::Format::Ps3 || !package.licensed)
        return false;
    const QString folder = resolve({ Location::Base::Config, { QStringLiteral("rpcs3/dev_hdd0/home") } },
                                   installation, host);
    QDirIterator licences(folder, { package.contentId + QStringLiteral(".rap"), package.contentId + QStringLiteral(".edat") },
                          QDir::Files, QDirIterator::Subdirectories);
    return !licences.hasNext();
}

} // namespace Emulators
