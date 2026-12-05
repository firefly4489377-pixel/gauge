#include "backend.h"

#include <QFile>
#include <QStringList>
#include <QTimer>

// The fields are user, nice, system, idle, iowait, irq, softirq, steal, guest,
// guest_nice. Guest time is already counted in user, so only the first eight
// make up the total.
Backend::CpuTimes Backend::cpuTimes(const QStringList &fields) {
    CpuTimes times;
    if (fields.size() < 4)
        return times;
    quint64 total = 0;
    for (int i = 0; i < 8 && i < fields.size(); ++i)
        total += fields.value(i).toULongLong();
    times.total = total;
    times.idle = fields.value(3).toULongLong() + fields.value(4).toULongLong();
    return times;
}

Backend::Backend(const QString &proc, QObject *parent)
    : QObject(parent), m_proc(proc.isEmpty() ? QStringLiteral("/proc") : proc) {
    m_timer = new QTimer(this);
    m_timer->setInterval(1000);
    connect(m_timer, &QTimer::timeout, this, &Backend::sample);

    // The model is the same on every reading, so it is read once.
    QFile cpuinfo(m_proc + "/cpuinfo");
    if (cpuinfo.open(QIODevice::ReadOnly)) {
        const QStringList lines = QString::fromUtf8(cpuinfo.readAll()).split('\n');
        for (const QString &line : lines)
            if (line.startsWith("model name")) {
                m_cpuModel = line.section(':', 1).trimmed();
                break;
            }
    }

    m_elapsed.start();
    sample();
}

QVariantList Backend::cores() const {
    QVariantList values;
    for (double value : m_cores)
        values << value;
    return values;
}

void Backend::setActive(bool active) {
    if (m_active == active)
        return;
    m_active = active;
    // A reading taken while the window was away would cover the whole time it
    // was gone, so the next one starts from now.
    if (active)
        baseline();
    restartTimer();
    emit changed();
}

void Backend::togglePause() {
    m_paused = !m_paused;
    if (!m_paused)
        baseline();
    restartTimer();
    emit changed();
}

void Backend::refresh() {
    if (m_paused)
        baseline();
    sample();
}

void Backend::restartTimer() {
    m_timer->stop();
    if (m_active && !m_paused)
        m_timer->start();
}

void Backend::baseline() {
    const Stats now = readStats();
    m_previous = now.cores;
    m_previousAggregate = now.aggregate;
    m_previousRx = now.rxBytes;
    m_previousTx = now.txBytes;
    m_elapsed.restart();
}

Backend::Stats Backend::readStats() {
    Stats stats;

    QFile stat(m_proc + "/stat");
    if (stat.open(QIODevice::ReadOnly)) {
        const QStringList lines = QString::fromUtf8(stat.readAll()).split('\n');
        for (const QString &line : lines) {
            const QStringList fields = line.split(' ', Qt::SkipEmptyParts);
            if (fields.isEmpty())
                continue;
            if (fields.first() == "cpu")
                stats.aggregate = cpuTimes(fields.mid(1));
            else if (fields.first().startsWith("cpu"))
                stats.cores << cpuTimes(fields.mid(1));
        }
    }

    // Everything but the loopback: it carries no traffic worth showing.
    QFile netdev(m_proc + "/net/dev");
    if (netdev.open(QIODevice::ReadOnly)) {
        const QStringList lines = QString::fromUtf8(netdev.readAll()).split('\n');
        for (const QString &line : lines) {
            const int colon = line.indexOf(':');
            if (colon < 0)
                continue;
            const QString name = line.left(colon).trimmed();
            if (name == "lo" || name.isEmpty())
                continue;
            const QStringList fields = line.mid(colon + 1).split(' ', Qt::SkipEmptyParts);
            if (fields.size() < 9)
                continue;
            stats.rxBytes += fields.value(0).toULongLong();
            stats.txBytes += fields.value(8).toULongLong();
        }
    }

    QFile meminfo(m_proc + "/meminfo");
    if (meminfo.open(QIODevice::ReadOnly)) {
        const QStringList lines = QString::fromUtf8(meminfo.readAll()).split('\n');
        for (const QString &line : lines) {
            const QStringList fields = line.split(' ', Qt::SkipEmptyParts);
            if (fields.size() < 2)
                continue;
            const quint64 kB = fields.value(1).toULongLong();
            if (fields.first() == "MemTotal:")
                m_memoryTotal = kB * 1024;
            else if (fields.first() == "MemAvailable:")
                m_memoryAvailable = kB * 1024;
            else if (fields.first() == "SwapTotal:")
                m_swapTotal = kB * 1024;
            else if (fields.first() == "SwapFree:")
                m_swapFree = kB * 1024;
        }
    }

    m_available = !stats.cores.isEmpty() && m_memoryTotal > 0;
    return stats;
}

void Backend::sample() {
    const Stats now = readStats();
    if (!m_available)
        return;

    if (m_previous.size() == now.cores.size() && !now.cores.isEmpty()) {
        m_cores.resize(now.cores.size());
        for (int i = 0; i < now.cores.size(); ++i) {
            const quint64 total = now.cores[i].total - m_previous[i].total;
            const quint64 idle = now.cores[i].idle - m_previous[i].idle;
            double percent = m_cores.value(i, 0);
            if (total > 0)
                percent = 100.0 * double(total - idle) / double(total);
            m_cores[i] = qBound(0.0, percent, 100.0);
        }
        const quint64 total = now.aggregate.total - m_previousAggregate.total;
        const quint64 idle = now.aggregate.idle - m_previousAggregate.idle;
        if (total > 0)
            m_cpu = qBound(0.0, 100.0 * double(total - idle) / double(total), 100.0);
    } else if (m_previous.isEmpty()) {
        // Nothing to compare with yet: the cores are there, at rest, until the
        // next reading.
        m_cores.fill(0.0, now.cores.size());
    }

    const double seconds = m_elapsed.nsecsElapsed() / 1e9;
    if (seconds > 0) {
        m_rx = double(now.rxBytes - m_previousRx) / seconds;
        m_tx = double(now.txBytes - m_previousTx) / seconds;
    }
    m_rxTotal = now.rxBytes;
    m_txTotal = now.txBytes;
    m_previous = now.cores;
    m_previousAggregate = now.aggregate;
    m_previousRx = now.rxBytes;
    m_previousTx = now.txBytes;

    if (m_memoryTotal > 0)
        m_memory = qBound(0.0, 100.0 * double(m_memoryTotal - m_memoryAvailable) / double(m_memoryTotal), 100.0);
    if (m_swapTotal > 0)
        m_swap = qBound(0.0, 100.0 * double(m_swapTotal - m_swapFree) / double(m_swapTotal), 100.0);

    emit changed();
}