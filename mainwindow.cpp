#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "app/database/databasemanager.h"
#include "app/database/logdao.h"
#include "app/database/productdao.h"
#include "app/database/userdao.h"
#include "app/services/appconfig.h"
#include "app/services/usersession.h"
#include "app/widgets/productwidget.h"
#include "app/widgets/heatmapwidget.h"
#include "app/widgets/inventorywidget.h"
#include "app/widgets/orderwidget.h"
#include "app/widgets/reportwidget.h"
#include "app/widgets/rfidsimulatorwidget.h"
#include "app/widgets/logwidget.h"
#include "app/widgets/logindialog.h"
#include "app/widgets/locationwidget.h"
#include "app/widgets/userwidget.h"
#include "app/widgets/dashboardwidget.h"
#include "app/widgets/aboutwidget.h"

#include <QApplication>
#include <QFont>
#include <QIcon>
#include <QMessageBox>
#include <QDialog>
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QPen>
#include <QPixmap>
#include <QScrollArea>
#include <QSize>
#include <QSizePolicy>
#include <QTabWidget>
#include <QTabBar>
#include <QStyle>
#include <QStyleOption>
#include <QStylePainter>
#include <QSqlDatabase>
#include <QSqlError>
#include <QDebug>
#include <QDateTime>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QStatusBar>
#include <QThreadPool>
#include <QTimer>
#include <QVBoxLayout>
#include <QWindow>

#ifdef Q_OS_WIN
#include <windows.h>
#include <windowsx.h>
#endif

