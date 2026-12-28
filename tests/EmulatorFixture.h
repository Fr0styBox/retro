#pragma once
#include "emulators/Manager.h"

#include <QBuffer>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTemporaryDir>
#include <QTimer>
#include <QtEndian>

// A pretend computer: an empty home, package managers that are shell
// scripts, and a network that only knows what a test puts on it. Nothing
// here touches the machine the tests run on.
namespace Fixture {

inline bool write(const QString& path, const QByteArray& data, bool executable = false)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size())
        return false;
    return !executable || file.setPermissions(file.permissions() | QFileDevice::ExeOwner | QFileDevice::ExeUser);
}

inline QByteArray read(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

// The parts of a PlayStation package Retro reads.
inline QByteArray pkg(int type, const QByteArray& contentId, int licence)
{
    QByteArray data(0x100, '\0');
    data.replace(0, 4, "\x7FPKG");
    data[7] = char(type);
    data[11] = char(0x80);  // where the list starts
    data[15] = 2;           // how many values it has
    data.replace(0x30, contentId.size(), contentId);
    data[0x83] = 2;         // a value to skip, 4 bytes long
    data[0x87] = 4;
    data[0x8F] = 1;         // the licence, 4 bytes long
    data[0x93] = 4;
    data[0x97] = char(licence);
    return data;
}

// A CIA file up to the end of its first content record.
inline QByteArray cia(quint64 title, quint32 program, bool encrypted)
{
    QByteArray data(0x2040, '\0');
    qToLittleEndian<quint32>(0x2020, data.data());
    qToLittleEndian<quint32>(0x10, data.data() + 8);   // certificates, padded to 0x40
    qToLittleEndian<quint32>(0x40, data.data() + 12);  // ticket
    data.append(QByteArray(0x80, '\0'));
    QByteArray metadata(0xB34, '\0');
    qToBigEndian<quint32>(0x10004, metadata.data());
    qToBigEndian<quint64>(title, metadata.data() + 0x18C);
    qToBigEndian<quint32>(program, metadata.data() + 0xB04);
    qToBigEndian<quint16>(encrypted ? 1 : 0, metadata.data() + 0xB0A);
    return data + metadata;
}

class Reply : public QNetworkReply {
public:
    Reply(const QNetworkRequest& request, const QByteArray& body, int status, bool stall, QObject* parent)
        : QNetworkReply(parent)
    {
        setRequest(request);
        setUrl(request.url());
        setAttribute(QNetworkRequest::HttpStatusCodeAttribute, status);
        if (status >= 400)
            setError(QNetworkReply::ContentNotFoundError, QStringLiteral("fixture"));
        m_buffer.setData(body);
        m_buffer.open(QIODevice::ReadOnly);
        open(QIODevice::ReadOnly);
        QTimer::singleShot(stall ? 300 : 0, this, [this]() {
            if (!isFinished())
                emit readyRead();
        });
        if (!stall)
            QTimer::singleShot(0, this, [this]() { finish(); });
    }
    void abort() override
    {
        if (isFinished())
            return;
        setError(QNetworkReply::OperationCanceledError, QStringLiteral("cancelled"));
        finish();
    }
    qint64 bytesAvailable() const override { return m_buffer.bytesAvailable() + QNetworkReply::bytesAvailable(); }

protected:
    qint64 readData(char* data, qint64 size) override { return m_buffer.read(data, size); }

private:
    void finish()
    {
        if (isFinished())
            return;
        setFinished(true);
        emit finished();
    }
    QBuffer m_buffer;
};

class Network : public QNetworkAccessManager {
public:
    struct Answer { QByteArray body; int status = 200; bool stall = false; };
    QHash<QString, Answer> answers; // by URL without its query
    QList<QUrl> requests;

    // Publish an official release of one file.
    void release(const QString& repository, const QString& tag, const QString& published,
                 const QString& asset, const QByteArray& body, const QByteArray& digestOf = {})
    {
        const QString url = QStringLiteral("https://github.com/%1/releases/download/%2/%3").arg(repository, tag, asset);
        const QByteArray digest = QCryptographicHash::hash(digestOf.isEmpty() ? body : digestOf,
                                                           QCryptographicHash::Sha256).toHex();
        answers[url] = { body };
        answers[QStringLiteral("https://api.github.com/repos/%1/releases/latest").arg(repository)] = {
            QJsonDocument(QJsonObject{
                { "tag_name", tag }, { "name", tag }, { "published_at", published },
                { "assets", QJsonArray{ QJsonObject{
                    { "name", asset }, { "size", body.size() }, { "browser_download_url", url },
                    { "digest", QString::fromLatin1("sha256:" + digest) } } } } }).toJson() };
    }

protected:
    QNetworkReply* createRequest(Operation, const QNetworkRequest& request, QIODevice*) override
    {
        requests.append(request.url());
        const Answer answer = answers.value(request.url().toString(QUrl::RemoveQuery), { {}, 404 });
        return new Reply(request, answer.body, answer.status, answer.stall, this);
    }
};

class Machine {
public:
    explicit Machine(const QString& distro = QStringLiteral("arch"))
    {
        host.os = QStringLiteral("linux");
        host.distro = distro;
        host.arch = QStringLiteral("x86_64");
        host.home = path("home");
        host.configHome = path("home/.config");
        host.dataHome = path("home/.local/share");
        host.store = path("home/.local/share/retro/retro/emulators");
        host.path = { path("bin") };
        host.dataDirs = { path("home/.local/share") };
        host.flatpakRoots = { path("home/.local/share/flatpak"), path("system-flatpak") };
        host.proc = path("proc");
        for (const char* folder : { "bin", "home", "proc" })
            QDir().mkpath(path(folder));
    }
    QString path(const char* relative) const { return m_folder.filePath(QString::fromUtf8(relative)); }
    QByteArray log() const { return read(path("log")); }

    bool program(const QString& name, const QByteArray& script = "exit 0\n")
    {
        return write(m_folder.filePath("bin/" + name), "#!/bin/sh\n" + script, true);
    }
    // Pacman and pkexec that install empty programs into bin/. A file
    // called "fail" makes the next transaction fail.
    bool addPacman()
    {
        const QByteArray root = QFile::encodeName(m_folder.path());
        return program("pkexec", "echo \"pkexec $*\" >> " + root + "/log\nexec \"$@\"\n")
            && program("pacman", "root=" + root + R"(
echo "pacman $*" >> $root/log
action=$1; shift
case $action in
-Qo) for f in "$@"; do case $f in /*) echo "$f is owned by ${f##*/} 1.0-1";; esac; done ;;
-Qmq) cat $root/foreign 2>/dev/null ;;
-S|-Rs)
    if [ -e $root/fail ]; then echo "error: target not found: thing"; exit 1; fi
    for p in "$@"; do case $p in
        -*) ;;
        *) if [ $action = -S ]; then printf '#!/bin/sh\n' > $root/bin/$p; chmod +x $root/bin/$p; else rm $root/bin/$p; fi ;;
    esac; done ;;
esac
exit 0
)");
    }

    Emulators::Host host;

private:
    QTemporaryDir m_folder;
};

} // namespace Fixture
