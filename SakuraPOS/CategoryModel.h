#pragma once
#ifndef CATEGORYMODEL_H
#define CATEGORYMODEL_H

#include <QAbstractListModel>
#include <QList>

// Cấu trúc lưu trữ dữ liệu của 1 danh mục
struct Category {
    int id;
    QString name;
};

class CategoryModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum CategoryRoles {
        IdRole = Qt::UserRole + 1,
        NameRole
    };

    explicit CategoryModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Hàm load lại dữ liệu nếu sau này Admin thêm bớt danh mục
    Q_INVOKABLE void loadCategories();

private:
    QList<Category> m_categories;
};

#endif // CATEGORYMODEL_H