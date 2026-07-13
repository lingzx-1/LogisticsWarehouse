#include "aboutwidget.h"

#include <QLabel>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QTextEdit>
#include <QFont>

AboutWidget::AboutWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
}

void AboutWidget::setupUi()
{
    auto* titleLabel = new QLabel("物流仓储管理系统", this);
    QFont titleFont = titleLabel->font();
    titleFont.setPointSize(20);
    titleFont.setBold(true);
    titleLabel->setFont(titleFont);

    auto* introLabel = new QLabel(
        "本系统用于模拟仓储场景下的商品管理、库存管理、仓库热力图、订单管理、物流 API 模拟、RFID 出入库和操作日志追踪。",
        this
        );
    introLabel->setWordWrap(true);

    auto* techBox = new QGroupBox("技术架构", this);
    auto* techText = new QTextEdit(this);
    techText->setReadOnly(true);
    techText->setText(
        "开发框架：Qt Widgets\n"
        "项目构建：qmake\n"
        "数据库：MySQL\n"
        "数据库访问：Qt SQL / QSqlDatabase / QSqlQuery\n"
        "代码结构：界面层 + DAO 数据访问层 + Service 服务层 + 数据库连接管理层\n"
        "物流接口：本地 Mock API，用于生成物流单号和查询物流状态\n"
        "多线程：QThread + signal/slot，用于 RFID 扫描模拟"
        );
    auto* techLayout = new QVBoxLayout(techBox);
    techLayout->addWidget(techText);

    auto* functionBox = new QGroupBox("已实现功能", this);
    auto* functionText = new QTextEdit(this);
    functionText->setReadOnly(true);
    functionText->setText(
        "1. 商品管理：新增、编辑、删除、搜索、分类筛选、CSV 导出\n"
        "2. 库存管理：库存展示、库存搜索、安全库存预警、CSV 导出\n"
        "3. 仓库热力图：按库位展示库存热度和低库存风险\n"
        "4. 订单管理：新增订单、订单搜索、状态筛选、物流单号生成、物流状态查询、订单处理、电子面单预览、CSV 导出\n"
        "5. RFID 模拟：多线程自动扫描、手动生成、确认入库、确认出库\n"
        "6. 操作日志：自动记录出入库操作、关键字筛选、类型筛选、日期筛选、CSV 导出\n"
        "7. 统计报表：商品分类、库存预警、订单状态和操作日志统计\n"
        "8. 首页概览：商品总数、库存总数、低库存数量、今日操作次数\n"
        "9. 实时刷新：RFID/订单出入库后自动刷新库存、热力图、日志、首页和报表统计"
        );
    auto* functionLayout = new QVBoxLayout(functionBox);
    functionLayout->addWidget(functionText);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(titleLabel);
    mainLayout->addWidget(introLabel);
    mainLayout->addWidget(techBox);
    mainLayout->addWidget(functionBox);

    setLayout(mainLayout);
}
