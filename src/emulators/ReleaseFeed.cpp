#include "ReleaseFeed.h"
#include "Jobs.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QUrlQuery>

namespace Emulators {

ReleaseFeed::ReleaseFeed(QNetworkAccessManager* network, QObject* parent)
    : QObject(parent), m_network(network)
{
}

QString parseArchVersion(const QByteArray& json)
{
    const QJsonArray results = QJsonDocument::fromJson(json).object().value("results").toArray();
    for (const QJsonValue& value : results) {
        const QJsonObject package = value.toObject();
        // The same name can also wait in a testing repository.
        if (package.value("repo").toString().contains(QLatin1String("testing")))
            continue;
        const int epoch = package.value("epoch").toInt();
        return (epoch > 0 ? QString::number(epoch) + QLatin1Char(':') : QString())
            + package.value("pkgver").toString() + QLatin1Char('-') + package.value("pkgrel").toString();
    }
    return {};
}

QHash<QString, QString> parseAurVersions(const QByteArray& json)
{
    QHash<QString, QString> versions;
    const QJsonArray results = QJsonDocument::fromJson(json).object().value("results").toArray();
    for (const QJsonValue& value : results)
        versions.insert(value.toObject().value("Name").toString(), value.toObject().value("Version").toString());
    return versions;
}

QString parseFlathubVersion(const QByteArray& json)
{
    return QJsonDocument::fromJson(json).object().value("releases").toArray().first().toObject()
        .value("version").toString();
}

template<typename Read>
void ReleaseFeed::get(const QUrl& url, Read read)
{
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(20000);
    ++m_pending;
    QNetworkReply* reply = m_network->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, read]() {
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (reply->error() == QNetworkReply::NoError && status == 200)
            read(reply->read(8 * 1024 * 1024));
        else if (m_error.isEmpty())
            m_error = explainReply(reply);
        if (--m_pending == 0)
            emit finished(m_error);
    });
}

void ReleaseFeed::check(const QList<Query>& queries)
{
    if (busy())
        return;
    m_error.clear();
    QHash<QString, QString> aur; // package → emulator
    for (const Query& query : queries) {
        const auto report = [this, query](const QString& version, const QString& published = {}) {
            if (!version.isEmpty())
                emit found(query.id, { query.source, version, published });
        };
        switch (query.source) {
        case Source::Upstream:
            get(releaseUrl(query.release), [this, query, report](const QByteArray& json) {
                const ReleaseInfo info = parseRelease(json, query.release);
                if (info.error.isEmpty())
                    report(info.version, info.published);
                else if (m_error.isEmpty())
                    m_error = definition(query.id)->name + QStringLiteral(": ") + info.error;
            });
            break;
        case Source::System: {
            QUrl url(QStringLiteral("https://archlinux.org/packages/search/json/"));
            QUrlQuery fields;
            fields.addQueryItem(QStringLiteral("name"), query.package);
            url.setQuery(fields);
            get(url, [report](const QByteArray& json) { report(parseArchVersion(json)); });
            break;
        }
        case Source::Flatpak:
            get(QUrl(QStringLiteral("https://flathub.org/api/v2/appstream/") + query.package),
                [report](const QByteArray& json) { report(parseFlathubVersion(json)); });
            break;
        case Source::Aur:
            aur.insert(query.package, query.id);
            break;
        case Source::External:
        case Source::None:
            break;
        }
    }
    if (!aur.isEmpty()) {
        QUrl url(QStringLiteral("https://aur.archlinux.org/rpc/v5/info"));
        QUrlQuery fields;
        for (auto it = aur.constBegin(); it != aur.constEnd(); ++it)
            fields.addQueryItem(QStringLiteral("arg[]"), it.key());
        url.setQuery(fields);
        get(url, [this, aur](const QByteArray& json) {
            const auto versions = parseAurVersions(json);
            for (auto it = versions.constBegin(); it != versions.constEnd(); ++it)
                if (aur.contains(it.key()))
                    emit found(aur.value(it.key()), { Source::Aur, it.value(), {} });
        });
    }
    if (m_pending == 0)
        QMetaObject::invokeMethod(this, [this]() { emit finished({}); }, Qt::QueuedConnection);
}

} // namespace Emulators
