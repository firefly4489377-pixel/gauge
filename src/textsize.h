#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QString>
#include <QTimer>

// Follows the desktop's text size, so the window reads at the size the user
// picked under Setup > Display > Text size: `omarchy display text size` writes
// `[font] base-size` into ~/.config/omarchy/shell.toml, and 12 is the default.
class TextSize : public QObject {
    Q_OBJECT
    Q_PROPERTY(int size READ size NOTIFY changed)

public:
    // Tests pass a directory that stands in for ~/.config.
    explicit TextSize(const QString &config = {}, QObject *parent = nullptr);

    int size() const { return m_size; }

signals:
    void changed();

private:
    void reload();

    QString m_file;
    QFileSystemWatcher m_watcher;
    QTimer m_debounce;
    int m_size = 12;
};