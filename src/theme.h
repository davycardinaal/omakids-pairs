#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QTimer>
#include <QVariantMap>

// Follows the active Omarchy theme live: its colors.toml colors and mode, and
// a readable color to put on the accent. Corners stay round whatever the
// windows do, for the playful look a child's game wants.
class Theme : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap colors READ colors NOTIFY changed)
    Q_PROPERTY(QString accentForeground READ accentForeground NOTIFY changed)

public:
    explicit Theme(const QString &currentDirectory = {}, QObject *parent = nullptr);

    QVariantMap colors() const { return m_colors; }
    QString accentForeground() const;

    static QVariantMap readColors(const QString &path);

signals:
    void changed();

private:
    void reload();

    QString m_directory;
    QVariantMap m_colors;
    QFileSystemWatcher m_watcher;
    QTimer m_debounce;
};
