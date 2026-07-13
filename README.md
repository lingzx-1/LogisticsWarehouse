# LogisticsWarehouse

凌志星物流仓储管理系统，基于 Qt Widgets + MySQL 开发，用于模拟仓库中的商品管理、库存管理、订单管理、物流 API 模拟、RFID 出入库、操作日志追踪和数据导出流程。

## 项目简介

本项目面向物流仓储场景，核心目标是把“商品资料、库存数量、订单处理、物流跟踪、出入库操作、日志记录、低库存预警”串成一个可演示的完整闭环。系统采用桌面端标签页结构，启动后连接 MySQL 数据库，并通过 DAO 层和 Service 层完成数据读写与业务模拟。

## 技术栈

- 开发框架：Qt Widgets
- 构建方式：qmake
- 开发语言：C++17
- 数据库：MySQL
- 数据库访问：Qt SQL、QSqlDatabase、QSqlQuery
- 物流接口：本机 Mock HTTP API 服务（QNetworkAccessManager POST + QJsonDocument）
- 电子面单：WaybillGenerator 统一生成面单和物流轨迹 HTML
- 登录权限：UserDAO + UserSession，支持管理员、仓库操作员、查看人员
- 配置文件：启动时读取 `config.ini` 中的数据库连接参数
- 多线程：QThread、QThreadPool、QRunnable、signal/slot
- 数据导出：CSV 文件导出

## 项目结构

```text
LogisticsWarehouse/
├── main.cpp
├── mainwindow.h / mainwindow.cpp / mainwindow.ui
├── LogisticsWarehouse.pro
├── README.md
├── 答辩说明.md
├── app/
│   ├── database/
│   │   ├── databasemanager.h / databasemanager.cpp
│   │   ├── productdao.h / productdao.cpp
│   │   ├── inventorydao.h / inventorydao.cpp
│   │   ├── locationdao.h / locationdao.cpp
│   │   ├── orderdao.h / orderdao.cpp
│   │   ├── logdao.h / logdao.cpp
│   │   ├── reportdao.h / reportdao.cpp
│   │   ├── trackingdao.h / trackingdao.cpp
│   │   ├── userdao.h / userdao.cpp
│   │   └── dashboarddao.h / dashboarddao.cpp
│   ├── services/
│   │   ├── logisticsapiservice.h / logisticsapiservice.cpp
│   │   ├── usersession.h / usersession.cpp
│   │   └── waybillgenerator.h / waybillgenerator.cpp
│   ├── widgets/
│   │   ├── dashboardwidget.h / dashboardwidget.cpp
│   │   ├── productwidget.h / productwidget.cpp
│   │   ├── inventorywidget.h / inventorywidget.cpp
│   │   ├── heatmapwidget.h / heatmapwidget.cpp
│   │   ├── orderwidget.h / orderwidget.cpp
│   │   ├── rfidsimulatorwidget.h / rfidsimulatorwidget.cpp
│   │   ├── logwidget.h / logwidget.cpp
│   │   ├── logindialog.h / logindialog.cpp
│   │   ├── locationwidget.h / locationwidget.cpp
│   │   ├── userwidget.h / userwidget.cpp
│   │   ├── reportwidget.h / reportwidget.cpp
│   │   └── aboutwidget.h / aboutwidget.cpp
│   └── workers/
│       ├── rfidscanworker.h / rfidscanworker.cpp
│       └── inventorytaskworker.h / inventorytaskworker.cpp
└── sql/
    └── init_database.sql
```

## 运行环境

- Qt 6.8.3 MinGW 64-bit
- MySQL 5.7 或 MySQL 8.x
- Qt SQL 模块
- QMYSQL 数据库驱动

如果程序提示数据库连接失败，优先检查 MySQL 服务是否启动、账号密码是否正确、Qt 是否能加载 QMYSQL 驱动。

## 数据库初始化

在 SQLyog 或 MySQL 客户端中执行：

```text
C:\Users\18097\Documents\LogisticsWarehouse\sql\init_database.sql
```

脚本会创建数据库 `warehouse_db`，并重置以下 8 张表：

