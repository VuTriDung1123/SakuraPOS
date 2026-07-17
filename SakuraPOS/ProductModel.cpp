#include "ProductModel.h"
#include "DatabaseManager.h" // Gọi DatabaseManager để lấy dữ liệu

ProductModel::ProductModel(QObject* parent)
    : QAbstractListModel(parent)
{
    // Mặc định khi khởi tạo model sẽ tải toàn bộ món ăn
    loadProducts(-1);
}

// QML sẽ gọi hàm này để biết có bao nhiêu món ăn cần vẽ
int ProductModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid())
        return 0;
    return m_products.count();
}

// QML sẽ gọi hàm này để lấy từng thông tin cụ thể của món ăn
QVariant ProductModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_products.count())
        return QVariant();

    const Product& product = m_products[index.row()];

    switch (role) {
    case IdRole: return product.id;
    case CategoryIdRole: return product.categoryId;
    case NameRole: return product.name;
    case PriceRole: return product.price;
    case ImageRole: return product.imagePath;
    default: return QVariant();
    }
}

// Khai báo tên biến cho QML
QHash<int, QByteArray> ProductModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[IdRole] = "productId";
    roles[CategoryIdRole] = "categoryId";
    roles[NameRole] = "productName";
    roles[PriceRole] = "price";
    roles[ImageRole] = "imagePath";
    return roles;
}

// Hàm tải dữ liệu từ Database
void ProductModel::loadProducts(int categoryId)
{
    // beginResetModel() và endResetModel() là bắt buộc.
    // Nó báo cho QML biết dữ liệu sắp thay đổi để QML tự động xóa giao diện cũ và vẽ lại.
    beginResetModel();

    m_products.clear();

    // Lấy dữ liệu từ file DatabaseManager.cpp
    QVariantList list = DatabaseManager::instance().getProducts(categoryId);

    for (const QVariant& v : list) {
        QVariantMap map = v.toMap();
        Product p;
        p.id = map["product_id"].toInt();
        p.categoryId = map["category_id"].toInt();
        p.name = map["product_name"].toString();
        p.price = map["price"].toDouble();
        p.imagePath = map["image_path"].toString();

        m_products.append(p);
    }

    endResetModel();
}