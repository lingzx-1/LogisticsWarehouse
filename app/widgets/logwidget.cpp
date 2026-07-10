#include "logwidget.h"
#include "../database/logdao.h"

#include <QTableWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QLineEdit>
#include <QComboBox>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QMessageBox>

LogWidget::LogWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    applyFilters();
}

void LogWidget::setupUi()
{
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText("搜索商品名称、库位或操作类型");

    m_actionCombo = new QComboBox(this);
    m_actionCombo->addItem("全部操作");
    m_actionCombo->addItem("RFID入库");
    m_actionCombo->addItem("RFID出库");

    m_dateCombo = new QComboBox(this);
    m_dateCombo->addItem("全部日期");
    m_dateCombo->addItem("今天");
    m_dateCombo->addItem("最近7天");
    m_dateCombo->addItem("最近30天");

    m_refreshButton = new QPushButton("刷新日志", this);
    m_exportButton = new QPushButton("导出CSV", this);
    auto* topLayout = new QHBoxLayout;
    topLayout->addWidget(m_searchEdit);
    topLayout->addWidget(m_actionCombo);
    topLayout->addWidget(m_dateCombo);
    topLayout->addWidget(m_refreshButton);
    topLayout->addWidget(m_exportButton);
    topLayout->addStretch();

    m_table = new QTableWidget(this);
    m_table->setColumnCount(6);
    m_table->setHorizontalHeaderLabels({
        "ID", "商品名称", "操作类型", "数量", "库位", "操作时间"
    });
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(topLayout);
    mainLayout->addWidget(m_table);

    setLayout(mainLayout);


    connect(m_refreshButton, &QPushButton::clicked, this, [this]() {
        applyFilters();
    });

    connect(m_searchEdit, &QLineEdit::textChanged, this, [this]() {
        applyFilters();
    });

    connect(m_actionCombo, &QComboBox::currentTextChanged, this, [this]() {
        applyFilters();
    });

    connect(m_dateCombo, &QComboBox::currentTextChanged, this, [this]() {
        applyFilters();
    });

    connect(m_dateCombo, &QComboBox::currentTextChanged, this, [this]() {
        applyFilters();
    });

    connect(m_exportButton, &QPushButton::clicked, this, [this]() {
        exportCsv();
    });

}

void LogWidget::loadLogs()
{
    LogDAO dao;
    QVector<LogItem> logs = dao.findAll();

    m_table->setRowCount(logs.size());

    for (int row = 0; row < logs.size(); ++row) {
        const LogItem& item = logs[row];

        m_table->setItem(row, 0, new QTableWidgetItem(QString::number(item.id)));
        m_table->setItem(row, 1, new QTableWidgetItem(item.productName));
        m_table->setItem(row, 2, new QTableWidgetItem(item.action));
        m_table->setItem(row, 3, new QTableWidgetItem(QString::number(item.quantity)));
        m_table->setItem(row, 4, new QTableWidgetItem(item.location));
        m_table->setItem(row, 5, new QTableWidgetItem(item.createdAt));
    }
}

void LogWidget::refreshData()
{
    applyFilters();
}

void LogWidget::applyFilters()
{
    QString keyword = m_searchEdit->text().trimmed();
    QString action = m_actionCombo->currentText();
    QString dateRange = m_dateCombo->currentText();

    if (action == "全部操作") {
        action.clear();
    }

    if (dateRange == "全部日期") {
        dateRange.clear();
    }

    LogDAO dao;
    QVector<LogItem> logs = dao.search(keyword, action, dateRange);

    m_table->setRowCount(logs.size());

    for (int row = 0; row < logs.size(); ++row) {
        const LogItem& item = logs[row];

        m_table->setItem(row, 0, new QTableWidgetItem(QString::number(item.id)));
        m_table->setItem(row, 1, new QTableWidgetItem(item.productName));
        m_table->setItem(row, 2, new QTableWidgetItem(item.action));
        m_table->setItem(row, 3, new QTableWidgetItem(QString::number(item.quantity)));
        m_table->setItem(row, 4, new QTableWidgetItem(item.location));
        m_table->setItem(row, 5, new QTableWidgetItem(item.createdAt));
    }
}

void LogWidget::exportCsv()
{
    QString fileName = QFileDialog::getSaveFileName(
        this,
        "导出日志",
        "operation_logs.csv",
        "CSV Files (*.csv)"
        );

    if (fileName.isEmpty()) {
        return;
    }

    QFile file(fileName);

    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "导出失败", "无法创建文件");
        return;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);

    out << "ID,商品名称,操作类型,数量,库位,操作时间\n";

    for (int row = 0; row < m_table->rowCount(); ++row) {
        QStringList values;

        for (int col = 0; col < m_table->columnCount(); ++col) {
            QTableWidgetItem* item = m_table->item(row, col);
            QString text = item ? item->text() : "";
            text.replace("\"", "\"\"");
            values << "\"" + text + "\"";
        }

        out << values.join(",") << "\n";
    }

    file.close();

    QMessageBox::information(this, "导出成功", "操作日志已导出");
}
