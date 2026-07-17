#pragma once
#ifndef CARTMODEL_H
#define CARTMODEL_H

#include <QAbstractListModel>
#include <QList>

// Cấu trúc 1 món trong giỏ hàng
struct CartItem {
    int productId;
    QString name;
    double price;
    int quantity;
};

class CartModel : public QAbstractListModel
{
    Q_OBJECT
        // Q_PROPERTY giúp QML nhận biết và tự động cập nhật UI khi tổng tiền thay đổi
        Q_PROPERTY(double totalAmount READ totalAmount NOTIFY totalAmountChanged)

public:
    enum CartRoles {
        ProductIdRole = Qt::UserRole + 1,
        NameRole,
        PriceRole,
        QuantityRole,
        ItemTotalRole // Tiền của món này (giá * số lượng)
    };

    explicit CartModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    double totalAmount() const;

    // Các hàm cho QML gọi để tương tác với giỏ hàng
    Q_INVOKABLE void addToCart(int productId, const QString& name, double price);
    Q_INVOKABLE void updateQuantity(int index, int change); // Tăng/giảm số lượng
    Q_INVOKABLE void clearCart();
    Q_INVOKABLE bool checkout(int userId, const QString& tableNumber);

signals:
    void totalAmountChanged();

private:
    QList<CartItem> m_items;
    double m_totalAmount;
    void calculateTotal();
};

#endif // CARTMODEL_H