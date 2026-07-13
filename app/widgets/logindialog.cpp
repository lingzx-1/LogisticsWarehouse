#include "logindialog.h"

#include <QDialogButtonBox>
#include <QEvent>
#include <QFormLayout>
#include <QFont>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QLinearGradient>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>
#include <QPushButton>
#include <QPropertyAnimation>
#include <QSizePolicy>
#include <QShowEvent>
#include <QStyle>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

namespace {

enum class LoginIconType
{
    Warehouse,
    User,
    Lock,
    Shield,
    Box,
    Eye,
    Login,
    Close
};

QIcon makeLineIcon(LoginIconType type, const QColor& color = QColor("#55706b"))
{
    QPixmap pixmap(28, 28);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    QPen pen(color, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    switch (type) {
    case LoginIconType::Warehouse:
        painter.drawRect(QRectF(5, 11, 18, 12));
        painter.drawLine(QPointF(5, 11), QPointF(14, 5));
        painter.drawLine(QPointF(14, 5), QPointF(23, 11));
        painter.drawLine(QPointF(9, 16), QPointF(19, 16));
        painter.drawLine(QPointF(9, 20), QPointF(19, 20));
        break;
    case LoginIconType::User:
        painter.drawEllipse(QRectF(10, 5, 8, 8));
        painter.drawArc(QRectF(6, 13, 16, 12), 20 * 16, 140 * 16);
        break;
    case LoginIconType::Lock:
        painter.drawRoundedRect(QRectF(7, 12, 14, 10), 2, 2);
        painter.drawArc(QRectF(9, 6, 10, 12), 0, 180 * 16);
        painter.drawPoint(QPointF(14, 17));
        break;
    case LoginIconType::Shield:
        painter.drawPath([] {
            QPainterPath path;
            path.moveTo(14, 4);
            path.lineTo(22, 8);
            path.lineTo(20, 18);
            path.lineTo(14, 24);
            path.lineTo(8, 18);
            path.lineTo(6, 8);
            path.closeSubpath();
            return path;
        }());
        painter.drawLine(QPointF(10, 14), QPointF(13, 17));
        painter.drawLine(QPointF(13, 17), QPointF(18, 11));
        break;
    case LoginIconType::Box:
        painter.drawRect(QRectF(6, 8, 16, 14));
        painter.drawLine(QPointF(6, 12), QPointF(14, 16));
        painter.drawLine(QPointF(22, 12), QPointF(14, 16));
        painter.drawLine(QPointF(14, 16), QPointF(14, 22));
        break;
    case LoginIconType::Eye:
        painter.drawEllipse(QRectF(11, 11, 6, 6));
        painter.drawPath([] {
            QPainterPath path;
            path.moveTo(4, 14);
            path.cubicTo(8, 8, 20, 8, 24, 14);
            path.cubicTo(20, 20, 8, 20, 4, 14);
            return path;
        }());
        break;
    case LoginIconType::Login:
        painter.drawLine(QPointF(5, 14), QPointF(17, 14));
        painter.drawLine(QPointF(13, 10), QPointF(17, 14));
        painter.drawLine(QPointF(13, 18), QPointF(17, 14));
        painter.drawRoundedRect(QRectF(10, 6, 13, 16), 2, 2);
        break;
    case LoginIconType::Close:
        painter.drawLine(QPointF(9, 9), QPointF(19, 19));
        painter.drawLine(QPointF(19, 9), QPointF(9, 19));
        break;
    }

    return QIcon(pixmap);
}

class BrandPanel : public QFrame
{
public:
    explicit BrandPanel(QWidget* parent = nullptr)
        : QFrame(parent)
    {
        setAttribute(Qt::WA_StyledBackground, false);
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        const QRectF panelRect = rect().adjusted(0.5, 0.5, -0.5, -0.5);
        QPainterPath panelPath;
        panelPath.addRoundedRect(panelRect, 18, 18);

        QLinearGradient gradient(panelRect.topLeft(), panelRect.bottomRight());
        gradient.setColorAt(0.0, QColor("#eff6ff"));
        gradient.setColorAt(1.0, QColor("#dbeafe"));
        painter.fillPath(panelPath, gradient);

        painter.save();
        painter.setClipPath(panelPath);
        QPen patternPen(QColor(37, 99, 235, 26), 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        patternPen.setColor(QColor(37, 99, 235, 22));
        painter.setPen(patternPen);
        painter.setBrush(Qt::NoBrush);

        for (int y = 96; y < height(); y += 68) {
            painter.drawLine(QPointF(28, y), QPointF(width() - 28, y));
            painter.drawLine(QPointF(42, y - 24), QPointF(42, y + 26));
            painter.drawLine(QPointF(width() - 42, y - 24), QPointF(width() - 42, y + 26));
            for (int x = 56; x < width() - 64; x += 44) {
                painter.drawRoundedRect(QRectF(x, y - 20, 30, 22), 3, 3);
            }
        }

        painter.setPen(QPen(QColor(37, 99, 235, 18), 1));
        for (int x = 20; x < width(); x += 30) {
            painter.drawLine(QPointF(x, 0), QPointF(x - 110, height()));
        }
        painter.restore();
    }
};

} // namespace

LoginDialog::LoginDialog(QWidget* parent)
    : QDialog(parent)
{
    setupUi();
}

UserRecord LoginDialog::currentUser() const
{
    return m_currentUser;
}

void LoginDialog::showEvent(QShowEvent* event)
{
    QDialog::showEvent(event);

    auto* fadeAnimation = new QPropertyAnimation(this, "windowOpacity", this);
    fadeAnimation->setStartValue(0.0);
    fadeAnimation->setEndValue(1.0);
    fadeAnimation->setDuration(220);
    fadeAnimation->setEasingCurve(QEasingCurve::OutCubic);
    fadeAnimation->start(QAbstractAnimation::DeleteWhenStopped);
}

bool LoginDialog::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_usernameEdit || watched == m_passwordEdit) {
        if (event->type() == QEvent::Resize) {
            positionClearButtons();
        } else if (event->type() == QEvent::FocusIn || event->type() == QEvent::FocusOut) {
            auto* edit = qobject_cast<QLineEdit*>(watched);
            if (edit) {
                edit->setProperty("activeInput", event->type() == QEvent::FocusIn);
                edit->style()->unpolish(edit);
                edit->style()->polish(edit);
            }
        }
    }

