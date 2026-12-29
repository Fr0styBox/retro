#pragma once

#include <QFile>
#include <QFileInfo>
#include <QSize>

namespace Artwork {

inline constexpr qint64 maxInputBytes = 32 * 1024 * 1024;

// External artwork must select a raster decoder. Check both the
// suffix used by Qt Quick and the file signature before handing it a URL.
inline bool isRasterFile(const QFileInfo& info)
{
    if (!info.isFile() || info.size() <= 0 || info.size() > maxInputBytes)
        return false;

    QFile file(info.filePath());
    if (!file.open(QIODevice::ReadOnly))
        return false;

    const QByteArray header = file.read(16);
    const QString suffix = info.suffix().toLower();
    if (suffix == QLatin1String("png"))
        return header.startsWith(QByteArray::fromHex("89504e470d0a1a0a"));
    if (suffix == QLatin1String("jpg") || suffix == QLatin1String("jpeg"))
        return header.startsWith(QByteArray::fromHex("ffd8ff"));
    if (suffix == QLatin1String("webp"))
        return header.startsWith("RIFF") && header.mid(8, 4) == "WEBP";
    if (suffix == QLatin1String("gif"))
        return header.startsWith("GIF87a") || header.startsWith("GIF89a");
    if (suffix == QLatin1String("bmp"))
        return header.startsWith("BM");
    if (suffix == QLatin1String("avif"))
        return header.mid(4, 8) == "ftypavif" || header.mid(4, 8) == "ftypavis";
    return false;
}

// Some scrapers saved JPEG scans under a .png name. Such a file is only
// ever given to the JPEG decoder by name, never to one Qt picks.
inline bool isMisnamedJpeg(const QFileInfo& info)
{
    QFile file(info.filePath());
    return info.isFile() && info.size() <= maxInputBytes
        && info.suffix().compare(QLatin1String("png"), Qt::CaseInsensitive) == 0
        && file.open(QIODevice::ReadOnly) && file.read(3) == QByteArray::fromHex("ffd8ff");
}

// Covers are shown at 2:3. Art close to that is trimmed to it; anything
// else would lose too much and is placed on the cover whole.
inline constexpr double posterRatio = 2.0 / 3.0;

inline bool fitsPoster(const QSize& size)
{
    if (size.isEmpty())
        return false;
    const double ratio = double(size.width()) / size.height();
    return ratio >= posterRatio * 0.85 && ratio <= posterRatio / 0.85;
}

} // namespace Artwork
