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
    Q_PROPERTY(bool includeAllOption READ includeAllOption WRITE setIncludeAllOption NOTIFY includeAllOptionChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum CategoryRoles {
        IdRole = Qt::UserRole + 1,
        NameRole
    };

    explicit CategoryModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool includeAllOption() const { return m_includeAllOption; }
    void setIncludeAllOption(bool includeAll);
    int count() const { return m_categories.count(); }

    // Tải lại danh mục từ CSDL
    Q_INVOKABLE void loadCategories();
    Q_INVOKABLE int indexOfCategoryId(int categoryId) const;
    Q_INVOKABLE int categoryIdAt(int index) const;
    Q_INVOKABLE QString categoryNameAt(int index) const;

signals:
    void includeAllOptionChanged();
    void countChanged();

private:
    QList<Category> m_categories;
    bool m_includeAllOption = true;
};

#endif // CATEGORYMODEL_H
