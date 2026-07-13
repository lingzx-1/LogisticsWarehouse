#ifndef PRODUCTDAO_H
#define PRODUCTDAO_H

#include <QList>
#include <QString>
#include <QStringList>

struct ProductRecord
{
    int id = 0;
    QString name;
    QString sku;
    QString category;
    QString spec;
    QString unit;
    int safetyStock = 0;
    QString status = "启用";
};

class ProductDAO
{
public:
    QList<ProductRecord> findAll(QString* errorMessage = nullptr);
    QList<ProductRecord> search(const QString& keyword, QString* errorMessage = nullptr);
    QStringList findCategories(QString* errorMessage = nullptr);
    QList<ProductRecord> findByCategory(const QString& category, QString* errorMessage = nullptr);
    bool insert(const ProductRecord& product, QString* errorMessage = nullptr);
    bool update(const ProductRecord& product, QString* errorMessage = nullptr);
    bool remove(int id, QString* errorMessage = nullptr);
    bool restore(int id, QString* errorMessage = nullptr);
    bool ensureSchema(QString* errorMessage = nullptr);

};

#endif // PRODUCTDAO_H
