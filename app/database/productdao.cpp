#include "productdao.h"
#include "databasemanager.h"
#include "dberror.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>

bool ProductDAO::ensureSchema(QString* errorMessage)
{
    QSqlQuery columnQuery(DatabaseManager::instance().database());
    columnQuery.prepare("SHOW COLUMNS FROM products LIKE 'status'");

    if (!columnQuery.exec()) {
        if (errorMessage) {
            *errorMessage = columnQuery.lastError().text();
        }
        return false;
    }

    if (!columnQuery.next()) {
        QSqlQuery alterQuery(DatabaseManager::instance().database());
        if (!alterQuery.exec("ALTER TABLE products ADD COLUMN status VARCHAR(20) DEFAULT '启用' AFTER safety_stock")) {
            if (errorMessage) {
                *errorMessage = alterQuery.lastError().text();
            }
            return false;
        }
    }

    if (errorMessage) {
        errorMessage->clear();
    }
    return true;
}

QList<ProductRecord> ProductDAO::findAll(QString* errorMessage)
{
    QList<ProductRecord> products;

    if (!ensureSchema(errorMessage)) {
        return products;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "SELECT id, name, sku, category, spec, unit, safety_stock, status "
        "FROM products "
        "ORDER BY id ASC"
        );

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return products;
    }

    while (query.next()) {
        ProductRecord product;
        product.id = query.value("id").toInt();
        product.name = query.value("name").toString();
        product.sku = query.value("sku").toString();
        product.category = query.value("category").toString();
        product.spec = query.value("spec").toString();
        product.unit = query.value("unit").toString();
        product.safetyStock = query.value("safety_stock").toInt();
        product.status = query.value("status").toString();

        products.append(product);
    }

    if (errorMessage) {
        errorMessage->clear();
    }

    return products;
}

QList<ProductRecord> ProductDAO::search(const QString& keyword, QString* errorMessage)
{
    QList<ProductRecord> products;

    if (!ensureSchema(errorMessage)) {
        return products;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "SELECT id, name, sku, category, spec, unit, safety_stock, status "
        "FROM products "
        "WHERE name LIKE :keyword OR sku LIKE :keyword OR status LIKE :keyword "
        "ORDER BY id ASC"
        );

    query.bindValue(":keyword", "%" + keyword + "%");

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return products;
    }

    while (query.next()) {
        ProductRecord product;
        product.id = query.value("id").toInt();
        product.name = query.value("name").toString();
        product.sku = query.value("sku").toString();
        product.category = query.value("category").toString();
        product.spec = query.value("spec").toString();
        product.unit = query.value("unit").toString();
        product.safetyStock = query.value("safety_stock").toInt();
        product.status = query.value("status").toString();

        products.append(product);
    }

    if (errorMessage) {
        errorMessage->clear();
    }

    return products;
}

QStringList ProductDAO::findCategories(QString* errorMessage)
{
    QStringList categories;

    if (!ensureSchema(errorMessage)) {
        return categories;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "SELECT DISTINCT category "
        "FROM products "
        "WHERE category IS NOT NULL AND category <> '' "
        "ORDER BY category ASC"
        );

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return categories;
    }

    while (query.next()) {
        categories.append(query.value("category").toString());
    }

    if (errorMessage) {
        errorMessage->clear();
    }

    return categories;
}

QList<ProductRecord> ProductDAO::findByCategory(const QString& category, QString* errorMessage)
{
    QList<ProductRecord> products;

    if (!ensureSchema(errorMessage)) {
        return products;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "SELECT id, name, sku, category, spec, unit, safety_stock, status "
        "FROM products "
        "WHERE category = :category "
        "ORDER BY id ASC"
        );
    query.bindValue(":category", category);

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return products;
    }

    while (query.next()) {
        ProductRecord product;
        product.id = query.value("id").toInt();
        product.name = query.value("name").toString();
        product.sku = query.value("sku").toString();
        product.category = query.value("category").toString();
        product.spec = query.value("spec").toString();
        product.unit = query.value("unit").toString();
        product.safetyStock = query.value("safety_stock").toInt();
        product.status = query.value("status").toString();

        products.append(product);
    }

    if (errorMessage) {
        errorMessage->clear();
    }

    return products;
}

bool ProductDAO::insert(const ProductRecord& product, QString* errorMessage)
{
    if (!ensureSchema(errorMessage)) {
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "INSERT INTO products (name, sku, category, spec, unit, safety_stock, status) "
        "VALUES (:name, :sku, :category, :spec, :unit, :safety_stock, :status)"
        );

    query.bindValue(":name", product.name);
    query.bindValue(":sku", product.sku);
    query.bindValue(":category", product.category);
    query.bindValue(":spec", product.spec);
    query.bindValue(":unit", product.unit);
    query.bindValue(":safety_stock", product.safetyStock);
    query.bindValue(":status", product.status.isEmpty() ? "启用" : product.status);

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    if (errorMessage) {
        errorMessage->clear();
    }

    return true;
}

bool ProductDAO::update(const ProductRecord& product, QString* errorMessage)
{
    if (!ensureSchema(errorMessage)) {
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "UPDATE products SET "
        "name = :name, "
        "sku = :sku, "
        "category = :category, "
        "spec = :spec, "
        "unit = :unit, "
        "safety_stock = :safety_stock, "
        "status = :status "
        "WHERE id = :id"
        );

    query.bindValue(":name", product.name);
    query.bindValue(":sku", product.sku);
    query.bindValue(":category", product.category);
    query.bindValue(":spec", product.spec);
    query.bindValue(":unit", product.unit);
    query.bindValue(":safety_stock", product.safetyStock);
    query.bindValue(":status", product.status.isEmpty() ? "启用" : product.status);
    query.bindValue(":id", product.id);

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    if (errorMessage) {
        errorMessage->clear();
    }

    return true;
}

bool ProductDAO::remove(int id, QString* errorMessage)
{
    if (!ensureSchema(errorMessage)) {
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare("UPDATE products SET status = '停用' WHERE id = :id");
    query.bindValue(":id", id);

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    if (query.numRowsAffected() == 0) {
        if (errorMessage) {
            *errorMessage = "停用失败：没有找到该商品记录";
        }
        return false;
    }

    return true;
}

bool ProductDAO::restore(int id, QString* errorMessage)
{
    if (!ensureSchema(errorMessage)) {
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare("UPDATE products SET status = '启用' WHERE id = :id");
    query.bindValue(":id", id);

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    if (errorMessage) {
        errorMessage->clear();
    }

    return true;
}
