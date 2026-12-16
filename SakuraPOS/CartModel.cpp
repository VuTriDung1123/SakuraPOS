#include "CartModel.h"
#include "DatabaseManager.h"
#include <QVariantMap>
#include <QtGlobal>
#include <cmath>

CartModel::CartModel(QObject* parent)
    : QAbstractListModel(parent)
{
}

int CartModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) return 0;
    return m_items.count();
}

QVariant CartModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.count())
        return QVariant();

    const CartItem& item = m_items[index.row()];
    switch (role) {
    case ProductIdRole: return item.productId;
    case NameRole: return item.name;
    case PriceRole: return item.price;
    case QuantityRole: return item.quantity;
    case ItemTotalRole: return item.price * item.quantity;
    case NotesRole: return item.notes;
    default: return QVariant();
    }
}

QHash<int, QByteArray> CartModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[ProductIdRole] = "productId";
    roles[NameRole] = "cartProductName";
    roles[PriceRole] = "cartPrice";
    roles[QuantityRole] = "quantity";
    roles[ItemTotalRole] = "itemTotal";
    roles[NotesRole] = "notes";
    return roles;
}

void CartModel::setLastError(const QString& error)
{
    if (m_lastError != error) {
        m_lastError = error;
        emit lastErrorChanged();
    }
}

void CartModel::recalculateStats()
{
    double total = 0.0;
    int qtySum = 0;
    for (const CartItem& item : m_items) {
        total += (item.price * item.quantity);
        qtySum += item.quantity;
    }

    if (!qFuzzyCompare(m_totalAmount + 1.0, total + 1.0)) {
        m_totalAmount = total;
        emit totalAmountChanged();
    }

    m_totalQuantity = qtySum;
    emit cartStatsChanged();
}

void CartModel::addToCart(int productId, const QString& name, double price, const QString& notes)
{
    if (productId <= 0 || std::isnan(price) || price < 0.0) {
        return;
    }

    const QString cleanNotes = notes.trimmed();

    // Gộp dòng nếu trùng cả mã món lẫn ghi chú (khác ghi chú thì tách thành dòng riêng)
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items[i].productId == productId
            && m_items[i].notes.compare(cleanNotes, Qt::CaseInsensitive) == 0) {
            m_items[i].quantity += 1;
            emit dataChanged(index(i), index(i), { QuantityRole, ItemTotalRole });
            recalculateStats();
            return;
        }
    }

    beginInsertRows(QModelIndex(), m_items.size(), m_items.size());
    m_items.append({ productId, name.trimmed(), price, 1, cleanNotes });
    endInsertRows();

    recalculateStats();
}

void CartModel::updateQuantity(int indexRow, int change)
{
    if (indexRow < 0 || indexRow >= m_items.size() || change == 0) return;

    m_items[indexRow].quantity += change;

    if (m_items[indexRow].quantity <= 0) {
        beginRemoveRows(QModelIndex(), indexRow, indexRow);
        m_items.removeAt(indexRow);
        endRemoveRows();
    } else {
        emit dataChanged(index(indexRow), index(indexRow), { QuantityRole, ItemTotalRole });
    }
    recalculateStats();
}

void CartModel::updateNotes(int indexRow, const QString& notes)
{
    if (indexRow < 0 || indexRow >= m_items.size()) return;

    const QString cleanNotes = notes.trimmed();
    if (m_items[indexRow].notes == cleanNotes) return;

    // Nếu đã có 1 dòng khác cùng món & cùng ghi chú mới -> gộp số lượng lại gọn gàng
    const int prodId = m_items[indexRow].productId;
    for (int i = 0; i < m_items.size(); ++i) {
        if (i != indexRow
            && m_items[i].productId == prodId
            && m_items[i].notes.compare(cleanNotes, Qt::CaseInsensitive) == 0) {
            m_items[i].quantity += m_items[indexRow].quantity;
            emit dataChanged(index(i), index(i), { QuantityRole, ItemTotalRole });

            beginRemoveRows(QModelIndex(), indexRow, indexRow);
            m_items.removeAt(indexRow);
            endRemoveRows();

            recalculateStats();
            return;
        }
    }

    m_items[indexRow].notes = cleanNotes;
    emit dataChanged(index(indexRow), index(indexRow), { NotesRole });
}

void CartModel::removeItem(int indexRow)
{
    if (indexRow < 0 || indexRow >= m_items.size()) return;

    beginRemoveRows(QModelIndex(), indexRow, indexRow);
    m_items.removeAt(indexRow);
    endRemoveRows();
    recalculateStats();
}

void CartModel::clearCart()
{
    if (m_items.isEmpty() && m_totalQuantity == 0 && qFuzzyIsNull(m_totalAmount)) {
        return;
    }
    beginResetModel();
    m_items.clear();
    endResetModel();
    recalculateStats();
}

QVariantList CartModel::snapshotItems() const
{
    QVariantList result;
    result.reserve(m_items.size());
    for (const CartItem& item : m_items) {
        QVariantMap map;
        map[QStringLiteral("productId")] = item.productId;
        map[QStringLiteral("name")] = item.name;
        map[QStringLiteral("price")] = item.price;
        map[QStringLiteral("quantity")] = item.quantity;
        map[QStringLiteral("itemTotal")] = item.price * item.quantity;
        map[QStringLiteral("notes")] = item.notes;
        result.append(map);
    }
    return result;
}

bool CartModel::checkout(int userId, const QString& tableNumber, double discountPercent)
{
    setLastError(QString());
    if (m_items.isEmpty()) {
        setLastError(QStringLiteral("Giỏ hàng đang trống."));
        return false;
    }

    QVariantList itemsPayload;
    itemsPayload.reserve(m_items.size());
    for (const CartItem& item : m_items) {
        QVariantMap line;
        line[QStringLiteral("productId")] = item.productId;
        line[QStringLiteral("quantity")] = item.quantity;
        line[QStringLiteral("notes")] = item.notes;
        itemsPayload.append(line);
    }

    const int orderId = DatabaseManager::instance().checkoutOrder(userId, tableNumber, itemsPayload, discountPercent);
    if (orderId <= 0) {
        setLastError(DatabaseManager::instance().lastError());
        return false;
    }

    m_lastOrderId = orderId;
    clearCart();
    emit checkoutFinished(orderId);
    return true;
}
