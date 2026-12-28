#include "Payload.h"

#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace Emulators::Payload {
namespace {

const QString receiptName = QStringLiteral(".retro.json");

QString previous(const QString& store, const QString& id)
{
    return root(store, id) + QStringLiteral("/previous");
}

QStringList filesUnder(const QString& directory)
{
    QStringList files;
    const QDir base(directory);
    QDirIterator iterator(directory, QDir::Files | QDir::System | QDir::Hidden, QDirIterator::Subdirectories);
    while (iterator.hasNext())
        files.append(base.relativeFilePath(iterator.next()));
    files.removeAll(receiptName);
    files.sort();
    return files;
}

bool safeRelative(const QString& path)
{
    return !path.isEmpty() && !QDir::isAbsolutePath(path) && path == QDir::cleanPath(path)
        && path != QLatin1String("..") && !path.startsWith(QLatin1String("../"));
}

QJsonObject readObject(const QString& directory)
{
    QFile file(directory + QLatin1Char('/') + receiptName);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(file.read(4 * 1024 * 1024)).object();
}

QStringList listed(const QString& directory)
{
    QStringList files;
    for (const QJsonValue& value : readObject(directory).value("files").toArray())
        if (safeRelative(value.toString()))
            files.append(value.toString());
    return files;
}

void removeEmptyFolders(const QString& directory)
{
    const QStringList children = QDir(directory).entryList(QDir::Dirs | QDir::Hidden | QDir::NoSymLinks
                                                           | QDir::NoDotAndDotDot);
    for (const QString& child : children)
        removeEmptyFolders(directory + QLatin1Char('/') + child);
    QDir().rmdir(directory); // refuses while anything is left
}

// Delete the files a receipt lists, and nothing else.
bool removeListed(const QString& directory)
{
    bool removed = true;
    for (const QString& file : listed(directory)) {
        const QString path = directory + QLatin1Char('/') + file;
        if (QFileInfo::exists(path) || QFileInfo(path).isSymLink())
            removed = QFile::remove(path) && removed;
    }
    if (removed)
        QFile::remove(directory + QLatin1Char('/') + receiptName);
    removeEmptyFolders(directory);
    return removed;
}

// Move files Retro did not install from the old version to the new one.
// A file the new version also ships stays where it was.
bool carryOver(const QString& from, const QString& to)
{
    const QStringList own = listed(from);
    bool complete = true;
    for (const QString& file : filesUnder(from)) {
        if (own.contains(file))
            continue;
        const QString target = to + QLatin1Char('/') + file;
        if (QFileInfo::exists(target) || !QDir().mkpath(QFileInfo(target).absolutePath())
            || !QFile::rename(from + QLatin1Char('/') + file, target))
            complete = false;
    }
    return complete;
}

} // namespace

QString root(const QString& store, const QString& id) { return store + QLatin1Char('/') + id; }
QString app(const QString& store, const QString& id) { return root(store, id) + QStringLiteral("/app"); }

Receipt read(const QString& store, const QString& id)
{
    Receipt receipt;
    const QString directory = app(store, id);
    const QJsonObject object = readObject(directory);
    const QString executable = object.value("program").toString();
    if (!safeRelative(executable))
        return receipt;
    const QFileInfo program(directory + QLatin1Char('/') + executable);
    if (!program.isFile() || !program.isExecutable())
        return receipt;
    receipt.program = program.absoluteFilePath();
    receipt.version = object.value("version").toString();
    receipt.published = object.value("published").toString();
    receipt.asset = object.value("asset").toString();
    receipt.sha256 = object.value("sha256").toString();
    receipt.files = listed(directory);
    receipt.untouched = program.size() == qint64(object.value("size").toDouble())
        && program.lastModified().toMSecsSinceEpoch() == qint64(object.value("modified").toDouble());
    return receipt;
}

bool commit(const QString& store, const QString& id, const QString& staged,
            const QString& executable, Receipt receipt, QString& error)
{
    const QFileInfo program(staged + QLatin1Char('/') + executable);
    if (!safeRelative(executable) || !program.isFile() || program.isSymLink()) {
        error = QStringLiteral("The download does not contain the emulator.");
        return false;
    }
    if (!QFile::setPermissions(program.filePath(), program.permissions() | QFileDevice::ExeOwner
                               | QFileDevice::ExeUser | QFileDevice::ExeGroup | QFileDevice::ExeOther)) {
        error = QStringLiteral("Could not make the emulator executable.");
        return false;
    }

    const QFileInfo installed(program.filePath());
    const QJsonObject object{
        { "version", receipt.version }, { "published", receipt.published },
        { "asset", receipt.asset }, { "sha256", receipt.sha256 }, { "program", executable },
        { "size", double(installed.size()) },
        { "modified", double(installed.lastModified().toMSecsSinceEpoch()) },
        { "files", QJsonArray::fromStringList(filesUnder(staged)) }
    };
    QSaveFile file(staged + QLatin1Char('/') + receiptName);
    const QByteArray bytes = QJsonDocument(object).toJson();
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        error = QStringLiteral("Could not write to %1.").arg(store);
        return false;
    }

    recover(store, id);
    const QString current = app(store, id), old = previous(store, id);
    const bool replacing = QFileInfo::exists(current);
    if (replacing && (QFileInfo::exists(old) || !QDir().rename(current, old))) {
        error = QStringLiteral("Could not set the installed version aside in %1.").arg(root(store, id));
        return false;
    }
    if (!QDir().rename(staged, current)) {
        if (replacing)
            QDir().rename(old, current);
        error = QStringLiteral("Could not move the new version into %1.").arg(root(store, id));
        return false;
    }
    if (replacing && carryOver(old, current))
        removeListed(old);
    return true;
}

bool remove(const QString& store, const QString& id, QStringList& kept, QString& error)
{
    recover(store, id);
    const QString directory = app(store, id);
    if (!removeListed(directory)) {
        error = QStringLiteral("Some files in %1 could not be removed.").arg(directory);
        return false;
    }
    kept = QFileInfo::exists(directory) ? filesUnder(directory) : QStringList();
    QDir().rmdir(root(store, id));
    return true;
}

void recover(const QString& store, const QString& id)
{
    const QString current = app(store, id), old = previous(store, id);
    if (QFileInfo::exists(old)) {
        if (!QFileInfo::exists(current))
            QDir().rename(old, current);
        else if (carryOver(old, current))
            removeListed(old);
    }
}

QString lockPath(const QString& store) { return store + QStringLiteral("/.lock"); }

void clearDownloads(const QString& store, const QString& id)
{
    const QDir base(root(store, id));
    const QStringList stale = base.entryList({ QStringLiteral("download-*") }, QDir::Dirs | QDir::NoSymLinks);
    for (const QString& directory : stale)
        QDir(base.filePath(directory)).removeRecursively();
}

} // namespace Emulators::Payload
