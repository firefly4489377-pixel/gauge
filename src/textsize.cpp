#include "textsize.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>

TextSize::TextSize(const QString &config, QObject *parent)
    : QObject(parent),
      m_file((config.isEmpty() ? QDir::homePath() + "/.config" : config) + "/omarchy/shell.toml") {
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(80);
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this] { m_debounce.start(); });
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this] { m_debounce.start(); });
    connect(&m_debounce, &QTimer::timeout, this, &TextSize::reload);
    reload();
}

void TextSize::reload() {
    // A change may have been the file arriving, so the watch moves to whatever
    // of it exists now: installing Omarchy later works without a restart.
    const QStringList watched = m_watcher.files() + m_watcher.directories();
    if (!watched.isEmpty())
        m_watcher.removePaths(watched);
    QString existing = m_file;
    while (!QFileInfo::exists(existing)) {
        const QString parent = QFileInfo(existing).absolutePath();
        if (parent == existing)
            break;
        existing = parent;
    }
    m_watcher.addPath(existing);

    int size = 12;
    QFile file(m_file);
    if (file.open(QIODevice::ReadOnly)) {
        bool inFont = false;
        for (const QString &line : QString::fromUtf8(file.readAll()).split('\n')) {
            const QString trimmed = line.trimmed();
            if (trimmed.startsWith('['))
                inFont = trimmed == "[font]";
            else if (inFont) {
                static const QRegularExpression baseSize("base-size\\s*=\\s*(\\d+)");
                const auto match = baseSize.match(trimmed);
                if (match.hasMatch()) {
                    size = match.captured(1).toInt();
                    break;
                }
            }
        }
    }

    if (size != m_size) {
        m_size = size;
        emit changed();
    }
}