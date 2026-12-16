#pragma once
#ifndef PRODUCTMODEL_H
#define PRODUCTMODEL_H

#include <QAbstractListModel>
#include <QList>

// Cấu trúc lưu trữ dữ liệu của 1 món ăn trong C++
struct Product {
    int id;
    int categoryId;
    QString name;
    double price;
    QString imagePath;
    QString imageUrl;
    bool isAvailable;
};

class ProductModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int currentCategoryId READ currentCategoryId NOTIFY filterChanged)
    Q_PROPERTY(QString searchQuery READ searchQuery WRITE setSearchQuery NOTIFY filterChanged)

public:
    enum ProductRoles {
        IdRole = Qt::UserRole + 1,
        CategoryIdRole,
        NameRole,
        PriceRole,
        ImageRole,
        ImageUrlRole,
        IsAvailableRole
    };

    explicit ProductModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return m_products.count(); }
    int currentCategoryId() const { return m_currentCategoryId; }
    QString searchQuery() const { return m_searchQuery; }

    Q_INVOKABLE void loadProducts(int categoryId = -1);
    Q_INVOKABLE void setSearchQuery(const QString& query);
    Q_INVOKABLE void refresh();

signals:
    void countChanged();
    void filterChanged();

private:
    void applyFilter();

    QList<Product> m_allLoadedProducts; // Dữ liệu gốc của danh mục hiện tại
    QList<Product> m_products;          // Dữ liệu sau khi áp dụng bộ lọc tìm kiếm
    int m_currentCategoryId = -1;
    QString m_searchQuery;
};

#endif // PRODUCTMODEL_H