- `products`：商品基础信息
- `inventory`：库存数量、库位和库位容量
- `warehouse_locations`：库位编码、库区、货架、层号、容量和状态
- `orders`：订单信息、收件信息和物流状态
- `tracking_logs`：物流轨迹 JSON 响应历史
- `logs`：出入库操作日志，包含操作人
- `users`：登录用户和角色权限
- `login_logs`：登录成功和失败记录

执行完成后，验证结果应为：

```text
product_count = 10
inventory_count = 6
order_count = 3
tracking_log_count = 0
log_count = 0
user_count = 3
login_log_count = 0
location_count = 7
```

注意：`init_database.sql` 是演示环境初始化脚本，会清空并重建上述业务表。它适合恢复答辩演示环境，不适合作为日常业务操作脚本。

## 默认登录账号

程序启动后会先弹出登录窗口。默认账号如下：

```text
管理员：admin / admin123
仓库操作员：operator / operator123
查看人员：viewer / viewer123
```

密码在数据库中以 SHA-256 哈希保存。旧数据库首次启动时，程序会自动创建 `users` 表并补齐默认账号。

## 数据库连接配置

当前程序启动时读取可执行文件目录下的 `config.ini`：

```text
[database]
host=127.0.0.1
port=3306
name=warehouse_db
user=root
password=888
```

如果本机 MySQL 密码不同，直接修改 `config.ini` 后重启程序即可，不需要重新构建。

## 已实现功能

### 首页概览

- 显示商品总数
- 显示库存总数
- 显示低库存商品数量
- 显示今日操作次数
- 展示最近出入库记录
- 最近出入库记录显示操作人
- 点击低库存数量可跳转到库存页并筛选低库存商品

### 登录与权限

- 启动后必须登录才能进入系统
- 管理员拥有全部功能
- 仓库操作员可处理订单、RFID 出入库和维护商品，但不能停用商品
- 查看人员只能查询、导出、预览，不能修改业务数据
- 管理员可查看登录日志，便于追踪账号使用情况
- 状态栏显示当前用户和角色

### 商品管理

- 商品列表展示
- 新增商品
- 编辑商品
- 停用商品，保留历史订单、库存和日志
- 按名称或 SKU 搜索
- 按分类筛选
- 按启用/停用状态筛选
- 导出商品 CSV

### 库存管理

- 库存列表展示
- 按商品名称、SKU、库位搜索
- 低库存筛选
- 安全库存预警
- 显示库位容量和容量利用率
- 导出库存 CSV

### 库位管理

- 展示库位编码、库区、货架、层号、容量和状态
- 新增库位
- 编辑库位容量并同步库存表容量
- 修改库位编码时同步库存记录中的库位编码
- 停用库位，保留历史库存记录
- 库位变化后自动刷新库存、热力图、首页和统计报表

### 仓库热力图

- 按库位展示库存分布
- 颜色越深表示库位容量利用率越高
- 红色表示低库存库位
- 显示库位数、容量利用率、最高库存、低库存数量
- RFID 和订单出入库后可刷新查看变化

### 订单管理

- 订单列表展示
- 新增入库订单或出库订单
- 按订单号、商品、SKU、物流单号、收件人、地址搜索
- 新增订单时录入收件人和收件地址
- 按订单状态筛选
- 生成模拟物流单号
- 查询模拟物流状态
- 查询物流后保存轨迹 JSON，电子面单可复用最近一次轨迹
- 支持查看物流轨迹历史记录
- 处理入库/出库订单并联动库存
- 订单处理使用数据库事务，库存变更、日志写入、订单状态更新全部成功后才提交
- 自动写入订单入库/订单出库日志
- 预览并打印电子面单，面单展示真实订单收件人和地址
- 面单和物流轨迹 HTML 由 `WaybillGenerator` 统一生成，订单界面只负责交互
- 导出订单 CSV

### RFID 模拟

- 自动扫描 RFID 标签
- 手动生成扫描结果
- 数量输入
- 确认入库
- 确认出库
- 使用 QThread 模拟后台扫描
- 确认入库/出库使用 QThreadPool + QRunnable 在后台处理，避免阻塞界面
- 出入库后自动刷新库存、日志和首页统计

