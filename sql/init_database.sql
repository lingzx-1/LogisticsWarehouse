-- 物流仓储管理系统数据库初始化脚本
-- 作用：重置数据库表、创建基础表、写入演示商品和初始库存
-- 使用方式：在 SQLyog / MySQL 客户端中执行整个文件
-- 注意：本脚本会清空 products、inventory、orders、logs 的旧数据，适合初始化或恢复演示环境。

SET NAMES utf8mb4;

CREATE DATABASE IF NOT EXISTS warehouse_db
DEFAULT CHARACTER SET utf8mb4
COLLATE utf8mb4_unicode_ci;

USE warehouse_db;

SET FOREIGN_KEY_CHECKS = 0;
DROP TABLE IF EXISTS tracking_logs;
DROP TABLE IF EXISTS login_logs;
DROP TABLE IF EXISTS logs;
DROP TABLE IF EXISTS orders;
DROP TABLE IF EXISTS inventory;
DROP TABLE IF EXISTS warehouse_locations;
DROP TABLE IF EXISTS products;
DROP TABLE IF EXISTS users;
SET FOREIGN_KEY_CHECKS = 1;

CREATE TABLE products (
    id INT PRIMARY KEY AUTO_INCREMENT,
    name VARCHAR(100) NOT NULL,
    sku VARCHAR(50) UNIQUE NOT NULL,
    category VARCHAR(50),
    spec VARCHAR(100),
    unit VARCHAR(20),
    safety_stock INT DEFAULT 10,
    status VARCHAR(20) DEFAULT '启用',
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE inventory (
    id INT PRIMARY KEY AUTO_INCREMENT,
    product_id INT NOT NULL,
    location VARCHAR(20) NOT NULL,
    quantity INT NOT NULL DEFAULT 0,
    capacity INT NOT NULL DEFAULT 100,
    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    UNIQUE KEY uk_product_location (product_id, location),
    FOREIGN KEY (product_id) REFERENCES products(id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE warehouse_locations (
    id INT PRIMARY KEY AUTO_INCREMENT,
    code VARCHAR(20) UNIQUE NOT NULL,
    area VARCHAR(20),
    shelf VARCHAR(20),
    level_no INT DEFAULT 1,
    capacity INT NOT NULL DEFAULT 100,
    status VARCHAR(20) DEFAULT '启用',
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE orders (
    id INT PRIMARY KEY AUTO_INCREMENT,
    order_no VARCHAR(30) UNIQUE NOT NULL,
    product_id INT NOT NULL,
    order_type VARCHAR(20) NOT NULL,
    quantity INT NOT NULL,
    status VARCHAR(20) DEFAULT '待处理',
    tracking_no VARCHAR(50),
    recipient VARCHAR(100),
    address VARCHAR(300),
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (product_id) REFERENCES products(id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE logs (
    id INT PRIMARY KEY AUTO_INCREMENT,
    product_id INT NOT NULL,
    order_id INT NULL,
    action VARCHAR(50) NOT NULL,
    quantity INT NOT NULL DEFAULT 1,
    location VARCHAR(20),
    before_quantity INT DEFAULT 0,
    after_quantity INT DEFAULT 0,
    operator_name VARCHAR(50) DEFAULT 'system',
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (product_id) REFERENCES products(id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE users (
    id INT PRIMARY KEY AUTO_INCREMENT,
    username VARCHAR(50) UNIQUE NOT NULL,
    password_hash CHAR(64) NOT NULL,
    role VARCHAR(30) NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE login_logs (
    id INT PRIMARY KEY AUTO_INCREMENT,
    username VARCHAR(50) NOT NULL,
    role VARCHAR(30),
    result VARCHAR(20) NOT NULL,
    message VARCHAR(200),
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_login_username (username),
    INDEX idx_login_created_at (created_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE tracking_logs (
    id INT PRIMARY KEY AUTO_INCREMENT,
    tracking_no VARCHAR(50) NOT NULL,
    status VARCHAR(30),
    carrier VARCHAR(80),
    estimated_delivery VARCHAR(30),
    payload_json LONGTEXT NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_tracking_no (tracking_no)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO users (username, password_hash, role) VALUES
('admin', '240be518fabd2724ddb6f04eeb1da5967448d7e831c08c8fa822809f74c720a9', '管理员'),
('operator', 'ec6e1c25258002eb1c67d15c7f45da7945fa4c58778fd7d88faa5e53e3b4698d', '仓库操作员'),
('viewer', '65375049b9e4d7cad6c9ba286fdeb9394b28135a3e84136404cfccfdcc438894', '查看人员');

INSERT INTO products (name, sku, category, spec, unit, safety_stock) VALUES
('笔记本电脑', 'SKU-LAPTOP-001', '电子设备', '14英寸 i5 16G', '台', 5),
('无线鼠标', 'SKU-MOUSE-001', '办公用品', '2.4G无线', '个', 20),
('机械键盘', 'SKU-KEYBOARD-001', '办公用品', '青轴 104键', '个', 15),
('显示器', 'SKU-MONITOR-001', '电子设备', '27英寸 2K', '台', 8),
('扫描枪', 'SKU-SCANNER-001', '仓储设备', '一维/二维扫码', '把', 6),
('RFID读写器', 'SKU-RFID-001', '仓储设备', 'UHF超高频', '台', 4),
('打印纸', 'SKU-PAPER-001', '耗材', 'A4 70g', '包', 30),
('标签纸', 'SKU-LABEL-001', '耗材', '60mm*40mm', '卷', 25),
('包装箱', 'SKU-BOX-001', '包装材料', '中号五层瓦楞', '个', 50),
('封箱胶带', 'SKU-TAPE-001', '包装材料', '透明 48mm', '卷', 40);

INSERT INTO inventory (product_id, location, quantity)
SELECT id, 'A-01-01', 12 FROM products WHERE sku = 'SKU-LAPTOP-001'
ON DUPLICATE KEY UPDATE quantity = VALUES(quantity);

INSERT INTO inventory (product_id, location, quantity)
SELECT id, 'A-01-02', 35 FROM products WHERE sku = 'SKU-MOUSE-001'
ON DUPLICATE KEY UPDATE quantity = VALUES(quantity);

INSERT INTO inventory (product_id, location, quantity)
SELECT id, 'A-02-01', 18 FROM products WHERE sku = 'SKU-KEYBOARD-001'
ON DUPLICATE KEY UPDATE quantity = VALUES(quantity);

INSERT INTO inventory (product_id, location, quantity)
SELECT id, 'A-02-02', 7 FROM products WHERE sku = 'SKU-MONITOR-001'
ON DUPLICATE KEY UPDATE quantity = VALUES(quantity);

INSERT INTO inventory (product_id, location, quantity)
SELECT id, 'B-01-01', 5 FROM products WHERE sku = 'SKU-SCANNER-001'
ON DUPLICATE KEY UPDATE quantity = VALUES(quantity);

INSERT INTO inventory (product_id, location, quantity)
SELECT id, 'C-01-01', 3 FROM products WHERE sku = 'SKU-RFID-001'
ON DUPLICATE KEY UPDATE quantity = VALUES(quantity);

INSERT INTO warehouse_locations (code, area, shelf, level_no, capacity, status) VALUES
('A-01-01', 'A', '01', 1, 100, '启用'),
('A-01-02', 'A', '01', 2, 100, '启用'),
('A-02-01', 'A', '02', 1, 100, '启用'),
('A-02-02', 'A', '02', 2, 100, '启用'),
('B-01-01', 'B', '01', 1, 80, '启用'),
('C-01-01', 'C', '01', 1, 60, '启用'),
('C-01-02', 'C', '01', 2, 60, '空闲');

UPDATE inventory i
JOIN warehouse_locations wl ON wl.code = i.location
SET i.capacity = wl.capacity;

INSERT INTO orders (order_no, product_id, order_type, quantity, status, tracking_no, recipient, address)
SELECT 'ORD20260712001', id, '出库订单', 2, '待处理', NULL, '张三', '上海市浦东新区模拟收货地址'
FROM products WHERE sku = 'SKU-LAPTOP-001';

INSERT INTO orders (order_no, product_id, order_type, quantity, status, tracking_no, recipient, address)
SELECT 'ORD20260712002', id, '入库订单', 20, '已生成物流单', 'LX202607120001888', '凌志星智能仓收货组', '凌志星智能仓 / 收货月台'
FROM products WHERE sku = 'SKU-PAPER-001';

INSERT INTO orders (order_no, product_id, order_type, quantity, status, tracking_no, recipient, address)
SELECT 'ORD20260712003', id, '出库订单', 5, '运输中', 'LX202607120002666', '李四', '北京市朝阳区模拟配送地址'
FROM products WHERE sku = 'SKU-TAPE-001';

-- 验证初始化结果
SHOW TABLES;

SELECT COUNT(*) AS product_count FROM products;
SELECT COUNT(*) AS inventory_count FROM inventory;
SELECT COUNT(*) AS order_count FROM orders;
SELECT COUNT(*) AS log_count FROM logs;
SELECT COUNT(*) AS tracking_log_count FROM tracking_logs;
SELECT COUNT(*) AS user_count FROM users;
SELECT COUNT(*) AS login_log_count FROM login_logs;
SELECT COUNT(*) AS location_count FROM warehouse_locations;

SELECT
    o.order_no,
    p.name,
    o.order_type,
    o.quantity,
    o.status,
    o.tracking_no
FROM orders o
JOIN products p ON o.product_id = p.id
ORDER BY o.id;

SELECT
    p.name,
    p.sku,
    p.category,
    i.location,
    i.quantity,
    i.capacity,
    p.safety_stock
FROM inventory i
JOIN products p ON i.product_id = p.id
ORDER BY i.id;

SELECT
    code,
    area,
    shelf,
    level_no,
    capacity,
    status
FROM warehouse_locations
ORDER BY code;
