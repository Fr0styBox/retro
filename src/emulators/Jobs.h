#pragma once
#include "Installation.h"
#include "ProcessSession.h"
#include "Registry.h"

#include <QByteArray>
#include <QCryptographicHash>
#include <QElapsedTimer>
#include <QFile>
#include <QLockFile>
#include <QObject>
#include <QProcess>
#include <QTemporaryFile>
#include <QUrl>
#include <memory>

class QNetworkAccessManager;
class QNetworkReply;

namespace Emulators {

// One change to the machine: installing, updating or removing. A job
// reports exactly one finished().
class Job : public QObject {
    Q_OBJECT
public:
    enum class Outcome { Done, Failed, Cancelled };

    using QObject::QObject;
    virtual void start() = 0;
    // Refused while stopping could leave the system half changed.
    virtual bool canCancel() const = 0;
    virtual void cancel() = 0;

signals:
    // total is 0 when the size is unknown; speed is bytes per second.
    void downloading(qint64 received, qint64 total, qint64 speed);
    void installing();
    void finished(Emulators::Job::Outcome outcome, const QString& message);
};

// Runs package-manager commands one after another.
class CommandJob : public Job {
    Q_OBJECT
public:
    CommandJob(QList<Command> commands, bool cancellable, QObject* parent = nullptr);
    ~CommandJob() override;

    void start() override;
    bool canCancel() const override { return m_cancellable; }
    void cancel() override;

private:
    void next();
    void finish(Outcome outcome, const QString& message = {});

    QList<Command> m_commands;
    QString m_program;
    QTemporaryFile m_output;
    QProcess m_process;
    bool m_cancellable;
    bool m_cancelled = false;
    bool m_finished = false;
};

// What went wrong, for someone who did not run the command themselves.
QString explainFailure(const QString& program, int code, const QByteArray& output);

struct ReleaseInfo {
    QString version;
    QString published;
    QString asset;
    QUrl url;
    qint64 size = 0;
    QByteArray sha256;      // hex
    QString error;          // set when the release cannot be used
};
QUrl releaseUrl(const Release& release);
ReleaseInfo parseRelease(const QByteArray& json, const Release& release);
// A sentence for a failed request.
QString explainReply(QNetworkReply* reply);

// Downloads an official release, checks it and puts it in Retro's store.
class DownloadJob : public Job {
    Q_OBJECT
public:
    DownloadJob(const QString& id, const Release& release, const Host& host,
                QNetworkAccessManager* network, QObject* parent = nullptr);
    ~DownloadJob() override;

    void start() override;
    bool canCancel() const override { return !m_committing; }
    void cancel() override;

private:
    void download(const ReleaseInfo& info);
    void receive();
    void verify();
    void unpack();
    void commit();
    void finish(Outcome outcome, const QString& message = {});

    QString m_id;
    Release m_release;
    Host m_host;
    QNetworkAccessManager* m_network;
    QNetworkReply* m_reply = nullptr;
    std::unique_ptr<QLockFile> m_lock;
    ReleaseInfo m_info;
    QString m_folder;       // everything unfinished lives here
    QFile m_file;
    QCryptographicHash m_hash{ QCryptographicHash::Sha256 };
    QProcess m_unpacker;
    QElapsedTimer m_clock;
    qint64 m_received = 0, m_measured = 0;
    double m_speed = 0;
    bool m_committing = false;
    bool m_finished = false;
};

// Removes an emulator from Retro's store.
class RemoveJob : public Job {
    Q_OBJECT
public:
    RemoveJob(const QString& id, const Host& host, QObject* parent = nullptr);
    void start() override;
    bool canCancel() const override { return false; }
    void cancel() override {}

private:
    QString m_id;
    Host m_host;
};

// The job for a change, or null when this source cannot make it.
// Pacman takes every package at once, so it asks for permission once.
Job* createInstallJob(const QList<const Definition*>& emulators, Source source, const Host& host,
                      QNetworkAccessManager* network, QObject* parent);
Job* createUpdateJob(const Definition& emulator, const Installation& installation, const Host& host,
                     QNetworkAccessManager* network, QObject* parent);
Job* createRemoveJob(const Definition& emulator, const Installation& installation, const Host& host,
                     QObject* parent);

// The commands behind them, for the sources that have commands.
QList<Command> installCommands(const QStringList& packages, Source source, const Host& host);
QList<Command> updateCommands(const Installation& installation, const Host& host);
QList<Command> removeCommands(const Installation& installation, const Host& host);

} // namespace Emulators
