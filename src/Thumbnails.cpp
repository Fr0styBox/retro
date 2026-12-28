#include "Thumbnails.h"
#include "Artwork.h"

#include <QDateTime>
#include <QImageReader>
#include <QUrl>
#include <memory>

namespace {

// Decoding outlives a tile that scrolls away, so the job and the
// response share this flag rather than pointing at each other's state.
using Flag = std::shared_ptr<std::atomic_bool>;

class Response : public QQuickImageResponse {
    Q_OBJECT
public:
    Flag cancelled = std::make_shared<std::atomic_bool>(false);

    QQuickTextureFactory* textureFactory() const override
    {
        return QQuickTextureFactory::textureFactoryForImage(m_image);
    }
    QString errorString() const override
    {
        return m_image.isNull() ? QStringLiteral("Could not read the cover") : QString();
    }
    void cancel() override { *cancelled = true; }

public slots:
    void finish(const QImage& image)
    {
        m_image = image;
        emit finished();
    }

private:
    QImage m_image;
};

class Job : public QObject, public QRunnable {
    Q_OBJECT
public:
    Job(Thumbnails* owner, const QString& id, const QSize& size, const Flag& cancelled)
        : m_owner(owner), m_id(id), m_size(size), m_cancelled(cancelled) {}

    void run() override
    {
        emit done(*m_cancelled || m_owner->stopping() ? QImage() : m_owner->load(m_id, m_size));
    }

signals:
    void done(const QImage& image);

private:
    Thumbnails* m_owner;
    QString m_id;
    QSize m_size;
    Flag m_cancelled;
};

} // namespace

Thumbnails::Thumbnails()
{
    m_cache.setMaxCost(192 * 1024);
}

Thumbnails::~Thumbnails()
{
    m_stopping = true;
    m_pool.waitForDone();
}

QQuickImageResponse* Thumbnails::requestImageResponse(const QString& id, const QSize& requestedSize)
{
    auto* response = new Response;
    auto* job = new Job(this, id, requestedSize, response->cancelled);
    QObject::connect(job, &Job::done, response, &Response::finish, Qt::QueuedConnection);
    m_pool.start(job);
    return response;
}

QImage Thumbnails::load(const QString& id, const QSize& requestedSize)
{
    // Qt has already decoded the harmless characters, but never a "%",
    // so decoding once more gives back exactly the URL that was sent.
    const QUrl url(QUrl::fromPercentEncoding(id.toUtf8()));
    if (!url.isLocalFile() || !url.host().isEmpty())
        return {};
    const QFileInfo file(url.toLocalFile());
    if (!Artwork::isRasterFile(file))
        return {};

    // The whole URL, since a replaced cover differs only in its query.
    const QString key = QStringLiteral("%1 %2 %3x%4").arg(url.toString(QUrl::FullyEncoded))
        .arg(file.lastModified().toMSecsSinceEpoch())
        .arg(requestedSize.width()).arg(requestedSize.height());
    {
        QMutexLocker lock(&m_mutex);
        if (const QImage* found = m_cache.object(key))
            return *found;
    }

    QImageReader reader(file.filePath());
    const QSize full = reader.size();
    // Either side may be left open. Never enlarge: the scene does that.
    const int width = requestedSize.width() > 0 ? requestedSize.width() : full.width();
    const int height = requestedSize.height() > 0 ? requestedSize.height() : full.height();
    if (full.isValid() && (full.width() > width || full.height() > height))
        reader.setScaledSize(full.scaled(width, height, Qt::KeepAspectRatio).expandedTo({ 1, 1 }));
    QImage image = reader.read();
    if (image.isNull())
        return {};
    // The format the scene graph uploads as is, converted here rather
    // than on the render thread.
    image.convertTo(image.hasAlphaChannel() ? QImage::Format_ARGB32_Premultiplied : QImage::Format_RGB32);

    QMutexLocker lock(&m_mutex);
    m_cache.insert(key, new QImage(image), qMax(1, int(image.sizeInBytes() / 1024)));
    return image;
}

#include "Thumbnails.moc"
