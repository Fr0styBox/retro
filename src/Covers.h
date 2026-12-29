#pragma once
#include "Artwork.h"
#include <QHash>
#include <QObject>
#include <QString>
#include <QUrl>

class Game;

// Custom covers belong to Retro's configuration directory. Imported
// artwork is read-only and remains available as the default cover.
class Covers : public QObject {
    Q_OBJECT
public:
    explicit Covers(const QString& directory, QObject* parent = nullptr);
    static constexpr qint64 maxInputBytes = Artwork::maxInputBytes;
    static QString previewSource(const QByteArray& bytes);
    static QString legacyScanSource(const QString& path);

    // Copy a chosen image over this game's custom cover. Returns the
    // path written, or an empty string after emitting failed().
    Q_INVOKABLE QString apply(Game* game, const QUrl& source);
    Q_INVOKABLE QUrl localPreviewUrl(const QUrl& source) const;

    // The same, for bytes already in hand — what the iiDB download
    // hands back.
    QString write(Game* game, const QByteArray& bytes);

    Q_INVOKABLE bool reset(Game* game);
    Q_INVOKABLE bool has(Game* game) const;
    Q_INVOKABLE QString urlFor(Game* game) const;
    QString pathFor(Game* game) const;

    // What a 2:3 cover is drawn from: your own cover, then a portrait
    // Retro fetched, then the scan of the box, then the imported cover.
    Q_INVOKABLE QString posterFor(Game* game) const;
    // Nothing portrait to show: no cover of your own, no fetched one,
    // and art of another shape.
    bool needsPoster(Game* game) const;
    // Keep a fetched portrait. Never replaces or removes other artwork.
    bool writePoster(Game* game, const QByteArray& bytes);

signals:
    void changed(Game* game);
    void failed(Game* game, const QString& reason);

private:
    QString posterPathFor(Game* game) const;
    QString versioned(const QString& path, Game* game) const;

    QString m_directory;
    QHash<QString, quint64> m_revisions;
};
