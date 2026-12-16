#pragma once
#ifndef CARTMODEL_H
#define CARTMODEL_H

#include <QAbstractListModel>
#include <QList>
#include <QVariantList>

// Cấu trúc 1 dòng món ăn trong giỏ hàng
struct CartItem {
    int productId;
    QString name;
    double price;
    int quantity;
    QString notes;
};

class CartModel : public QAbstractListModel
{
    Q_OBJECT
    // Reactive Q_PROPERTY để QML tự động cập nhật UI real-time
    Q_PROPERTY(double totalAmount READ totalAmount NOTIFY totalAmountChanged)
    Q_PROPERTY(int itemCount READ itemCount NOTIFY cartStatsChanged)
    Q_PROPERTY(int totalQuantity READ totalQuantity NOTIFY cartStatsChanged)
    Q_PROPERTY(int lastOrderId READ lastOrderId NOTIFY checkoutFinished)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
    enum CartRoles {
        ProductIdRole = Qt::UserRole + 1,
        NameRole,
        PriceRole,
        QuantityRole,
        ItemTotalRole, // Tiền của dòng này (giá * số lượng)
        NotesRole      // Ghi chú/topping (ít đường, ít đá, thêm trân châu...)
    };

    explicit CartModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    double totalAmount() const { return m_totalAmount; }
    int itemCount() const { return m_items.count(); }
    int totalQuantity() const { return m_totalQuantity; }
    int lastOrderId() const { return m_lastOrderId; }
    QString lastError() const { return m_lastError; }

    // Các hàm cho QML gọi để tương tác với giỏ hàng
    Q_INVOKABLE void addToCart(int productId, const QString& name, double price, const QString& notes = QString());
    Q_INVOKABLE void updateQuantity(int indexRow, int change); // Tăng/giảm số lượng
    Q_INVOKABLE void updateNotes(int indexRow, const QString& notes);
    Q_INVOKABLE void removeItem(int indexRow);
    Q_INVOKABLE void clearCart();
    Q_INVOKABLE QVariantList snapshotItems() const;
    Q_INVOKABLE bool checkout(int userId, const QString& tableNumber, double discountPercent = 0.0);

signals:
    void totalAmountChanged();
    void cartStatsChanged();
    void lastErrorChanged();
    void checkoutFinished(int orderId);

private:
    QList<CartItem> m_items;
    double m_totalAmount = 0.0;
    int m_totalQuantity = 0;
    int m_lastOrderId = -1;
    QString m_lastError;

    void recalculateStats();
    void setLastError(const QString& error);
};

#endif // CARTMODEL_H