namespace {

enum class NavIconType
{
    Dashboard,
    Product,
    Inventory,
    Location,
    Heatmap,
    Order,
    Rfid,
    Log,
    User,
    Report,
    About
};

QPixmap drawNavPixmap(NavIconType type, const QColor& color)
{
    QPixmap pixmap(24, 24);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(color, 1.9, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);

    switch (type) {
    case NavIconType::Dashboard:
        painter.drawRoundedRect(QRectF(4, 5, 7, 6), 1.5, 1.5);
        painter.drawRoundedRect(QRectF(13, 5, 7, 10), 1.5, 1.5);
        painter.drawRoundedRect(QRectF(4, 13, 7, 6), 1.5, 1.5);
        painter.drawRoundedRect(QRectF(13, 17, 7, 2), 1.0, 1.0);
        break;
    case NavIconType::Product:
        painter.drawRoundedRect(QRectF(5, 8, 14, 11), 2, 2);
        painter.drawLine(QPointF(5, 11), QPointF(12, 15));
        painter.drawLine(QPointF(19, 11), QPointF(12, 15));
        painter.drawLine(QPointF(12, 15), QPointF(12, 19));
        painter.drawLine(QPointF(8, 7), QPointF(12, 5));
        painter.drawLine(QPointF(12, 5), QPointF(16, 7));
        break;
    case NavIconType::Inventory:
        painter.drawRoundedRect(QRectF(5, 5, 14, 14), 2, 2);
        painter.drawLine(QPointF(8, 10), QPointF(16, 10));
        painter.drawLine(QPointF(8, 14), QPointF(16, 14));
        painter.drawLine(QPointF(8, 18), QPointF(13, 18));
        break;
    case NavIconType::Location:
        painter.drawRoundedRect(QRectF(5, 5, 14, 14), 2, 2);
        painter.drawLine(QPointF(8, 8), QPointF(16, 8));
        painter.drawLine(QPointF(8, 12), QPointF(16, 12));
        painter.drawLine(QPointF(8, 16), QPointF(16, 16));
        painter.drawLine(QPointF(12, 5), QPointF(12, 19));
        break;
    case NavIconType::Heatmap:
        painter.drawRoundedRect(QRectF(4, 5, 16, 14), 2, 2);
        painter.drawEllipse(QRectF(7, 8, 3, 3));
        painter.drawEllipse(QRectF(14, 8, 3, 3));
        painter.drawEllipse(QRectF(10, 14, 4, 4));
        break;
    case NavIconType::Order:
        painter.drawRoundedRect(QRectF(6, 4, 12, 16), 2, 2);
        painter.drawLine(QPointF(9, 9), QPointF(15, 9));
        painter.drawLine(QPointF(9, 13), QPointF(15, 13));
        painter.drawLine(QPointF(9, 17), QPointF(13, 17));
        break;
    case NavIconType::Rfid:
        painter.drawArc(QRectF(4, 4, 16, 16), 35 * 16, 290 * 16);
        painter.drawArc(QRectF(8, 8, 8, 8), 35 * 16, 290 * 16);
        painter.drawPoint(QPointF(12, 12));
        break;
    case NavIconType::Log:
        painter.drawRoundedRect(QRectF(5, 5, 14, 14), 2, 2);
        painter.drawLine(QPointF(8, 9), QPointF(16, 9));
        painter.drawLine(QPointF(8, 13), QPointF(16, 13));
        painter.drawLine(QPointF(8, 17), QPointF(13, 17));
        break;
    case NavIconType::User:
        painter.drawEllipse(QRectF(9, 5, 6, 6));
        painter.drawArc(QRectF(6, 11, 12, 9), 20 * 16, 140 * 16);
        break;
    case NavIconType::Report:
        painter.drawLine(QPointF(6, 19), QPointF(19, 19));
        painter.drawRoundedRect(QRectF(7, 12, 3, 7), 1, 1);
        painter.drawRoundedRect(QRectF(11, 8, 3, 11), 1, 1);
        painter.drawRoundedRect(QRectF(15, 5, 3, 14), 1, 1);
        break;
    case NavIconType::About:
        painter.drawEllipse(QRectF(5, 5, 14, 14));
        painter.drawLine(QPointF(12, 11), QPointF(12, 16));
        painter.drawPoint(QPointF(12, 8));
        break;
    }

    return pixmap;
}

QIcon makeNavIcon(NavIconType type)
{
    QIcon icon;
    icon.addPixmap(drawNavPixmap(type, QColor("#64748b")), QIcon::Normal, QIcon::Off);
    icon.addPixmap(drawNavPixmap(type, QColor("#ffffff")), QIcon::Normal, QIcon::On);
    icon.addPixmap(drawNavPixmap(type, QColor("#94a3b8")), QIcon::Disabled, QIcon::Off);
    return icon;
}

QIcon makeLogoutIcon()
{
    QPixmap pixmap(24, 24);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor("#ffffff"), 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(QRectF(5, 5, 10, 14), 2, 2);
    painter.drawLine(QPointF(12, 12), QPointF(20, 12));
    painter.drawLine(QPointF(17, 9), QPointF(20, 12));
    painter.drawLine(QPointF(17, 15), QPointF(20, 12));

    return QIcon(pixmap);
}

class HorizontalSideTabBar : public QTabBar
{
public:
    explicit HorizontalSideTabBar(QWidget* parent = nullptr)
        : QTabBar(parent)
    {
    }

protected:
    QSize tabSizeHint(int index) const override
    {
        const QSize baseSize = QTabBar::tabSizeHint(index);
        return QSize(qMax(184, baseSize.width() + 50), 50);
    }

