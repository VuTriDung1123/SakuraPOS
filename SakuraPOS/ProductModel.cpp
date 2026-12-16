#include "ProductModel.h"
#include "DatabaseManager.h"

ProductModel::ProductModel(QObject* parent)
    : QAbstractListModel(parent)
{
    loadProducts(-1);
}

int ProductModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid())
        return 0;
    return m_products.count();
}

QVariant ProductModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_products.count())
        return QVariant();

    const Product& product = m_products[index.row()];

    switch (role) {
    case IdRole: return product.id;
    case CategoryIdRole: return product.categoryId;
    case NameRole: return product.name;
    case PriceRole: return product.price;
    case ImageRole: return product.imagePath;
    case ImageUrlRole: return product.imageUrl;
    case IsAvailableRole: return product.isAvailable;
    default: return QVariant();
    }
}

QHash<int, QByteArray> ProductModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[IdRole] = "productId";
    roles[CategoryIdRole] = "categoryId";
    roles[NameRole] = "productName";
    roles[PriceRole] = "price";
    roles[ImageRole] = "imagePath";
    roles[ImageUrlRole] = "imageUrl";
    roles[IsAvailableRole] = "isAvailable";
    return roles;
}

void ProductModel::loadProducts(int categoryId)
{
    const bool catChanged = (m_currentCategoryId != categoryId);
    m_currentCategoryId = categoryId;

    m_allLoadedProducts.clear();
    const QVariantList list = DatabaseManager::instance().getProducts(categoryId);

    for (const QVariant& v : list) {
        const QVariantMap map = v.toMap();
        Product p;
        p.id = map[QStringLiteral("product_id")].toInt();
        p.categoryId = map[QStringLiteral("category_id")].toInt();
        p.name = map[QStringLiteral("product_name")].toString();
        p.price = map[QStringLiteral("price")].toDouble();
        p.imagePath = map[QStringLiteral("image_path")].toString();
        p.imageUrl = DatabaseManager::normalizeImageUrl(p.imagePath);
        p.isAvailable = map[QStringLiteral("is_available")].toInt() != 0;
        m_allLoadedProducts.append(p);
    }

    applyFilter();
    if (catChanged) {
        emit filterChanged();
    }
}

void ProductModel::setSearchQuery(const QString& query)
{
    const QString cleaned = query.trimmed();
    if (m_searchQuery == cleaned) {
        return;
    }
    m_searchQuery = cleaned;
    applyFilter();
    emit filterChanged();
}

void ProductModel::refresh()
{
    loadProducts(m_currentCategoryId);
}

void ProductModel::applyFilter()
{
    beginResetModel();
    m_products.clear();

    if (m_searchQuery.isEmpty()) {
        m_products = m_allLoadedProducts;
    } else {
        for (const Product& p : m_allLoadedProducts) {
            if (p.name.contains(m_searchQuery, Qt::CaseInsensitive)) {
                m_products.append(p);
            }
        }
    }

    endResetModel();
    emit countChanged();
}