### 操作日志

- 自动记录 RFID 入库、RFID 出库、订单入库和订单出库
- 记录当前登录操作人
- 记录操作前库存和操作后库存
- 按关键字搜索
- 按操作类型筛选
- 按日期范围筛选
- 导出日志 CSV

### 统计报表

- 汇总商品总数、库存总数、低库存记录、订单总数、今日操作次数
- 商品分类统计
- 库存预警统计
- 订单状态统计
- 操作日志类型统计
- 订单和 RFID 出入库后可刷新查看最新统计

### 关于系统

- 展示系统用途
- 展示技术架构
- 展示已实现功能

## 推荐演示流程

1. 执行 `sql/init_database.sql`，恢复演示数据。
2. 启动 Qt 程序，使用管理员账号登录，确认状态栏显示数据库和当前用户。
3. 打开首页概览，说明商品、库存、低库存、今日操作次数。
4. 打开商品管理，演示搜索、分类筛选、状态筛选、新增、编辑、停用、CSV 导出。
5. 打开库存管理，演示搜索、低库存筛选和 CSV 导出。
6. 打开库位管理，演示库位容量维护，并观察库存和热力图联动刷新。
7. 打开仓库热力图，查看库位库存分布和低库存红色提示。
8. 打开订单管理，新增一条订单，生成物流单号并查询物流状态。
9. 点击“处理订单”，输入库位，查看库存和日志是否联动变化。
10. 点击“预览面单”，查看电子面单并演示打印入口。
11. 打开 RFID 模拟，手动生成或自动扫描一次商品。
12. 输入数量，执行一次入库或出库。
13. 查看库存数量变化。
14. 查看操作日志新增记录。
15. 打开统计报表，查看库存、订单、日志统计是否变化。
16. 切换 `viewer/viewer123` 重新登录，演示查看人员只能查询、导出、预览，不能执行写操作。
17. 返回首页，查看统计数据刷新。

## 常见问题

### 1. 状态栏显示什么？

主窗口底部状态栏会显示数据库连接状态、当前用户、后台处理线程数和当前时间，便于演示数据库、权限与后台任务运行状态。
现在还会显示当前登录用户和角色，便于演示权限控制。

### 2. 为什么界面数据和 SQLyog 里看到的不一样？

通常是程序连接的数据库不是 `warehouse_db`，或者没有重新执行完整的 `init_database.sql`。建议先执行初始化脚本，再重启程序验证。

### 3. 为什么数据库连接失败？

检查 MySQL 服务是否启动，账号密码是否和 `mainwindow.cpp` 中一致，并确认 Qt 的 QMYSQL 驱动可用。

### 4. 为什么 CSV 打开后中文乱码？

导出功能已写入 UTF-8 BOM，正常用 Excel 打开应能显示中文。如果仍乱码，可以在 Excel 中通过“数据 -> 从文本/CSV”导入并选择 UTF-8。

### 5. RFID 自动扫描有什么作用？

自动扫描用于模拟仓库中 RFID 设备持续读取标签的过程。扫描结果生成后，用户可以选择入库或出库，系统会同步修改库存并写入日志。

### 6. 物流 API 是真实接口吗？

当前版本使用本机 Mock HTTP API 服务模拟真实物流平台，`LogisticsApiService` 会通过 `QNetworkAccessManager::post` 发送 JSON 请求，并使用 `QJsonDocument` 解析响应。接口负责生成物流单号、返回物流状态和轨迹时间线；这样答辩演示不依赖外网，但调用方式与真实第三方物流平台对接保持一致，后续只需要替换 URL 和鉴权参数即可接入真实接口。

## 当前完成状态

- 数据库初始化脚本已完成
- Qt 主界面和标签页已完成
- 商品、库存、仓库热力图、订单、物流 API 模拟、RFID、日志、统计报表、首页、关于系统模块已完成
- 登录、角色权限控制和操作人审计已完成
- 出入库后的联动刷新已完成
- CSV 导出已完成
- 答辩说明文档已补充