    void paintEvent(QPaintEvent* event) override
    {
        Q_UNUSED(event);

        {
            QPainter backgroundPainter(this);
            backgroundPainter.fillRect(rect(), QColor("#ffffff"));
            backgroundPainter.setRenderHint(QPainter::Antialiasing);
            backgroundPainter.setPen(QPen(QColor(37, 99, 235, 8), 1.0));

            const int lastTabBottom = count() > 0 ? tabRect(count() - 1).bottom() + 32 : 0;
            const int patternTop = qMax(lastTabBottom, height() - 220);
            for (int y = patternTop; y < height(); y += 46) {
                backgroundPainter.drawLine(QPointF(28, y), QPointF(width() - 28, y));
                for (int x = 42; x < width() - 48; x += 48) {
                    backgroundPainter.drawRoundedRect(QRectF(x, y + 9, 28, 18), 3, 3);
                }
            }
        }

        QStylePainter painter(this);
        for (int index = 0; index < count(); ++index) {
            QStyleOptionTab option;
            initStyleOption(&option, index);
            option.shape = QTabBar::RoundedWest;
            painter.drawControl(QStyle::CE_TabBarTabShape, option);

            const bool selected = option.state.testFlag(QStyle::State_Selected);
            const bool hovered = option.state.testFlag(QStyle::State_MouseOver);
            painter.save();
            painter.setRenderHint(QPainter::Antialiasing);
            const QRectF pillRect = option.rect.adjusted(10, 5, -10, -5);
            if (selected) {
                painter.setPen(Qt::NoPen);
                painter.setBrush(QColor("#2563eb"));
                painter.drawRoundedRect(pillRect, 12, 12);
                painter.setBrush(QColor("#93c5fd"));
                painter.drawRoundedRect(QRectF(pillRect.left() + 8, pillRect.top() + 10, 4, pillRect.height() - 20), 2, 2);
            } else if (hovered) {
                painter.setPen(Qt::NoPen);
                painter.setBrush(QColor("#eff6ff"));
                painter.drawRoundedRect(pillRect, 12, 12);
            }
            painter.restore();

            const QRect contentRect = option.rect.adjusted(16, 0, -12, 0);
            const QSize iconSz = iconSize();
            const QRect iconRect(
                contentRect.left(),
                contentRect.center().y() - iconSz.height() / 2,
                iconSz.width(),
                iconSz.height()
                );
            const QRect textRect = contentRect.adjusted(iconSz.width() + 10, 0, 0, 0);

            const bool enabled = option.state.testFlag(QStyle::State_Enabled);
            const QIcon::Mode mode = enabled ? QIcon::Normal : QIcon::Disabled;
            const QIcon::State state = selected ? QIcon::On : QIcon::Off;
            tabIcon(index).paint(&painter, iconRect, Qt::AlignCenter, mode, state);

            QFont textFont = painter.font();
            textFont.setWeight(selected ? QFont::DemiBold : QFont::Medium);
            painter.setFont(textFont);
            painter.setPen(selected ? QColor("#ffffff") : (hovered ? QColor("#2563eb") : QColor("#475569")));
            painter.drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, tabText(index));
        }
    }
};

class SideNavigationTabWidget : public QTabWidget
{
public:
    explicit SideNavigationTabWidget(QWidget* parent = nullptr)
        : QTabWidget(parent)
    {
        setTabBar(new HorizontalSideTabBar(this));
    }
};

