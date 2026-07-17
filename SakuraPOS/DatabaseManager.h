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
    bool verifyLogin(const QString& username, const QString& password, QString& outRole, QString& outFullName);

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