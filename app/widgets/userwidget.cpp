#include "userwidget.h"
#include "uikit.h"
#include "../database/userdao.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QHBoxLayout>

UserWidget::UserWidget(QWidget* parent)
    : QWidget(parent)
{
    setupUi();
    refreshData();
}

void UserWidget::setPermissionRole(const QString& role)
{
    const bool admin = role == "管理员";
    const QString tip = "只有管理员可以维护用户";
    m_addButton->setEnabled(admin);
    m_roleButton->setEnabled(admin);
    m_passwordButton->setEnabled(admin);
    m_removeButton->setEnabled(admin);
    m_addButton->setToolTip(admin ? QString() : tip);
    m_roleButton->setToolTip(admin ? QString() : tip);
    m_passwordButton->setToolTip(admin ? QString() : tip);
    m_removeButton->setToolTip(admin ? QString() : tip);
}

void UserWidget::setupUi()
{
    setObjectName("userRoot");
    setStyleSheet(
        "QWidget#userRoot { background: #f8fafc; }"
        "QPushButton { min-height: 36px; padding: 5px 16px; border-radius: 8px; font-weight: 700; color: #475569; background: #ffffff; border: 1px solid #cbd5e1; }"
        "QPushButton:hover { background: #f1f5f9; border-color: #93c5fd; color: #2563eb; }"
        "QPushButton:pressed { background: #e2e8f0; border-color: #60a5fa; padding-top: 6px; }"
        "QPushButton:disabled { color: #94a3b8; background: #f1f5f9; border-color: #e2e8f0; }"
        "QTableWidget#userTable { border: 1px solid #e2e8f0; border-radius: 10px; background: #ffffff; alternate-background-color: #f8fafc; gridline-color: #eef2f7; selection-background-color: #dbeafe; selection-color: #1e293b; }"
        "QTableWidget#userTable::item { padding: 11px 12px; border: none; }"
        "QHeaderView::section { padding: 10px; border: none; border-right: 1px solid #dbeafe; background: #eff6ff; color: #1e293b; font-weight: 800; }"
        );

    m_addButton = new QPushButton("新增用户", this);
    m_roleButton = new QPushButton("修改角色", this);
    m_passwordButton = new QPushButton("重置密码", this);
    m_removeButton = new QPushButton("删除用户", this);
    m_loginHistoryButton = new QPushButton("登录日志", this);
    m_refreshButton = new QPushButton("刷新", this);

    auto* buttonLayout = new QHBoxLayout;
    buttonLayout->addWidget(m_addButton);
    buttonLayout->addWidget(m_roleButton);
    buttonLayout->addWidget(m_passwordButton);
    buttonLayout->addWidget(m_removeButton);
    buttonLayout->addWidget(m_loginHistoryButton);
    buttonLayout->addWidget(m_refreshButton);
    buttonLayout->addStretch();

    m_table = new QTableWidget(this);
    m_table->setObjectName("userTable");
    m_table->setColumnCount(4);
    m_table->setHorizontalHeaderLabels({"ID", "用户名", "角色", "创建时间"});
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_table->setColumnWidth(0, 70);
    m_table->setColumnWidth(1, 180);
    m_table->setColumnWidth(2, 150);
    m_table->setColumnWidth(3, 220);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(48);
    m_table->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 18, 20, 20);
    mainLayout->setSpacing(14);
    mainLayout->addWidget(UiKit::createPageHeader("用户管理", "维护登录账号、角色权限和登录历史记录", this));
    mainLayout->addLayout(buttonLayout);
    mainLayout->addWidget(m_table);
    setLayout(mainLayout);

    connect(m_addButton, &QPushButton::clicked, this, [this]() { addUser(); });
    connect(m_roleButton, &QPushButton::clicked, this, [this]() { changeRole(); });
    connect(m_passwordButton, &QPushButton::clicked, this, [this]() { resetPassword(); });
    connect(m_removeButton, &QPushButton::clicked, this, [this]() { removeUser(); });
    connect(m_loginHistoryButton, &QPushButton::clicked, this, [this]() { showLoginHistory(); });
    connect(m_refreshButton, &QPushButton::clicked, this, [this]() { refreshData(); });
}

void UserWidget::refreshData()
{
    UserDAO dao;
    QString error;
    const QVector<UserRecord> users = dao.findAll(&error);

    if (!error.isEmpty()) {
        QMessageBox::warning(this, "用户加载失败", error);
        return;
    }

    m_table->clearSpans();
    m_table->setRowCount(users.size());
    if (users.isEmpty()) {
        UiKit::showEmptyRow(m_table, "暂无用户数据");
        return;
    }

    for (int row = 0; row < users.size(); ++row) {
        const UserRecord& user = users.at(row);
        m_table->setItem(row, 0, new QTableWidgetItem(QString::number(user.id)));
        m_table->setItem(row, 1, new QTableWidgetItem(user.username));
        m_table->setItem(row, 2, new QTableWidgetItem(user.role));
        m_table->setItem(row, 3, new QTableWidgetItem(user.createdAt));
    }
}

