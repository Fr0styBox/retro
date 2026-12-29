#pragma once
#include "Registry.h"

#include <QObject>

class QNetworkAccessManager;
class QNetworkReply;

namespace Emulators {

struct Latest {
    Source source = Source::None;
    QString version;
    QString published;      // Upstream only
};

// Asks each source for its newest version. Only package names leave the
// machine, never what is installed or in the library.
class ReleaseFeed : public QObject {
    Q_OBJECT
public:
    struct Query {
        QString id;
        Source source = Source::None;
        QString package;
        Release release;
    };

    explicit ReleaseFeed(QNetworkAccessManager* network, QObject* parent = nullptr);

    bool busy() const { return m_pending > 0; }
    void check(const QList<Query>& queries);

signals:
    void found(const QString& id, const Emulators::Latest& latest);
    // error is the first problem, or empty when every source answered.
    void finished(const QString& error);

private:
    template<typename Read> void get(const QUrl& url, Read read);

    QNetworkAccessManager* m_network;
    int m_pending = 0;
    QString m_error;
};

QString parseArchVersion(const QByteArray& json);
QHash<QString, QString> parseAurVersions(const QByteArray& json);
QString parseFlathubVersion(const QByteArray& json);

} // namespace Emulators
