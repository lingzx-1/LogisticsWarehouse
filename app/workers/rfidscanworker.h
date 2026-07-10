#ifndef RFIDSCANWORKER_H
#define RFIDSCANWORKER_H

#include <QThread>
#include <QString>
#include <QStringList>
#include <atomic>

class RfidScanWorker : public QThread
{
    Q_OBJECT

public:
    explicit RfidScanWorker(QObject *parent = nullptr);
    void stop();

signals:
    void scanGenerated(const QString& tag,
                       const QString& product,
                       const QString& location);

protected:
    void run() override;

private:
    std::atomic_bool m_running;
    QStringList m_tags;
    QStringList m_products;
    QStringList m_locations;
};

#endif // RFIDSCANWORKER_H