class AppTitleBar : public QWidget
{
public:
    explicit AppTitleBar(QTabWidget* tabWidget, QWidget* parent = nullptr)
        : QWidget(parent)
        , m_tabWidget(tabWidget)
    {
        setObjectName("appTitleBar");
        setFixedHeight(44);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

        auto* brandIcon = new QLabel(this);
        brandIcon->setObjectName("windowBrandIcon");
        brandIcon->setFixedSize(24, 24);
        brandIcon->setAttribute(Qt::WA_TransparentForMouseEvents);

        QPixmap iconPixmap(24, 24);
        iconPixmap.fill(Qt::transparent);
        QPainter iconPainter(&iconPixmap);
        iconPainter.setRenderHint(QPainter::Antialiasing);
        iconPainter.setPen(QPen(QColor("#2563eb"), 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        iconPainter.setBrush(QColor("#eff6ff"));
        iconPainter.drawRoundedRect(QRectF(4, 5, 16, 14), 3, 3);
        iconPainter.drawLine(QPointF(8, 9), QPointF(16, 9));
        iconPainter.drawLine(QPointF(8, 13), QPointF(16, 13));
        iconPainter.drawLine(QPointF(8, 17), QPointF(13, 17));
        iconPainter.end();
        brandIcon->setPixmap(iconPixmap);

        auto* titleLabel = new QLabel(QString::fromUtf8("物流仓储管理系统"), this);
        titleLabel->setObjectName("windowTitleLabel");
        titleLabel->setAttribute(Qt::WA_TransparentForMouseEvents);

        m_pageLabel = new QLabel(this);
        m_pageLabel->setObjectName("windowPageLabel");
        m_pageLabel->setAttribute(Qt::WA_TransparentForMouseEvents);

        auto* minimizeButton = createControlButton("-", "最小化窗口");
        m_maximizeButton = createControlButton("□", "最大化窗口");
        auto* closeButton = createControlButton("×", "关闭窗口");
        closeButton->setObjectName("windowCloseButton");

        auto* layout = new QHBoxLayout(this);
        layout->setContentsMargins(16, 0, 12, 0);
        layout->setSpacing(8);
        layout->addWidget(brandIcon);
        layout->addWidget(titleLabel);
        layout->addWidget(m_pageLabel);
        layout->addStretch();
        layout->addWidget(minimizeButton);
        layout->addWidget(m_maximizeButton);
        layout->addWidget(closeButton);

        connect(minimizeButton, &QPushButton::clicked, this, [this]() {
            if (auto* targetWindow = window()) {
                targetWindow->showMinimized();
            }
        });

        connect(m_maximizeButton, &QPushButton::clicked, this, [this]() {
            toggleMaximized();
        });

        connect(closeButton, &QPushButton::clicked, this, [this]() {
            if (auto* targetWindow = window()) {
                targetWindow->close();
            }
        });

        connect(tabWidget, &QTabWidget::currentChanged, this, [this](int index) {
            updateCurrentPage(index);
        });
        updateCurrentPage(tabWidget->currentIndex());
    }

protected:
    void mouseDoubleClickEvent(QMouseEvent* event) override
    {
        if (event->button() == Qt::LeftButton) {
            toggleMaximized();
            event->accept();
            return;
        }

        QWidget::mouseDoubleClickEvent(event);
    }

    void mousePressEvent(QMouseEvent* event) override
    {
        if (event->button() == Qt::LeftButton) {
            if (auto* handle = window()->windowHandle()) {
                handle->startSystemMove();
                event->accept();
                return;
            }
        }

        QWidget::mousePressEvent(event);
    }

private:
    QPushButton* createControlButton(const QString& text, const QString& tooltip)
    {
        auto* button = new QPushButton(text, this);
        button->setObjectName("windowControlButton");
        button->setToolTip(tooltip);
        button->setFixedSize(38, 30);
        button->setFocusPolicy(Qt::NoFocus);
        return button;
    }

    void toggleMaximized()
    {
        if (auto* targetWindow = window()) {
            if (targetWindow->isMaximized()) {
                targetWindow->showNormal();
                m_maximizeButton->setText("□");
                m_maximizeButton->setToolTip("最大化窗口");
            } else {
                targetWindow->showMaximized();
                m_maximizeButton->setText("❐");
                m_maximizeButton->setToolTip("还原窗口");
            }
        }
    }

    void updateCurrentPage(int index)
    {
        if (!m_tabWidget || index < 0) {
            m_pageLabel->clear();
            return;
        }

        m_pageLabel->setText(QString(" / %1").arg(m_tabWidget->tabText(index)));
    }

    QTabWidget* m_tabWidget = nullptr;
    QLabel* m_pageLabel = nullptr;
    QPushButton* m_maximizeButton = nullptr;
};

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setWindowFlags(Qt::FramelessWindowHint | Qt::Window);
    setWindowTitle(QString::fromUtf8("物流仓储管理系统"));
    setMinimumSize(1180, 720);

    qApp->setStyleSheet(
        "QMainWindow, QWidget {"
        "  font-family: 'Microsoft YaHei UI', 'Microsoft YaHei', Arial;"
        "  font-size: 14px;"
        "  color: #1e293b;"
        "}"
        "QMainWindow { background: #f8fafc; }"
        "QWidget#appShell {"
        "  background: #f8fafc;"
        "}"
        "QWidget#appTitleBar {"
        "  background: #f8fafc;"
        "  border-bottom: 1px solid #e2e8f0;"
        "}"
        "QLabel#windowTitleLabel {"
        "  color: #1e293b;"
        "  font-size: 14px;"
        "  font-weight: 700;"
        "}"
        "QLabel#windowPageLabel {"
        "  color: #64748b;"
        "  font-size: 13px;"
        "  font-weight: 500;"
        "}"
        "QPushButton#windowControlButton, QPushButton#windowCloseButton {"
        "  min-width: 38px;"
        "  max-width: 38px;"
        "  min-height: 30px;"
        "  max-height: 30px;"
        "  padding: 0;"
        "  border: none;"
        "  border-radius: 8px;"
        "  background: transparent;"
        "  color: #475569;"
        "  font-size: 15px;"
        "  font-weight: 600;"
        "}"
        "QPushButton#windowControlButton:hover {"
        "  background: #e2e8f0;"
        "  color: #1e293b;"
        "}"
        "QPushButton#windowControlButton:pressed {"
        "  background: #cbd5e1;"
        "}"
        "QPushButton#windowCloseButton:hover {"
        "  background: #fee2e2;"
        "  color: #dc2626;"
        "}"
        "QPushButton#windowCloseButton:pressed {"
        "  background: #fecaca;"
        "}"
        "QScrollArea {"
        "  border: none;"
        "  background: transparent;"
        "}"
        "QScrollArea > QWidget > QWidget {"
        "  background: #f8fafc;"
        "}"
        "QTabWidget::pane {"
        "  border: none;"
        "  background: #f8fafc;"
        "  left: 0;"
        "}"
        "QTabBar {"
        "  background: #ffffff;"
        "}"
        "QTabBar::tab {"
        "  min-width: 150px;"
        "  min-height: 34px;"
        "  padding: 8px 14px;"
        "  margin: 5px 10px 5px 10px;"
        "  border: none;"
        "  border-radius: 12px;"
        "  background: transparent;"
        "  color: #475569;"
        "  font-weight: 600;"
        "}"
        "QTabBar::tab:hover {"
        "  background: #eff6ff;"
        "  color: #2563eb;"
        "}"
        "QTabBar::tab:selected {"
        "  background: transparent;"
        "  color: #ffffff;"
        "  font-weight: 700;"
        "}"
        "QTabBar::tab:selected:hover { background: transparent; color: #ffffff; }"
        "QPushButton {"
        "  min-height: 32px;"
        "  padding: 5px 14px;"
        "  border: 1px solid #cbd5e1;"
        "  border-radius: 8px;"
        "  background: #ffffff;"
        "  color: #475569;"
        "}"
        "QPushButton:hover { background: #f1f5f9; border-color: #94a3b8; }"
        "QPushButton:pressed { background: #e2e8f0; }"
        "QPushButton:disabled { color: #94a3b8; background: #f1f5f9; }"
        "QPushButton#statusLogoutButton {"
        "  min-height: 30px;"
        "  padding: 5px 14px;"
        "  border: 1px solid #2563eb;"
        "  border-radius: 8px;"
        "  background: #2563eb;"
        "  color: #ffffff;"
        "  font-weight: 600;"
        "}"
        "QPushButton#statusLogoutButton:hover { background: #1d4ed8; border-color: #1d4ed8; }"
        "QPushButton#statusLogoutButton:pressed { background: #1e40af; border-color: #1e40af; padding-top: 6px; }"
        "QLineEdit, QComboBox, QSpinBox, QDateEdit {"
        "  min-height: 32px;"
        "  padding: 3px 9px;"
        "  border: 1px solid #cbd5e1;"
        "  border-radius: 8px;"
        "  background: #ffffff;"
        "}"
        "QLineEdit:focus, QComboBox:focus, QSpinBox:focus {"
        "  border-color: #2563eb;"
        "}"
        "QTableWidget, QTableView {"
        "  gridline-color: #eef2f7;"
        "  selection-background-color: #dbeafe;"
        "  selection-color: #1e293b;"
        "  alternate-background-color: #f8fafc;"
        "  background: #ffffff;"
        "  border: 1px solid #e2e8f0;"
        "  border-radius: 8px;"
        "}"
        "QTableWidget::item, QTableView::item { padding: 6px 8px; }"
        "QTableWidget::item:hover, QTableView::item:hover { background: #eff6ff; }"
        "QHeaderView::section {"
        "  padding: 8px 9px;"
        "  border: none;"
        "  border-right: 1px solid #dbeafe;"
        "  background: #eff6ff;"
        "  color: #334155;"
        "  font-weight: 700;"
        "}"
        "QScrollBar:vertical { width: 8px; background: #f8fafc; margin: 2px; }"
        "QScrollBar::handle:vertical { background: #cbd5e1; border-radius: 4px; min-height: 28px; }"
        "QScrollBar::handle:vertical:hover { background: #94a3b8; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"
        "QScrollBar:horizontal { height: 8px; background: #f8fafc; margin: 2px; }"
        "QScrollBar::handle:horizontal { background: #cbd5e1; border-radius: 4px; min-width: 28px; }"
        "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }"
        "}"
        "QStatusBar {"
        "  background: #ffffff;"
        "  border-top: 1px solid #e2e8f0;"
        "  padding: 4px 10px;"
        "  color: #475569;"
        "}"
        "QStatusBar QLabel#statusPrimary { color: #334155; font-weight: 600; padding: 0 8px; }"
        "QStatusBar QLabel#statusMuted { color: #94a3b8; padding: 0 8px; }"
        );

    qDebug() << "Available SQL drivers:" << QSqlDatabase::drivers();

    const DatabaseConfig dbConfig = AppConfig::database();
    bool ok = DatabaseManager::instance().connect(
        dbConfig.host,
        dbConfig.port,
        dbConfig.databaseName,
        dbConfig.user,
        dbConfig.password
        );

    if (ok) {
        UserDAO userDao;
        QString userError;
        if (!userDao.ensureTable(&userError)) {
            QMessageBox::warning(this, "用户表初始化失败", userError);
            QTimer::singleShot(0, this, &QWidget::close);
            return;
        }

        LoginDialog loginDialog(this);
        if (loginDialog.exec() != QDialog::Accepted) {
            QTimer::singleShot(0, this, &QWidget::close);
            return;
        }

        const UserRecord currentUser = loginDialog.currentUser();
        UserSession::setCurrentUser(currentUser.username, currentUser.role);

        LogDAO logDao;
        QString logSchemaError;
        if (!logDao.ensureSchema(&logSchemaError)) {
            QMessageBox::warning(this, "日志表升级失败", logSchemaError);
            QTimer::singleShot(0, this, &QWidget::close);
            return;
        }

        auto* tabWidget = new SideNavigationTabWidget(this);
        tabWidget->setTabPosition(QTabWidget::West);
        tabWidget->setIconSize(QSize(18, 18));
        tabWidget->setUsesScrollButtons(true);
        tabWidget->setElideMode(Qt::ElideNone);
        tabWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

        auto* dashboardWidget = new DashboardWidget(this);
        auto* productWidget = new ProductWidget(this);
        auto* inventoryWidget = new InventoryWidget(this);
        auto* heatmapWidget = new HeatmapWidget(this);
        auto* locationWidget = new LocationWidget(this);
        auto* orderWidget = new OrderWidget(this);
        auto* rfidWidget = new RfidSimulatorWidget(this);
        auto* logWidget = new LogWidget(this);
        auto* userWidget = new UserWidget(this);
        auto* reportWidget = new ReportWidget(this);
        auto* aboutWidget = new AboutWidget(this);

        productWidget->setPermissionRole(UserSession::role());
        orderWidget->setPermissionRole(UserSession::role());
        rfidWidget->setPermissionRole(UserSession::role());
        locationWidget->setPermissionRole(UserSession::role());
        userWidget->setPermissionRole(UserSession::role());

        auto makePage = [](QWidget* content) {
            auto* scrollArea = new QScrollArea;
            scrollArea->setWidgetResizable(true);
            scrollArea->setFrameShape(QFrame::NoFrame);
            scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
            scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
            scrollArea->setWidget(content);
            scrollArea->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            return scrollArea;
        };

        auto* dashboardPage = makePage(dashboardWidget);
        auto* productPage = makePage(productWidget);
        auto* inventoryPage = makePage(inventoryWidget);
        auto* locationPage = makePage(locationWidget);
        auto* heatmapPage = makePage(heatmapWidget);
        auto* orderPage = makePage(orderWidget);
        auto* rfidPage = makePage(rfidWidget);
        auto* logPage = makePage(logWidget);
        auto* userPage = makePage(userWidget);
        auto* reportPage = makePage(reportWidget);
        auto* aboutPage = makePage(aboutWidget);

        tabWidget->addTab(dashboardPage, makeNavIcon(NavIconType::Dashboard), "首页概览");
        tabWidget->addTab(productPage, makeNavIcon(NavIconType::Product), "商品管理");
        tabWidget->addTab(inventoryPage, makeNavIcon(NavIconType::Inventory), "库存管理");
        tabWidget->addTab(locationPage, makeNavIcon(NavIconType::Location), "库位管理");
        tabWidget->addTab(heatmapPage, makeNavIcon(NavIconType::Heatmap), "仓库热力图");
        tabWidget->addTab(orderPage, makeNavIcon(NavIconType::Order), "订单管理");
        tabWidget->addTab(rfidPage, makeNavIcon(NavIconType::Rfid), "RFID模拟");
        tabWidget->addTab(logPage, makeNavIcon(NavIconType::Log), "操作日志");
        tabWidget->addTab(userPage, makeNavIcon(NavIconType::User), "用户管理");
        tabWidget->addTab(reportPage, makeNavIcon(NavIconType::Report), "统计报表");
        tabWidget->addTab(aboutPage, makeNavIcon(NavIconType::About), "关于系统");

        connect(rfidWidget, &RfidSimulatorWidget::inventoryChanged,
                inventoryWidget, &InventoryWidget::refreshData);

        connect(rfidWidget, &RfidSimulatorWidget::inventoryChanged,
                heatmapWidget, &HeatmapWidget::refreshData);

        connect(rfidWidget, &RfidSimulatorWidget::inventoryChanged,
                logWidget, &LogWidget::refreshData);

        connect(rfidWidget, &RfidSimulatorWidget::inventoryChanged,
                dashboardWidget, &DashboardWidget::refreshData);

        connect(rfidWidget, &RfidSimulatorWidget::inventoryChanged,
                reportWidget, &ReportWidget::refreshData);

        connect(orderWidget, &OrderWidget::inventoryChanged,
                inventoryWidget, &InventoryWidget::refreshData);

        connect(orderWidget, &OrderWidget::inventoryChanged,
                heatmapWidget, &HeatmapWidget::refreshData);

        connect(orderWidget, &OrderWidget::inventoryChanged,
                logWidget, &LogWidget::refreshData);

        connect(orderWidget, &OrderWidget::inventoryChanged,
                dashboardWidget, &DashboardWidget::refreshData);

        connect(orderWidget, &OrderWidget::inventoryChanged,
                reportWidget, &ReportWidget::refreshData);

        connect(locationWidget, &LocationWidget::locationsChanged,
                inventoryWidget, &InventoryWidget::refreshData);

        connect(locationWidget, &LocationWidget::locationsChanged,
                heatmapWidget, &HeatmapWidget::refreshData);

        connect(locationWidget, &LocationWidget::locationsChanged,
                dashboardWidget, &DashboardWidget::refreshData);

        connect(locationWidget, &LocationWidget::locationsChanged,
                reportWidget, &ReportWidget::refreshData);

        connect(dashboardWidget, &DashboardWidget::lowStockClicked,
                this, [tabWidget, inventoryWidget, inventoryPage]() {
                    inventoryWidget->showLowStockOnly();
                    tabWidget->setCurrentWidget(inventoryPage);
                });

        connect(heatmapWidget, &HeatmapWidget::locationClicked,
                this, [tabWidget, inventoryWidget, inventoryPage](const QString& location) {
                    inventoryWidget->showLocation(location);
                    tabWidget->setCurrentWidget(inventoryPage);
                });

        auto* appShell = new QWidget(this);
        appShell->setObjectName("appShell");
        auto* shellLayout = new QVBoxLayout(appShell);
        shellLayout->setContentsMargins(0, 0, 0, 0);
        shellLayout->setSpacing(0);
        shellLayout->addWidget(new AppTitleBar(tabWidget, appShell));
        shellLayout->addWidget(tabWidget, 1);

        setCentralWidget(appShell);

        auto* dbStatusLabel = new QLabel("数据库：已连接 " + dbConfig.databaseName, this);
        dbStatusLabel->setObjectName("statusPrimary");
        auto* userStatusLabel = new QLabel(
            QString("当前用户：%1（%2）").arg(UserSession::username(), UserSession::role()),
            this
            );
        userStatusLabel->setObjectName("statusPrimary");
        auto* threadStatusLabel = new QLabel(this);
        threadStatusLabel->setObjectName("statusMuted");
        auto* timeStatusLabel = new QLabel(this);
        timeStatusLabel->setObjectName("statusMuted");
        auto* logoutButton = new QPushButton("退出登录", this);
        logoutButton->setObjectName("statusLogoutButton");
        logoutButton->setIcon(makeLogoutIcon());
        logoutButton->setToolTip("退出当前账号并返回登录页");

        statusBar()->addWidget(dbStatusLabel);
        statusBar()->addWidget(userStatusLabel);
        statusBar()->addPermanentWidget(logoutButton);
        statusBar()->addPermanentWidget(threadStatusLabel);
        statusBar()->addPermanentWidget(timeStatusLabel);

        connect(logoutButton, &QPushButton::clicked, this, [this]() {
            const int result = QMessageBox::question(
                this,
                "退出登录",
                "确定要退出当前账号并返回登录页吗？",
                QMessageBox::Yes | QMessageBox::No,
                QMessageBox::No
                );

            if (result != QMessageBox::Yes) {
                return;
            }

            UserSession::clear();
            hide();

            auto* nextWindow = new MainWindow();
            nextWindow->setAttribute(Qt::WA_DeleteOnClose);
            nextWindow->show();
            close();
        });

        auto refreshStatusBar = [threadStatusLabel, timeStatusLabel]() {
            threadStatusLabel->setText(QString("后台处理：%1/%2")
                                           .arg(QThreadPool::globalInstance()->activeThreadCount())
                                           .arg(QThreadPool::globalInstance()->maxThreadCount()));
            timeStatusLabel->setText(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));
        };

        auto* statusTimer = new QTimer(this);
        connect(statusTimer, &QTimer::timeout, this, refreshStatusBar);
        statusTimer->start(1000);
        refreshStatusBar();
    } else {
        QMessageBox::warning(this, "数据库连接失败",
                             DatabaseManager::instance().lastError());
    }
}

