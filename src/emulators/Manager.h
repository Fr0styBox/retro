#pragma once
#include "Installation.h"
#include "Jobs.h"
#include "ProcessSession.h"
#include "ReleaseFeed.h"

#include <QDateTime>
#include <QObject>
#include <QSet>
#include <QVariantList>
#include <QVariantMap>
#include <deque>

class QNetworkAccessManager;

namespace Emulators {

class Manager;

// One emulator as the interface sees it.
class Emulator : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString id READ id CONSTANT)
    Q_PROPERTY(QString name READ name CONSTANT)
    Q_PROPERTY(QString consoles READ consoles CONSTANT)
    Q_PROPERTY(QString website READ website CONSTANT)
    Q_PROPERTY(QString limitations READ limitations CONSTANT)
    Q_PROPERTY(QString evidence READ evidence CONSTANT)
    Q_PROPERTY(QString icon READ icon NOTIFY changed)
    // unsupported, missing, queued, downloading, installing, failed,
    // updateAvailable or installed.
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(QString statusText READ statusText NOTIFY changed)
    Q_PROPERTY(QString detail READ detail NOTIFY changed)
    Q_PROPERTY(bool installed READ installed NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(bool required READ required NOTIFY changed)
    Q_PROPERTY(QString installedVersion READ installedVersion NOTIFY changed)
    Q_PROPERTY(QString latestVersion READ latestVersion NOTIFY changed)
    Q_PROPERTY(QString source READ source NOTIFY changed)
    // 0 to 1, or -1 while nothing can say how far along it is.
    Q_PROPERTY(double progress READ progress NOTIFY changed)
    Q_PROPERTY(bool canCancel READ canCancel NOTIFY changed)
    Q_PROPERTY(bool canUninstall READ canUninstall NOTIFY changed)
    Q_PROPERTY(QVariantList sources READ sources CONSTANT)
    Q_PROPERTY(QVariantList firmware READ firmware NOTIFY changed)
    Q_PROPERTY(QString firmwareStatus READ firmwareStatus NOTIFY changed)
    Q_PROPERTY(bool firmwareMissing READ firmwareMissing NOTIFY changed)
    Q_PROPERTY(bool installsPackages READ installsPackages CONSTANT)
    Q_PROPERTY(QVariantList folders READ folders NOTIFY changed)

public:
    enum class State { Idle, Queued, Downloading, Installing };
    enum class Action { None, Install, Update, Uninstall };

    Emulator(const Definition& definition, const Host& host, QObject* parent);

    const Definition& definition() const { return m_definition; }
    const Installation& installation() const { return m_installation; }

    QString id() const { return m_definition.id; }
    QString name() const { return m_definition.name; }
    QString consoles() const;
    QString website() const { return m_definition.website; }
    QString limitations() const { return m_definition.limitations; }
    QString evidence() const;
    QString icon() const { return m_icon; }
    QString status() const;
    QString statusText() const;
    QString detail() const;
    bool installed() const { return bool(m_installation); }
    // Takes a game installer as an argument, rather than in its own menu.
    bool installsPackages() const { return !m_definition.installPackage.isEmpty(); }
    bool busy() const { return m_state != State::Idle; }
    bool required() const { return m_required; }
    bool updateAvailable() const;
    QString installedVersion() const;
    QString latestVersion() const { return m_latest.version; }
    QString source() const { return sourceLabel(m_installation.source); }
    double progress() const;
    bool canCancel() const;
    bool canUninstall() const;
    QVariantList sources() const;
    QVariantList firmware() const { return m_firmware; }
    QString firmwareStatus() const;
    bool firmwareMissing() const;
    QVariantList folders() const;

    // The first source that works here, or None with the reason.
    Source preferredSource(QString* why = nullptr) const;

signals:
    void changed();

private:
    friend class Manager;
    void setInstallation(const Installation& installation);

    const Definition& m_definition;
    const Host& m_host;
    Installation m_installation;
    Latest m_latest;
    QVariantList m_firmware;
    QString m_icon;
    QString m_error;
    State m_state = State::Idle;
    Action m_action = Action::None;
    Source m_actionSource = Source::None;
    qint64 m_received = 0, m_total = 0, m_speed = 0;
    bool m_cancellable = false;
    bool m_required = false;
};