    return QDialog::eventFilter(watched, event);
}

void LoginDialog::mousePressEvent(QMouseEvent* event)
{
    const QPoint usernamePos = m_usernameEdit->mapFrom(this, event->position().toPoint());
    const QPoint passwordPos = m_passwordEdit->mapFrom(this, event->position().toPoint());
    const bool clickedUsername = m_usernameEdit->rect().contains(usernamePos);
    const bool clickedPassword = m_passwordEdit->rect().contains(passwordPos);

    if (!clickedUsername && !clickedPassword && m_focusSink) {
        m_focusSink->setFocus(Qt::MouseFocusReason);
    }

    QDialog::mousePressEvent(event);
}

void LoginDialog::positionClearButtons()
{
    auto placeButton = [](QLineEdit* edit, QToolButton* button) {
        if (!edit || !button) {
            return;
        }

        const int x = edit->width() - button->width() - 10;
        const int y = (edit->height() - button->height()) / 2;
        button->move(x, y);
        button->raise();
    };

    placeButton(m_usernameEdit, m_usernameClearButton);
    placeButton(m_passwordEdit, m_passwordClearButton);
}

void LoginDialog::showError(const QString& message)
{
    m_errorLabel->setText(message);
    m_errorLabel->show();

    auto* opacityEffect = new QGraphicsOpacityEffect(m_errorLabel);
    opacityEffect->setOpacity(0.0);
    m_errorLabel->setGraphicsEffect(opacityEffect);

    auto* fadeAnimation = new QPropertyAnimation(opacityEffect, "opacity", m_errorLabel);
    fadeAnimation->setStartValue(0.0);
    fadeAnimation->setEndValue(1.0);
    fadeAnimation->setDuration(180);
    fadeAnimation->setEasingCurve(QEasingCurve::OutCubic);
    connect(fadeAnimation, &QPropertyAnimation::finished, m_errorLabel, [this, opacityEffect]() {
        m_errorLabel->setGraphicsEffect(nullptr);
        opacityEffect->deleteLater();
    });
    fadeAnimation->start(QAbstractAnimation::DeleteWhenStopped);
}

