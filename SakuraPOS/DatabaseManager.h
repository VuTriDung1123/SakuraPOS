#pragma once
#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariantList>
#include <QVariantMap>
#include <QDebug>

class DatabaseManager : public QObject
{
    Q_OBJECT

public:
    static DatabaseManager& instance() {
        static DatabaseManager instance;
        return instance;
    }

    DatabaseManager(const DatabaseManager&) = delete;
    void operator=(const DatabaseManager&) = delete;

    bool initializeDatabase();

    // --- CÁC HÀM NGHIỆP VỤ THỰC TẾ ---

    // 1. Phân hệ User (Xác thực)
    Q_INVOKABLE QVariantMap loginUser(const QString& username, const QString& password);

    // --- Phân hệ Admin ---
    Q_INVOKABLE bool addCategory(const QString& categoryName);
    Q_INVOKABLE bool deleteProduct(int productId);
    Q_INVOKABLE QVariantList getAllOrders();
    Q_INVOKABLE bool deleteCategory(int categoryId);
    Q_INVOKABLE bool addProduct(int categoryId, const QString& name, double price, const QString& imagePath);
    // --- Phân hệ Nhân viên ---
    Q_INVOKABLE bool addUser(const QString& username, const QString& password, const QString& fullName);

    // 2. Phân hệ Menu (Lấy danh mục & Món ăn)
    QVariantList getCategories();
    QVariantList getProducts(int categoryId = -1); // -1 để lấy toàn bộ món

    // 3. Phân hệ Bán hàng (Orders & Chi tiết)
    int createOrder(int userId, const QString& tableNumber); // Trả về order_id vừa tạo
    bool addOrderDetail(int orderId, int productId, int quantity, double unitPrice, const QString& notes);

private:
    explicit DatabaseManager(QObject* parent = nullptr);
    ~DatabaseManager() noexcept;

    bool createTables();
    bool createDefaultAdmin(); // Sinh tài khoản Admin đầu tiên

    QSqlDatabase m_db;
};

#endif // DATABASEMANAGER_H