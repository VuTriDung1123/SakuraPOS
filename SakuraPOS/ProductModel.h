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
};

class ProductModel : public QAbstractListModel
{
    Q_OBJECT

public:
    // Định nghĩa các "từ khóa" để QML có thể đọc được dữ liệu
    enum ProductRoles {
        IdRole = Qt::UserRole + 1,
        CategoryIdRole,
        NameRole,
        PriceRole,
        ImageRole
    };

    explicit ProductModel(QObject* parent = nullptr);

    // 3 Hàm bắt buộc phải ghi đè (override) của QAbstractListModel
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Hàm Q_INVOKABLE cho phép QML gọi trực tiếp hàm này bằng JavaScript
    Q_INVOKABLE void loadProducts(int categoryId = -1);

private:
    QList<Product> m_products; // Danh sách chứa dữ liệu thật
};

#endif // PRODUCTMODEL_H