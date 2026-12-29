#include "Portraits.h"
#include "Covers.h"
#include "Game.h"
#include "Library.h"
#include "StateFile.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QTimeZone>
#include <QUrlQuery>

namespace {

constexpr qint64 maxJsonBytes = 1024 * 1024;
constexpr qint64 retryAfter = 30 * 24 * 60 * 60;    // seconds
constexpr int pause = 150;                          // ms between games

const QString api = QStringLiteral("https://www.steamgriddb.com/api/v2");

bool trustedImage(const QUrl& url)
{
    return url.isValid() && url.scheme() == QLatin1String("https") && url.port(443) == 443
        && url.userInfo().isEmpty()
        && url.host().endsWith(QLatin1String(".steamgriddb.com"));
}

} // namespace

Portraits::Portraits(const QString& configDir, Covers* covers, Library* library, QObject* parent,
                     QNetworkAccessManager* network)
    : QObject(parent)
    , m_keyPath(configDir + QStringLiteral("/steamgriddb.json"))
    , m_missesPath(configDir + QStringLiteral("/portraits.json"))
    , m_covers(covers), m_library(library)
    , m_network(network ? network : new QNetworkAccessManager(this))
{
    QJsonObject values;
    if (StateFile::read(m_keyPath, values))
        m_key = values.value("key").toString().toLatin1();
    if (StateFile::read(m_missesPath, values))
        for (auto it = values.constBegin(); it != values.constEnd(); ++it)
            m_misses.insert(it.key(), it.value().toInteger());
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, &Portraits::next);
}

QString Portraits::comparable(const QString& title)
{
    QString text;
    static const QRegularExpression notes(QStringLiteral("\\([^)]*\\)|\\[[^\\]]*\\]"));
    const QString decomposed = QString(title).remove(notes).normalized(QString::NormalizationForm_KD).toLower();
    for (const QChar c : decomposed) {
        if (c.category() == QChar::Mark_NonSpacing || c == QLatin1Char('\'') || c == QChar(0x2019))
            continue;
        text += c.isLetterOrNumber() ? c : c == QLatin1Char('&') ? QLatin1Char('+') : QLatin1Char(' ');
    }
    text.replace(QLatin1Char('+'), QLatin1String(" and "));
    // Words one catalogue writes and another leaves out.
    static const QRegularExpression filler(QStringLiteral("\\b(the|a|an|version)\\b"));
    text = text.remove(filler).simplified();
    // The same game under the name SteamGridDB lists it by.
    static const QHash<QString, QString> otherNames{
        { QStringLiteral("luigis mansion 2"), QStringLiteral("luigis mansion dark moon") },
        { QStringLiteral("mario and luigi paper jam bros"), QStringLiteral("mario and luigi paper jam") },
        { QStringLiteral("pokemon yellow special pikachu edition"), QStringLiteral("pokemon yellow") },
    };
    return otherNames.value(text, text);
}

bool Portraits::setKey(const QString& key)
{
    const QByteArray bytes = key.trimmed().toUtf8();
    static const QRegularExpression valid(QStringLiteral("\\A[A-Za-z0-9_-]{16,128}\\z"));
    if (!bytes.isEmpty() && !valid.match(QString::fromUtf8(bytes)).hasMatch()) {
        m_status = QStringLiteral("That does not look like a SteamGridDB key.");
        emit changed();
        return false;
    }
    if (!StateFile::update(m_keyPath, [&bytes](QJsonObject& values) {
            values.insert("key", QString::fromLatin1(bytes)); })) {
        m_status = QStringLiteral("Could not save the key.");
        emit changed();
        return false;
    }
    if (m_busy)
        stop();
    m_key = bytes;
    m_status.clear();
    emit keyChanged();
    emit changed();
    return true;
}

double Portraits::progress() const
{
    return m_queue.isEmpty() ? 0 : double(m_position) / m_queue.size();
}

void Portraits::begin()
{
    if (!m_begun)
        connect(m_library, &Library::reloaded, this, &Portraits::start);
    m_begun = true;
    start();
}

void Portraits::start()
{
    if (m_busy || !hasKey())
        return;
    m_queue.clear();
    for (const Game* game : m_library->games()->games())
        m_queue.append(game->id());
    m_position = 0;
    m_found = m_notFound = m_failures = 0;
    m_busy = true;
    m_status = QStringLiteral("Checking your covers…");
    emit changed();
    step(0);
}

void Portraits::stop()
{
    if (m_busy)
        finish(QStringLiteral("Stopped."));
}

void Portraits::step(int delay) { m_timer.start(delay); }

void Portraits::next()
{
    // Looking at a game reads the header of its art, so a large library
    // is gone through a little at a time.
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    for (int checked = 0; checked < 25; ++checked) {
        if (m_position >= m_queue.size()) {
            finish(m_found == 0 && m_notFound == 0 ? QStringLiteral("Your covers are up to date.")
                   : QStringLiteral("%1 new portrait covers, %2 not found.").arg(m_found).arg(m_notFound));
            return;
        }
        Game* game = m_library->byId(m_queue.at(m_position++));
        if (!game || now - m_misses.value(game->id()) < retryAfter || !m_covers->needsPoster(game))
            continue;
        m_status = QStringLiteral("Looking for %1").arg(game->title());
        emit changed();
        search(game);
        return;
    }
    emit changed();
    step(0);
}

