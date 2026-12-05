#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVector>

// The app's one job: watch the machine's load. Everything comes from /proc,
// sampled by a timer that runs only while the window is active and not paused,
// so a window in the background costs nothing.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(QString cpuModel READ cpuModel CONSTANT)
    Q_PROPERTY(int coreCount READ coreCount CONSTANT)
    Q_PROPERTY(double cpu READ cpu NOTIFY changed)
    Q_PROPERTY(QVariantList cores READ cores NOTIFY changed)
    Q_PROPERTY(double memory READ memory NOTIFY changed)
    Q_PROPERTY(quint64 memoryTotal READ memoryTotal NOTIFY changed)
    Q_PROPERTY(quint64 memoryUsed READ memoryUsed NOTIFY changed)
    Q_PROPERTY(double swap READ swap NOTIFY changed)
    Q_PROPERTY(quint64 swapTotal READ swapTotal NOTIFY changed)
    Q_PROPERTY(quint64 swapUsed READ swapUsed NOTIFY changed)
    Q_PROPERTY(double rx READ rx NOTIFY changed)
    Q_PROPERTY(double tx READ tx NOTIFY changed)
    Q_PROPERTY(quint64 rxTotal READ rxTotal NOTIFY changed)
    Q_PROPERTY(quint64 txTotal READ txTotal NOTIFY changed)
    Q_PROPERTY(bool paused READ paused NOTIFY changed)
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY changed)

public:
    // Tests pass a directory that stands in for /proc.
    explicit Backend(const QString &proc = {}, QObject *parent = nullptr);

    bool available() const { return m_available; }
    QString cpuModel() const { return m_cpuModel; }
    int coreCount() const { return m_cores.size(); }
    double cpu() const { return m_cpu; }
    QVariantList cores() const;
    double memory() const { return m_memory; }
    quint64 memoryTotal() const { return m_memoryTotal; }
    quint64 memoryUsed() const { return m_memoryTotal - m_memoryAvailable; }
    double swap() const { return m_swap; }
    quint64 swapTotal() const { return m_swapTotal; }
    quint64 swapUsed() const { return m_swapTotal - m_swapFree; }
    double rx() const { return m_rx; }
    double tx() const { return m_tx; }
    quint64 rxTotal() const { return m_rxTotal; }
    quint64 txTotal() const { return m_txTotal; }
    bool paused() const { return m_paused; }
    bool active() const { return m_active; }
    void setActive(bool active);

    // Space: stop or resume the readings.
    Q_INVOKABLE void togglePause();
    // R: read again now, even while paused.
    Q_INVOKABLE void refresh();

signals:
    void changed();

private:
    struct CpuTimes {
        quint64 idle = 0;
        quint64 total = 0;
    };
    struct Stats {
        CpuTimes aggregate;
        QVector<CpuTimes> cores;
        quint64 rxBytes = 0;
        quint64 txBytes = 0;
    };

    static CpuTimes cpuTimes(const QStringList &fields);
    void sample();
    // Take a reading without computing speeds from it, so a pause or an
    // inactive window doesn't turn into a spike on the next one.
    void baseline();
    Stats readStats();
    void restartTimer();

    QString m_proc;
    bool m_available = true;
    QString m_cpuModel;
    QVector<CpuTimes> m_previous;
    CpuTimes m_previousAggregate;
    QVector<double> m_cores;
    double m_cpu = 0;
    double m_memory = 0;
    quint64 m_memoryTotal = 0;
    quint64 m_memoryAvailable = 0;
    double m_swap = 0;
    quint64 m_swapTotal = 0;
    quint64 m_swapFree = 0;
    double m_rx = 0;
    double m_tx = 0;
    quint64 m_rxTotal = 0;
    quint64 m_txTotal = 0;
    quint64 m_previousRx = 0;
    quint64 m_previousTx = 0;
    bool m_paused = false;
    bool m_active = false;
    QElapsedTimer m_elapsed;
    class QTimer *m_timer = nullptr;
};