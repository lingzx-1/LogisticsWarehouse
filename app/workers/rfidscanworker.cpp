#include "rfidscanworker.h"

#include <QRandomGenerator>

RfidScanWorker::RfidScanWorker(QObject *parent)
    : QThread(parent),
    m_running(false)
{
    m_tags = {
        "8A-F2-3C-01",
        "8A-F2-3C-02",
        "8A-F2-3C-03",
        "9B-A1-6D-11",
        "9B-A1-6D-12",
        "7C-E5-2F-21"
    };

    m_products = {
        "笔记本电脑",
        "无线鼠标",
        "机械键盘",
        "显示器",
        "扫描枪",
        "RFID读写器"
    };

    m_locations = {
        "A-01-01",
        "A-01-02",
        "A-02-01",
        "A-02-02",
        "B-01-01",
        "C-01-01"
    };
}

void RfidScanWorker::stop()
{
    m_running = false;
}

void RfidScanWorker::run()
{
    m_running = true;

    while (m_running) {
        int tagIndex = QRandomGenerator::global()->bounded(m_tags.size());
        int productIndex = QRandomGenerator::global()->bounded(m_products.size());
        int locationIndex = QRandomGenerator::global()->bounded(m_locations.size());

        emit scanGenerated(
            m_tags.at(tagIndex),
            m_products.at(productIndex),
            m_locations.at(locationIndex)
            );

        msleep(2000);
    }
}
