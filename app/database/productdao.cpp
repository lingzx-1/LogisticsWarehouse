#include "productdao.h"
#include "databasemanager.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>

QList<ProductRecord> ProductDAO::findAll(QString* errorMessage)
{
    QList<ProductRecord> products;

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "SELECT id, name, sku, category, spec, unit, safety_stock "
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

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "SELECT id, name, sku, category, spec, unit, safety_stock "
        "FROM products "
        "WHERE name LIKE :keyword OR sku LIKE :keyword "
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

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "SELECT id, name, sku, category, spec, unit, safety_stock "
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

        products.append(product);
    }

    if (errorMessage) {
        errorMessage->clear();
    }

    return products;
}

bool ProductDAO::insert(const ProductRecord& product, QString* errorMessage)
{
    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "INSERT INTO products (name, sku, category, spec, unit, safety_stock) "
        "VALUES (:name, :sku, :category, :spec, :unit, :safety_stock)"
        );

    query.bindValue(":name", product.name);
    query.bindValue(":sku", product.sku);
    query.bindValue(":category", product.category);
    query.bindValue(":spec", product.spec);
    query.bindValue(":unit", product.unit);
    query.bindValue(":safety_stock", product.safetyStock);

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
    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "UPDATE products SET "
        "name = :name, "
        "sku = :sku, "
        "category = :category, "
        "spec = :spec, "
        "unit = :unit, "
        "safety_stock = :safety_stock "
        "WHERE id = :id"
        );

    query.bindValue(":name", product.name);
    query.bindValue(":sku", product.sku);
    query.bindValue(":category", product.category);
    query.bindValue(":spec", product.spec);
    query.bindValue(":unit", product.unit);
    query.bindValue(":safety_stock", product.safetyStock);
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
    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare("DELETE FROM products WHERE id = :id");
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