// Installs, updates and removes emulators, one change at a time. This is
// the only part of emulator management the interface talks to.
class Manager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QList<QObject*> items READ items CONSTANT)
    Q_PROPERTY(int installedCount READ installedCount NOTIFY changed)
    Q_PROPERTY(int updateCount READ updateCount NOTIFY changed)
    Q_PROPERTY(int requiredMissingCount READ requiredMissingCount NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(bool checking READ checking NOTIFY changed)
    Q_PROPERTY(QDateTime checkedAt READ checkedAt NOTIFY changed)
    Q_PROPERTY(bool autoCheck READ autoCheck WRITE setAutoCheck NOTIFY settingsChanged)
    Q_PROPERTY(bool fullscreen READ fullscreen WRITE setFullscreen NOTIFY settingsChanged)

public:
    Manager(const Host& host, const QString& settingsPath, QObject* parent = nullptr,
            QNetworkAccessManager* network = nullptr);
    ~Manager() override;

    const Host& host() const { return m_host; }
    QList<QObject*> items() const;
    int installedCount() const;
    int updateCount() const;
    int requiredMissingCount() const;
    bool busy() const { return m_job != nullptr || !m_queue.empty(); }
    bool checking() const { return m_feed->busy(); }
    QDateTime checkedAt() const { return m_checkedAt; }
    bool autoCheck() const { return m_autoCheck; }
    void setAutoCheck(bool on);
    bool fullscreen() const { return m_fullscreen; }
    void setFullscreen(bool on);

    // Which emulators the library needs.
    void setRequired(const QSet<QString>& ids);
    // Detect, and check for updates when that is due and allowed.
    void begin();

    Q_INVOKABLE QObject* find(const QString& id) const;
    Emulator* emulator(const QString& id) const;

    // Look again at what is installed.
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void checkForUpdates();

    // What an action would do, to show before doing it: title, body,
    // button (empty when it cannot be done), confirm (whether the
    // person has to agree first) and the affected ids.
    // Actions: install, update, uninstall, missing, required, updates.
    Q_INVOKABLE QVariantMap plan(const QString& action, const QString& id = {}, const QString& source = {}) const;
    // Do what plan() described.
    Q_INVOKABLE void run(const QVariantMap& plan);

    Q_INVOKABLE void retry(const QString& id);
    Q_INVOKABLE void cancel(const QString& id);
    Q_INVOKABLE void open(const QString& id);
    Q_INVOKABLE void openWebsite(const QString& id) const;
    Q_INVOKABLE void openFolder(const QString& id, int index);
    Q_INVOKABLE bool importFirmware(const QString& id, int index, const QUrl& file);
    // Hand the emulator a game it has to install before playing it.
    Q_INVOKABLE bool installPackage(const QString& id, const QString& file);

signals:
    void changed();
    void settingsChanged();
    void notice(const QString& text);
    // An install or update asked for by the person is over.
    void settled(const QString& id, bool ok);

private:
    struct Change {
        Emulator::Action action = Emulator::Action::None;
        Source source = Source::None;
        QList<Emulator*> emulators;
    };

    GameSession* continueIn(Emulator* emulator, const Command& command, const QString& file);
    void enqueue(Emulator* emulator, Emulator::Action action, Source source);
    void startNext();
    void settle(const Change& change, Job::Outcome outcome, const QString& message);
    void locateAll();
    void startCheck(bool installedOnly);
    void load();
    void save();

    Host m_host;
    QString m_settingsPath;
    QNetworkAccessManager* m_network;
    ReleaseFeed* m_feed;
    QList<Emulator*> m_items;
    std::deque<Change> m_queue;
    Job* m_job = nullptr;
    QDateTime m_checkedAt;
    quint64 m_generation = 0;
    bool m_autoCheck = true;
    bool m_fullscreen = true;
    bool m_askedToCheck = false;
    bool m_checkAfterRefresh = false;
};

} // namespace Emulators
