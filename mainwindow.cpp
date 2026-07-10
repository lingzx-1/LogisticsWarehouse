#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "app/database/databasemanager.h"
#include "app/database/productdao.h"
#include "app/widgets/productwidget.h"
#include "app/widgets/inventorywidget.h"
#include "app/widgets/rfidsimulatorwidget.h"
#include "app/widgets/logwidget.h"
#include "app/widgets/dashboardwidget.h"

#include <QMessageBox>
#include <QTabWidget>
#include <QSqlDatabase>
#include <QSqlError>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    qDebug() << "Available SQL drivers:" << QSqlDatabase::drivers();

    bool ok = DatabaseManager::instance().connect(
        "127.0.0.1",
        3306,
        "warehouse_db",
        "root",
        "888"
        );

    if (ok) {
        auto* tabWidget = new QTabWidget(this);

        auto* dashboardWidget = new DashboardWidget(this);
        auto* productWidget = new ProductWidget(this);
        auto* inventoryWidget = new InventoryWidget(this);
        auto* rfidWidget = new RfidSimulatorWidget(this);
        auto* logWidget = new LogWidget(this);

        tabWidget->addTab(dashboardWidget, "首页概览");
        tabWidget->addTab(productWidget, "商品管理");
        tabWidget->addTab(inventoryWidget, "库存管理");
        tabWidget->addTab(rfidWidget, "RFID模拟");
        tabWidget->addTab(logWidget, "操作日志");

        connect(rfidWidget, &RfidSimulatorWidget::inventoryChanged,
                inventoryWidget, &InventoryWidget::refreshData);

        connect(rfidWidget, &RfidSimulatorWidget::inventoryChanged,
                logWidget, &LogWidget::refreshData);

        connect(rfidWidget, &RfidSimulatorWidget::inventoryChanged,
                dashboardWidget, &DashboardWidget::refreshData);

        setCentralWidget(tabWidget);
        statusBar()->showMessage("数据库连接成功");
    } else {
        QMessageBox::warning(this, "数据库连接失败",
                             DatabaseManager::instance().lastError());
    }
}

MainWindow::~MainWindow()
{
    delete ui;
}
