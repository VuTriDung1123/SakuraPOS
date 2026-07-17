#include "CategoryModel.h"
#include "DatabaseManager.h"

CategoryModel::CategoryModel(QObject* parent)
    : QAbstractListModel(parent)
{
    // Mặc định gọi hàm tải dữ liệu khi khởi tạo
    loadCategories();
}

int CategoryModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid())
        return 0;
    return m_categories.count();
}

QVariant CategoryModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_categories.count())
        return QVariant();

    const Category& category = m_categories[index.row()];

    switch (role) {
    case IdRole: return category.id;
    case NameRole: return category.name;
    default: return QVariant();
    }
}

QHash<int, QByteArray> CategoryModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[IdRole] = "categoryId";
    roles[NameRole] = "categoryName";
    return roles;
}

void CategoryModel::loadCategories()
{
    beginResetModel();

    m_categories.clear();

    // Gọi hàm từ DatabaseManager đã viết ở Giai đoạn 1
    QVariantList list = DatabaseManager::instance().getCategories();

    for (const QVariant& v : list) {
        QVariantMap map = v.toMap();
        Category c;
        c.id = map["category_id"].toInt();
        c.name = map["category_name"].toString();

        m_categories.append(c);
    }

    // Thêm một danh mục ảo "Tất cả" lên đầu danh sách để hiển thị toàn bộ menu
    Category all;
    all.id = -1; // -1 tương ứng với logic loadProducts(-1) bên ProductModel
    all.name = "Tất cả";
    m_categories.prepend(all);

    endResetModel();
}