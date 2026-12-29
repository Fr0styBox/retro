#pragma once
#include <QString>
#include <QStringList>

// Emulators Retro downloaded itself, one folder each:
//
//   <store>/<id>/app/                 the emulator
//   <store>/<id>/app/.retro.json      what was installed, and which files
//   <store>/<id>/previous/            only while an update is being applied
//
// Files the receipt does not list were not put there by Retro. An
// emulator in portable mode keeps saves beside itself, so those files
// are carried across updates and left behind by an uninstall.
namespace Emulators::Payload {

struct Receipt {
    QString version;
    QString published;
    QString asset;
    QString sha256;
    QString program;        // absolute path
    QStringList files;      // relative to app/
    bool untouched = false; // the executable is still the installed one

    bool valid() const { return !program.isEmpty(); }
};

QString root(const QString& store, const QString& id);
QString app(const QString& store, const QString& id);

Receipt read(const QString& store, const QString& id);

// Replace app/ with a prepared folder. "executable" is relative to it.
// On failure the previous version is put back and error says why.
bool commit(const QString& store, const QString& id, const QString& staged,
            const QString& executable, Receipt receipt, QString& error);

// Remove what Retro installed. "kept" lists files it did not.
bool remove(const QString& store, const QString& id, QStringList& kept, QString& error);

// Finish or undo an update that was interrupted.
void recover(const QString& store, const QString& id);

// Every change to the store happens under this lock, so two Retro
// windows cannot work on the same emulator.
QString lockPath(const QString& store);

// Delete unfinished downloads. Only call it while holding the lock.
void clearDownloads(const QString& store, const QString& id);

} // namespace Emulators::Payload
