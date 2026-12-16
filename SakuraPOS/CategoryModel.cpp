#include "CategoryModel.h"
#include "DatabaseManager.h"

CategoryModel::CategoryModel(QObject* parent)
    : QAbstractListModel(parent)
{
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
    if (!index.isValid() || index.row() < 0 || index.row() >= m_categories.count())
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

void CategoryModel::setIncludeAllOption(bool includeAll)
{
    if (m_includeAllOption == includeAll) {
        return;
    }
    m_includeAllOption = includeAll;
    emit includeAllOptionChanged();
    loadCategories();
}

void CategoryModel::loadCategories()
{
    beginResetModel();
    m_categories.clear();

    const QVariantList list = DatabaseManager::instance().getCategories();
    for (const QVariant& v : list) {
        const QVariantMap map = v.toMap();
        Category c;
        c.id = map[QStringLiteral("category_id")].toInt();
        c.name = map[QStringLiteral("category_name")].toString();
        m_categories.append(c);
    }

    // Chỉ thêm danh mục ảo "Tất cả" (-1) khi bật includeAllOption (POS / bộ lọc)
    if (m_includeAllOption) {
        Category all;
        all.id = -1;
        all.name = QStringLiteral("Tất cả");
        m_categories.prepend(all);
    }

    endResetModel();
    emit countChanged();
}

int CategoryModel::indexOfCategoryId(int categoryId) const
{
    for (int i = 0; i < m_categories.size(); ++i) {
        if (m_categories[i].id == categoryId) {
            return i;
        }
    }
    return -1;
}

int CategoryModel::categoryIdAt(int index) const
{
    if (index < 0 || index >= m_categories.size()) {
        return -1;
    }
    return m_categories[index].id;
}

QString CategoryModel::categoryNameAt(int index) const
{
    if (index < 0 || index >= m_categories.size()) {
        return QString();
    }
    return m_categories[index].name;
}