void UserWidget::addUser()
{
    QDialog dialog(this);
    dialog.setWindowTitle("新增用户");
    UiKit::polishDialog(&dialog);

    auto* usernameEdit = new QLineEdit(&dialog);
    auto* passwordEdit = new QLineEdit(&dialog);
    passwordEdit->setEchoMode(QLineEdit::Password);
    auto* roleCombo = new QComboBox(&dialog);
    roleCombo->addItems({"管理员", "仓库操作员", "查看人员"});

    auto* formLayout = new QFormLayout;
    formLayout->addRow("用户名", usernameEdit);
    formLayout->addRow("密码", passwordEdit);
    formLayout->addRow("角色", roleCombo);

    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    auto* mainLayout = new QVBoxLayout(&dialog);
    mainLayout->addLayout(formLayout);
    mainLayout->addWidget(buttonBox);

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    UserDAO dao;
    QString error;
    if (!dao.insertUser(usernameEdit->text(), passwordEdit->text(), roleCombo->currentText(), &error)) {
        QMessageBox::warning(this, "新增失败", error);
        return;
    }

    refreshData();
}

void UserWidget::changeRole()
{
    const int id = selectedUserId();
    if (id <= 0) {
        QMessageBox::warning(this, "修改失败", "请先选择一条用户记录");
        return;
    }

    bool ok = false;
    const QString role = QInputDialog::getItem(this, "修改角色", "请选择角色：",
                                               {"管理员", "仓库操作员", "查看人员"},
                                               0, false, &ok);
    if (!ok) {
        return;
    }

    UserDAO dao;
    QString error;
    if (!dao.updateRole(id, role, &error)) {
        QMessageBox::warning(this, "修改失败", error);
        return;
    }

    refreshData();
}

void UserWidget::resetPassword()
{
    const int id = selectedUserId();
    if (id <= 0) {
        QMessageBox::warning(this, "重置失败", "请先选择一条用户记录");
        return;
    }

    bool ok = false;
    const QString password = QInputDialog::getText(this, "重置密码", "请输入新密码：",
                                                   QLineEdit::Password, "", &ok);
    if (!ok) {
        return;
    }

    UserDAO dao;
    QString error;
    if (!dao.resetPassword(id, password, &error)) {
        QMessageBox::warning(this, "重置失败", error);
        return;
    }

    QMessageBox::information(this, "重置成功", "密码已更新");
}

void UserWidget::removeUser()
{
    const int id = selectedUserId();
    if (id <= 0) {
        QMessageBox::warning(this, "删除失败", "请先选择一条用户记录");
        return;
    }

    if (QMessageBox::question(this, "确认删除", "确定要删除该用户吗？") != QMessageBox::Yes) {
        return;
    }

    UserDAO dao;
    QString error;
    if (!dao.remove(id, &error)) {
        QMessageBox::warning(this, "删除失败", error);
        return;
    }

    refreshData();
}

void UserWidget::showLoginHistory()
{
    UserDAO dao;
    QString error;
    const QVector<LoginLogRecord> logs = dao.loginHistory(80, &error);
    if (!error.isEmpty()) {
        QMessageBox::warning(this, "登录日志加载失败", error);
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("登录日志");
    UiKit::polishDialog(&dialog);
    dialog.resize(760, 520);

    auto* table = new QTableWidget(&dialog);
    table->setColumnCount(6);
    table->setHorizontalHeaderLabels({"ID", "用户名", "角色", "结果", "说明", "时间"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setRowCount(logs.size());
    if (logs.isEmpty()) {
        UiKit::showEmptyRow(table, "暂无登录日志");
    }

    for (int row = 0; row < logs.size(); ++row) {
        const LoginLogRecord& log = logs.at(row);
        table->setItem(row, 0, new QTableWidgetItem(QString::number(log.id)));
        table->setItem(row, 1, new QTableWidgetItem(log.username));
        table->setItem(row, 2, new QTableWidgetItem(log.role));
        table->setItem(row, 3, new QTableWidgetItem(log.result));
        table->setItem(row, 4, new QTableWidgetItem(log.message));
        table->setItem(row, 5, new QTableWidgetItem(log.createdAt));
    }

    auto* closeButton = new QPushButton("关闭", &dialog);
    auto* buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    buttonLayout->addWidget(closeButton);

    auto* mainLayout = new QVBoxLayout(&dialog);
    mainLayout->addWidget(table);
    mainLayout->addLayout(buttonLayout);

    connect(closeButton, &QPushButton::clicked, &dialog, &QDialog::accept);
    dialog.exec();
}

int UserWidget::selectedUserId() const
{
    const int row = m_table->currentRow();
    if (row < 0 || !m_table->item(row, 0) || UiKit::isEmptyRowItem(m_table->item(row, 0))) {
        return 0;
    }
    return m_table->item(row, 0)->text().toInt();
}