MainWindow::~MainWindow()
{
    delete ui;
}

bool MainWindow::nativeEvent(const QByteArray& eventType, void* message, qintptr* result)
{
#ifdef Q_OS_WIN
    Q_UNUSED(eventType);

    MSG* msg = static_cast<MSG*>(message);
    if (msg && msg->message == WM_NCHITTEST && !isMaximized()) {
        const LONG border = 8;
        RECT windowRect;
        GetWindowRect(reinterpret_cast<HWND>(winId()), &windowRect);

        const LONG x = GET_X_LPARAM(msg->lParam);
        const LONG y = GET_Y_LPARAM(msg->lParam);
        const bool onLeft = x >= windowRect.left && x < windowRect.left + border;
        const bool onRight = x <= windowRect.right && x > windowRect.right - border;
        const bool onTop = y >= windowRect.top && y < windowRect.top + border;
        const bool onBottom = y <= windowRect.bottom && y > windowRect.bottom - border;

        if (onTop && onLeft) {
            *result = HTTOPLEFT;
            return true;
        }
        if (onTop && onRight) {
            *result = HTTOPRIGHT;
            return true;
        }
        if (onBottom && onLeft) {
            *result = HTBOTTOMLEFT;
            return true;
        }
        if (onBottom && onRight) {
            *result = HTBOTTOMRIGHT;
            return true;
        }
        if (onLeft) {
            *result = HTLEFT;
            return true;
        }
        if (onRight) {
            *result = HTRIGHT;
            return true;
        }
        if (onTop) {
            *result = HTTOP;
            return true;
        }
        if (onBottom) {
            *result = HTBOTTOM;
            return true;
        }
    }
#else
    Q_UNUSED(eventType);
    Q_UNUSED(message);
    Q_UNUSED(result);
#endif

    return QMainWindow::nativeEvent(eventType, message, result);
}