void LoginDialog::setupUi()
{
    setWindowTitle("系统登录");
    setWindowFlags(Qt::Window |
                   Qt::WindowMinimizeButtonHint |
                   Qt::WindowMaximizeButtonHint |
                   Qt::WindowCloseButtonHint);
    setWindowModality(Qt::ApplicationModal);
    setMinimumSize(820, 460);
    setSizeGripEnabled(true);
    resize(820, 460);
    setWindowOpacity(0.0);
    setStyleSheet(
        "QDialog {"
        "  background: #f8fafc;"
        "  font-family: 'Microsoft YaHei UI', 'Microsoft YaHei', Arial;"
        "  color: #1f2937;"
        "}"
        "QFrame#loginPanel {"
        "  background: #ffffff;"
        "  border-radius: 18px;"
        "}"
        "QLabel#brandTitle { color: #1e3a8a; font-size: 23px; font-weight: 700; }"
        "QLabel#brandSubtitle { color: #475569; font-size: 13px; }"
        "QLabel#featureLabel { color: #94a3b8; font-size: 13px; }"
        "QLabel#sectionTitle { color: #1e293b; font-size: 24px; font-weight: 700; }"
        "QLabel#sectionHint { color: #94a3b8; font-size: 13px; }"
        "QLabel#fieldLabel { color: #475569; font-size: 13px; font-weight: 600; }"
        "QLabel#adminHint { color: #94a3b8; font-size: 12px; }"
        "QLineEdit {"
        "  min-height: 48px;"
        "  max-height: 48px;"
        "  padding: 4px 13px;"
        "  border: 1px solid #cbd5e1;"
        "  border-radius: 10px;"
        "  background: #f7fafb;"
        "  font-size: 14px;"
        "}"
        "QLineEdit:focus, QLineEdit[activeInput=\"true\"] { border-color: #2563eb; background: #ffffff; }"
        "QToolButton#inputClearButton {"
        "  min-width: 24px;"
        "  max-width: 24px;"
        "  min-height: 24px;"
        "  max-height: 24px;"
        "  padding: 0;"
        "  border: none;"
        "  border-radius: 12px;"
        "  background: transparent;"
        "}"
        "QToolButton#inputClearButton:hover { background: #e2e8f0; }"
        "QToolButton#inputClearButton:pressed { background: #cbd5e1; }"
        "QPushButton {"
        "  min-height: 48px;"
        "  max-height: 48px;"
        "  padding: 5px 15px;"
        "  border: 1px solid #cbd5e1;"
        "  border-radius: 10px;"
        "  background: #ffffff;"
        "  color: #475569;"
        "}"
        "QPushButton:hover { background: #f1f5f9; border-color: #94a3b8; }"
        "QPushButton#primaryButton {"
        "  min-height: 48px;"
        "  max-height: 48px;"
        "  background: #2563eb;"
        "  color: #ffffff;"
        "  border: 1px solid #2563eb;"
        "  font-size: 15px;"
        "  font-weight: 700;"
        "}"
        "QPushButton#primaryButton:hover { background: #1d4ed8; border-color: #1d4ed8; }"
        "QPushButton#exitButton { color: #697789; }"
        "QPushButton#exitButton:hover { background: #f3f5f7; border-color: #c4ccd5; color: #536171; }"
        "QPushButton#demoButton { text-align: left; padding-left: 12px; }"
        "QPushButton#demoButton:checked {"
        "  background: #dbeafe;"
        "  border-color: #2563eb;"
        "  color: #2563eb;"
        "  font-weight: 700;"
        "}"
        "QPushButton#demoButton:checked:hover { background: #bfdbfe; }"
        "QLabel#errorLabel {"
        "  color: #b91c1c;"
        "  background: #fff1f1;"
        "  border: 1px solid #ffd1d1;"
        "  border-radius: 10px;"
        "  padding: 8px 10px;"
        "}"
        );

    auto* brandPanel = new BrandPanel(this);
    brandPanel->setObjectName("brandPanel");
    brandPanel->setFocusPolicy(Qt::StrongFocus);
    m_focusSink = brandPanel;

    auto* brandIcon = new QLabel(brandPanel);
    brandIcon->setPixmap(makeLineIcon(LoginIconType::Warehouse, QColor("#2563eb")).pixmap(58, 58));
    brandIcon->setFixedSize(64, 64);

    auto* brandTitle = new QLabel("物流仓储\n管理系统", brandPanel);
    brandTitle->setObjectName("brandTitle");

    auto* brandSubtitle = new QLabel("商品、库存、订单、RFID 与物流接口的一体化管理入口", brandPanel);
    brandSubtitle->setObjectName("brandSubtitle");
    brandSubtitle->setWordWrap(true);

    auto* featureLabel = new QLabel("MySQL 数据持久化\n\n多线程 RFID 处理\n\n模拟物流 API 对接", brandPanel);
    featureLabel->setObjectName("featureLabel");
    featureLabel->setWordWrap(true);

    auto* brandLayout = new QVBoxLayout(brandPanel);
    brandLayout->setContentsMargins(30, 38, 30, 36);
    brandLayout->addWidget(brandIcon);
    brandLayout->addSpacing(22);
    brandLayout->addWidget(brandTitle);
    brandLayout->addSpacing(14);
    brandLayout->addWidget(brandSubtitle);
    brandLayout->addStretch();
    brandLayout->addWidget(featureLabel);

    auto* loginPanel = new QFrame(this);
    loginPanel->setObjectName("loginPanel");

    auto* sectionTitle = new QLabel("欢迎登录", loginPanel);
    sectionTitle->setObjectName("sectionTitle");

    auto* sectionHint = new QLabel("请选择演示账号，或输入已有账号密码。", loginPanel);
    sectionHint->setObjectName("sectionHint");

    m_usernameEdit = new QLineEdit(this);
    m_usernameEdit->setPlaceholderText("请输入用户名");
    m_usernameEdit->addAction(makeLineIcon(LoginIconType::User), QLineEdit::LeadingPosition);
    m_usernameEdit->setFixedHeight(48);
    m_usernameEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_usernameEdit->setTextMargins(0, 0, 36, 0);
    m_usernameEdit->installEventFilter(this);
    m_usernameClearButton = new QToolButton(m_usernameEdit);
    m_usernameClearButton->setObjectName("inputClearButton");
    m_usernameClearButton->setIcon(makeLineIcon(LoginIconType::Close, QColor("#64748b")));
    m_usernameClearButton->setIconSize(QSize(16, 16));
    m_usernameClearButton->setCursor(Qt::PointingHandCursor);
    m_usernameClearButton->setToolTip("清空用户名和密码");
    m_usernameClearButton->hide();

    m_passwordEdit = new QLineEdit(this);
    m_passwordEdit->setPlaceholderText("请输入密码");
    m_passwordEdit->addAction(makeLineIcon(LoginIconType::Lock), QLineEdit::LeadingPosition);
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setFixedHeight(48);
    m_passwordEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_passwordEdit->setTextMargins(0, 0, 36, 0);
    m_passwordEdit->installEventFilter(this);
    m_passwordClearButton = new QToolButton(m_passwordEdit);
    m_passwordClearButton->setObjectName("inputClearButton");
    m_passwordClearButton->setIcon(makeLineIcon(LoginIconType::Close, QColor("#64748b")));
    m_passwordClearButton->setIconSize(QSize(16, 16));
    m_passwordClearButton->setCursor(Qt::PointingHandCursor);
    m_passwordClearButton->setToolTip("清空密码");
    m_passwordClearButton->hide();

    auto* usernameLabel = new QLabel("用户名", loginPanel);
    usernameLabel->setObjectName("fieldLabel");
    auto* passwordLabel = new QLabel("密码", loginPanel);
    passwordLabel->setObjectName("fieldLabel");

    auto* adminButton = new QPushButton("管理员", this);
    auto* operatorButton = new QPushButton("操作员", this);
    auto* viewerButton = new QPushButton("查看员", this);
    adminButton->setObjectName("demoButton");
    operatorButton->setObjectName("demoButton");
    viewerButton->setObjectName("demoButton");
    adminButton->setCheckable(true);
    operatorButton->setCheckable(true);
    viewerButton->setCheckable(true);
    adminButton->setFixedHeight(48);
    operatorButton->setFixedHeight(48);
    viewerButton->setFixedHeight(48);
    adminButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    operatorButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    viewerButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    adminButton->setIconSize(QSize(18, 18));
    operatorButton->setIconSize(QSize(18, 18));
    viewerButton->setIconSize(QSize(18, 18));
    auto refreshDemoIcons = [adminButton, operatorButton, viewerButton]() {
        const QColor neutral("#64748b");
        const QColor selected("#2563eb");
        adminButton->setIcon(makeLineIcon(LoginIconType::Shield, adminButton->isChecked() ? selected : neutral));
        operatorButton->setIcon(makeLineIcon(LoginIconType::Box, operatorButton->isChecked() ? selected : neutral));
        viewerButton->setIcon(makeLineIcon(LoginIconType::Eye, viewerButton->isChecked() ? selected : neutral));
    };
    refreshDemoIcons();

    auto* accountLayout = new QHBoxLayout;
    accountLayout->setSpacing(10);
    accountLayout->addWidget(adminButton);
    accountLayout->addWidget(operatorButton);
    accountLayout->addWidget(viewerButton);

    m_errorLabel = new QLabel(this);
    m_errorLabel->setObjectName("errorLabel");
    m_errorLabel->setWordWrap(true);
    m_errorLabel->hide();

    auto* adminHintLabel = new QLabel("没有账号？请联系管理员开通账号。", loginPanel);
    adminHintLabel->setObjectName("adminHint");
    adminHintLabel->setAlignment(Qt::AlignCenter);

    m_loginButton = new QPushButton("登录系统", this);
    m_loginButton->setObjectName("primaryButton");
    m_loginButton->setFixedHeight(48);
    m_loginButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_loginButton->setIconSize(QSize(18, 18));
    m_loginButton->setIcon(makeLineIcon(LoginIconType::Login, QColor("#ffffff")));
    auto* exitButton = new QPushButton("退出", this);
    exitButton->setObjectName("exitButton");
    exitButton->setFixedHeight(48);
    exitButton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    exitButton->setIconSize(QSize(18, 18));
    exitButton->setIcon(makeLineIcon(LoginIconType::Close, QColor("#64748b")));

    auto* buttonLayout = new QHBoxLayout;
    buttonLayout->setSpacing(12);
    buttonLayout->addWidget(exitButton);
    buttonLayout->addWidget(m_loginButton, 1);

    auto* loginLayout = new QVBoxLayout(loginPanel);
    loginLayout->setContentsMargins(48, 40, 48, 36);
    loginLayout->setSpacing(11);
    loginLayout->addWidget(sectionTitle);
    loginLayout->addWidget(sectionHint);
    loginLayout->addSpacing(16);
    loginLayout->addWidget(usernameLabel);
    loginLayout->addWidget(m_usernameEdit);
    loginLayout->addSpacing(10);
    loginLayout->addWidget(passwordLabel);
    loginLayout->addWidget(m_passwordEdit);
    loginLayout->addSpacing(18);
    auto* demoLabel = new QLabel("演示账号", loginPanel);
    demoLabel->setObjectName("fieldLabel");
    loginLayout->addWidget(demoLabel);
    loginLayout->addLayout(accountLayout);
    loginLayout->addSpacing(10);
    loginLayout->addWidget(m_errorLabel);
    loginLayout->addStretch();
    loginLayout->addWidget(adminHintLabel);
    loginLayout->addSpacing(10);
    loginLayout->addLayout(buttonLayout);

    auto* shadow = new QGraphicsDropShadowEffect(this);
    shadow->setBlurRadius(32);
    shadow->setOffset(0, 10);
    shadow->setColor(QColor(15, 23, 42, 22));
    loginPanel->setGraphicsEffect(shadow);

    auto* mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(14);
    mainLayout->addWidget(brandPanel, 3);
    mainLayout->addWidget(loginPanel, 7);

    auto selectDemoButton = [adminButton, operatorButton, viewerButton](QPushButton* selectedButton) {
        adminButton->setChecked(adminButton == selectedButton);
        operatorButton->setChecked(operatorButton == selectedButton);
        viewerButton->setChecked(viewerButton == selectedButton);
    };

    connect(adminButton, &QPushButton::clicked, this, [this, adminButton, selectDemoButton, refreshDemoIcons]() {
        selectDemoButton(adminButton);
        refreshDemoIcons();
        fillDemoAccount("admin", "admin123");
    });
    connect(operatorButton, &QPushButton::clicked, this, [this, operatorButton, selectDemoButton, refreshDemoIcons]() {
        selectDemoButton(operatorButton);
        refreshDemoIcons();
        fillDemoAccount("operator", "operator123");
    });
    connect(viewerButton, &QPushButton::clicked, this, [this, viewerButton, selectDemoButton, refreshDemoIcons]() {
        selectDemoButton(viewerButton);
        refreshDemoIcons();
        fillDemoAccount("viewer", "viewer123");
    });
    connect(m_loginButton, &QPushButton::clicked, this, [this]() {
        attemptLogin();
    });
    connect(exitButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_passwordEdit, &QLineEdit::returnPressed, this, [this]() {
        attemptLogin();
    });
    connect(m_usernameEdit, &QLineEdit::returnPressed, this, [this]() {
        m_passwordEdit->setFocus();
    });
    connect(m_usernameEdit, &QLineEdit::textChanged, this, [this](const QString& text) {
        if (m_usernameClearButton) {
            m_usernameClearButton->setVisible(!text.isEmpty());
        }
    });
    connect(m_passwordEdit, &QLineEdit::textChanged, this, [this](const QString& text) {
        if (m_passwordClearButton) {
            m_passwordClearButton->setVisible(!text.isEmpty());
        }
    });
    connect(m_usernameClearButton, &QToolButton::clicked, this, [this, adminButton, operatorButton, viewerButton, refreshDemoIcons]() {
        m_usernameEdit->clear();
        m_passwordEdit->clear();
        m_errorLabel->clear();
        m_errorLabel->hide();
        adminButton->setChecked(false);
        operatorButton->setChecked(false);
        viewerButton->setChecked(false);
        refreshDemoIcons();
        m_usernameEdit->setFocus();
    });
    connect(m_passwordClearButton, &QToolButton::clicked, this, [this]() {
        m_passwordEdit->clear();
        m_errorLabel->clear();
        m_errorLabel->hide();
        m_passwordEdit->setFocus();
    });

    QTimer::singleShot(0, this, [this]() {
        if (m_focusSink) {
            m_focusSink->setFocus(Qt::OtherFocusReason);
        }
        positionClearButtons();
    });
}

void LoginDialog::attemptLogin()
{
    const QString username = m_usernameEdit->text().trimmed();
    const QString password = m_passwordEdit->text();

    if (username.isEmpty() || password.isEmpty()) {
        showError("用户名和密码不能为空");
        return;
    }

    UserDAO dao;
    QString error;
    UserRecord user;
    if (!dao.login(username, password, &user, &error)) {
        dao.recordLogin(username, QString(), false, error);
        showError(error);
        return;
    }

    dao.recordLogin(user.username, user.role, true, "登录成功");
    m_currentUser = user;
    accept();
}

void LoginDialog::fillDemoAccount(const QString& username, const QString& password)
{
    m_usernameEdit->setText(username);
    m_passwordEdit->setText(password);
    m_errorLabel->clear();
    m_errorLabel->hide();
}
