USE warehouse_db;

CREATE TABLE IF NOT EXISTS LOGS (
    id INT PRIMARY KEY AUTO_INCREMENT,
    product_id INT NOT NULL,
    order_id INT NULL,
    ACTION VARCHAR(50) NOT NULL,
    quantity INT NOT NULL DEFAULT 1,
    location VARCHAR(20),
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (product_id) REFERENCES products(id)
);

SELECT 
    l.id,
    p.name AS 商品名称,
    l.action AS 操作类型,
    l.quantity AS 数量,
    l.location AS 库位,
    l.created_at AS 操作时间
FROM LOGS l
JOIN products p ON l.product_id = p.id
ORDER BY l.id DESC;