void Portraits::search(Game* game)
{
    const QString id = game->id();
    const QString wanted = comparable(game->title());
    const int year = game->releaseYear();
    if (wanted.isEmpty()) {
        missed(id);
        return;
    }
    const QUrl url(api + QStringLiteral("/search/autocomplete/")
                   + QString::fromLatin1(QUrl::toPercentEncoding(game->title())), QUrl::StrictMode);
    get(url, maxJsonBytes, true, [this, id, wanted, year](const QByteArray& body) {
        // The name has to be the same, and when both years are known they
        // have to agree: one name is often used for more than one game.
        qint64 match = 0;
        int closest = 4;
        const QJsonArray found = QJsonDocument::fromJson(body).object().value("data").toArray();
        for (const QJsonValue& value : found) {
            const QJsonObject entry = value.toObject();
            const qint64 entryId = entry.value("id").toInteger();
            if (entryId <= 0 || comparable(entry.value("name").toString()) != wanted)
                continue;
            const qint64 released = entry.value("release_date").toInteger();
            const int distance = year > 0 && released != 0
                ? qAbs(QDateTime::fromSecsSinceEpoch(released, QTimeZone::UTC).date().year() - year) : 3;
            if (distance < closest) {
                closest = distance;
                match = entryId;
            }
        }
        if (match > 0)
            findCover(id, match);
        else
            missed(id);
    });
}

void Portraits::findCover(const QString& id, qint64 match)
{
    QUrl url(api + QStringLiteral("/grids/game/%1").arg(match));
    QUrlQuery query;
    query.addQueryItem("dimensions", "600x900");
    query.addQueryItem("types", "static");
    query.addQueryItem("mimes", "image/png,image/jpeg");
    query.addQueryItem("nsfw", "false");
    query.addQueryItem("humor", "false");
    url.setQuery(query);
    get(url, maxJsonBytes, true, [this, id](const QByteArray& body) {
        // Best rated first. English, or art without words, over the rest.
        QUrl best;
        const QJsonArray found = QJsonDocument::fromJson(body).object().value("data").toArray();
        for (const QJsonValue& value : found) {
            const QJsonObject entry = value.toObject();
            const QUrl image(entry.value("url").toString(), QUrl::StrictMode);
            if (!trustedImage(image) || entry.value("nsfw").toBool() || entry.value("humor").toBool())
                continue;
            const QString language = entry.value("language").toString();
            const bool readable = language.isEmpty() || language == QLatin1String("en");
            if (best.isEmpty() || readable)
                best = image;
            if (readable)
                break;
        }
        if (best.isEmpty())
            missed(id);
        else
            download(id, best);
    });
}

void Portraits::download(const QString& id, const QUrl& url)
{
    get(url, Covers::maxInputBytes, false, [this, id](const QByteArray& body) {
        Game* game = m_library->byId(id);
        if (game && !m_covers->writePoster(game, body)) {
            missed(id);
            return;
        }
        ++m_found;
        step(pause);
    });
}

void Portraits::missed(const QString& id)
{
    ++m_notFound;
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    m_misses.insert(id, now);
    StateFile::update(m_missesPath, [&](QJsonObject& values) { values.insert(id, now); });
    step(pause);
}

void Portraits::finish(const QString& status)
{
    m_timer.stop();
    if (QNetworkReply* reply = std::exchange(m_reply, nullptr)) {
        reply->disconnect(this);
        reply->abort();
        reply->deleteLater();
    }
    m_busy = false;
    m_queue.clear();
    m_position = 0;
    m_status = status;
    emit changed();
}

QNetworkReply* Portraits::get(const QUrl& url, qint64 maxBytes, bool authenticated,
                              std::function<void(const QByteArray&)> done)
{
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    request.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
    request.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
    request.setTransferTimeout(20000);
    request.setRawHeader("User-Agent", "Retro");
    if (authenticated)
        request.setRawHeader("Authorization", "Bearer " + m_key);
    QNetworkReply* reply = m_reply = m_network->get(request);
    connect(reply, &QNetworkReply::downloadProgress, reply, [reply, maxBytes](qint64 received, qint64) {
        if (received > maxBytes)
            reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, authenticated, done]() {
        m_reply = nullptr;
        reply->deleteLater();
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (reply->error() == QNetworkReply::NoError && code == 200) {
            m_failures = 0;
            done(reply->readAll());
        } else if (authenticated && (code == 401 || code == 403)) {
            finish(QStringLiteral("SteamGridDB rejected the key."));
        } else if (code == 429) {
            finish(QStringLiteral("SteamGridDB asked to slow down. Try again later."));
        } else if (code == 404) {
            done({});
        } else if (++m_failures >= 3) {
            finish(QStringLiteral("SteamGridDB could not be reached. Try again later."));
        } else {
            step(1000);     // this game is tried again next time
        }
    });
    return reply;
}
