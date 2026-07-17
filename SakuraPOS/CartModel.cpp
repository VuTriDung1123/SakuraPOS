#include "CartModel.h"
#include "DatabaseManager.h"

CartModel::CartModel(QObject* parent)
    : QAbstractListModel(parent), m_totalAmount(0.0)
{
}

int CartModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) return 0;
    return m_items.count();
}

QVariant CartModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_items.count())
        return QVariant();

    const CartItem& item = m_items[index.row()];
    switch (role) {
    case ProductIdRole: return item.productId;
    case NameRole: return item.name;
    case PriceRole: return item.price;
    case QuantityRole: return item.quantity;
    case ItemTotalRole: return item.price * item.quantity;
    default: return QVariant();
    }
}

QHash<int, QByteArray> CartModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[ProductIdRole] = "productId";
    roles[NameRole] = "cartProductName"; // Đặt tên khác để tránh nhầm với ProductModel
    roles[PriceRole] = "cartPrice";
    roles[QuantityRole] = "quantity";
    roles[ItemTotalRole] = "itemTotal";
    return roles;
}

double CartModel::totalAmount() const
{
    return m_totalAmount;
}

void CartModel::calculateTotal()
{
    double total = 0;
    for (const CartItem& item : m_items) {
        total += (item.price * item.quantity);
    }
    if (m_totalAmount != total) {
        m_totalAmount = total;
        emit totalAmountChanged(); // Báo cho QML biết tổng tiền đã đổi
    }
}

void CartModel::addToCart(int productId, const QString& name, double price)
{
    // Kiểm tra xem món này đã có trong giỏ chưa
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items[i].productId == productId) {
            // Đã có -> Tăng số lượng
            m_items[i].quantity += 1;

            // Báo cho UI biết dòng này vừa thay đổi dữ liệu
            emit dataChanged(index(i), index(i), { QuantityRole, ItemTotalRole });
            calculateTotal();
            return;
        }
    }

    // Chưa có -> Thêm món mới vào cuối danh sách
    beginInsertRows(QModelIndex(), m_items.size(), m_items.size());
    m_items.append({ productId, name, price, 1 });
    endInsertRows();

    calculateTotal();
}

void CartModel::updateQuantity(int indexRow, int change)
{
    if (indexRow < 0 || indexRow >= m_items.size()) return;

    m_items[indexRow].quantity += change;

    if (m_items[indexRow].quantity <= 0) {
        // Xóa món nếu số lượng về 0
        beginRemoveRows(QModelIndex(), indexRow, indexRow);
        m_items.removeAt(indexRow);
        endRemoveRows();
    }
    else {
        emit dataChanged(index(indexRow), index(indexRow), { QuantityRole, ItemTotalRole });
    }
    calculateTotal();
}

void CartModel::clearCart()
{
    beginResetModel();
    m_items.clear();
    endResetModel();
    calculateTotal();
}

bool CartModel::checkout(int userId, const QString& tableNumber)
{
    if (m_items.isEmpty()) return false;

    // 1. Tạo hóa đơn tổng
    int orderId = DatabaseManager::instance().createOrder(userId, tableNumber);
    if (orderId < 0) return false;

    // 2. Ghi từng món trong giỏ vào chi tiết hóa đơn
    for (const CartItem& item : m_items) {
        DatabaseManager::instance().addOrderDetail(orderId, item.productId, item.quantity, item.price, "");
    }

    // 3. Xóa giỏ hàng sau khi thanh toán xong
    clearCart();
    return true;
}