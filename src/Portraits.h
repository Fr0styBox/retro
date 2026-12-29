#pragma once

#include <QHash>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <functional>

class Covers;
class Game;
class Library;
class QNetworkAccessManager;
class QNetworkReply;

// Fetches 2:3 covers from SteamGridDB, with the person's own key, for games
// whose artwork is another shape. One game at a time, each at most once:
// what was found is kept beside the custom covers, and what was not is
// remembered and left alone for a while.
class Portraits : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool hasKey READ hasKey NOTIFY keyChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(double progress READ progress NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)

public:
    Portraits(const QString& configDir, Covers* covers, Library* library, QObject* parent = nullptr,
              QNetworkAccessManager* network = nullptr);

    bool hasKey() const { return !m_key.isEmpty(); }
    bool busy() const { return m_busy; }
    double progress() const;
    QString status() const { return m_status; }

    // Saved for next time, readable only by this user. Empty forgets it.
    Q_INVOKABLE bool setKey(const QString& key);
    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();
    // Called once the interface is up. From then on, new games are looked
    // for whenever the library is refreshed.
    void begin();

    // How titles are compared: only certain matches are used.
    static QString comparable(const QString& title);

signals:
    void keyChanged();
    void changed();

private:
    void next();
    void search(Game* game);
    void findCover(const QString& id, qint64 match);
    void download(const QString& id, const QUrl& url);
    void missed(const QString& id);
    void step(int delay);
    void finish(const QString& status);
    QNetworkReply* get(const QUrl& url, qint64 maxBytes, bool authenticated,
                       std::function<void(const QByteArray&)> done);

    QString m_keyPath;
    QString m_missesPath;
    Covers* m_covers;
    Library* m_library;
    QNetworkAccessManager* m_network;
    QNetworkReply* m_reply = nullptr;
    QTimer m_timer;
    QByteArray m_key;
    QStringList m_queue;
    QHash<QString, qint64> m_misses;    // when each was last looked for
    qsizetype m_position = 0;
    int m_found = 0;
    int m_notFound = 0;
    int m_failures = 0;
    bool m_busy = false;
    bool m_begun = false;
    QString m_status;
};
