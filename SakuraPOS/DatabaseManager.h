#pragma once
#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariantList>
#include <QVariantMap>
#include <QHash>
#include <QDebug>

class DatabaseManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool isDatabaseReady READ isDatabaseReady NOTIFY databaseStatusChanged)
    Q_PROPERTY(QString databaseMode READ databaseMode NOTIFY databaseStatusChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
    static DatabaseManager& instance() {
        static DatabaseManager instance;
        return instance;
    }

    DatabaseManager(const DatabaseManager&) = delete;
    void operator=(const DatabaseManager&) = delete;

    bool initializeDatabase();

    // Trạng thái DB & lỗi mới nhất cho UI
    bool isDatabaseReady() const { return m_isDatabaseReady; }
    QString databaseMode() const { return m_databaseMode; }
    QString lastError() const { return m_lastError; }
    bool isPostgres() const { return m_isPostgres; }
    Q_INVOKABLE QString getLastError() const { return m_lastError; }

    // --- CÁC HÀM NGHIỆP VỤ THỰC TẾ ---

    // 1. Phân hệ User (Xác thực)
    Q_INVOKABLE QVariantMap loginUser(const QString& username, const QString& password);

    // --- Phân hệ Admin ---
    Q_INVOKABLE bool addCategory(const QString& categoryName);
    Q_INVOKABLE bool deleteCategory(int categoryId);
    Q_INVOKABLE bool addProduct(int categoryId, const QString& name, double price, const QString& imagePath);
    Q_INVOKABLE bool deleteProduct(int productId);
    Q_INVOKABLE QVariantList getAllOrders();

    // --- Phân hệ Nhân viên ---
    Q_INVOKABLE bool addUser(const QString& username, const QString& password, const QString& fullName);

    // 2. Phân hệ Menu (Lấy danh mục & Món ăn)
    QVariantList getCategories();
    QVariantList getProducts(int categoryId = -1); // -1 để lấy toàn bộ món

    // 3. Phân hệ Bán hàng (Orders & Chi tiết)
    int createOrder(int userId, const QString& tableNumber, double totalAmount);
    bool addOrderDetail(int orderId, int productId, int quantity, double unitPrice, const QString& notes, const QString& productName = QString());
    int checkoutOrder(int userId, const QString& tableNumber, const QVariantList& items, double discountPercent = 0.0);

signals:
    void databaseStatusChanged();
    void lastErrorChanged();

private:
    explicit DatabaseManager(QObject* parent = nullptr);
    ~DatabaseManager() noexcept;

    void closeDatabase();
    void setLastError(const QString& error);
    void clearLastError();

    QHash<QString, QString> loadEnvConfig() const;
    QString resolveSqlitePath(const QHash<QString, QString>& env) const;
    bool openPostgresConnection(const QHash<QString, QString>& env);
    bool openSqliteConnection(const QHash<QString, QString>& env);
    bool isPlaceholderValue(const QString& value) const;

    bool createTables();
    bool migrateSchema();
    bool sqliteHasColumn(const QString& tableName, const QString& columnName);
    bool createDefaultAdmin();

    QSqlDatabase m_db;
    QString m_connectionName;
    bool m_isPostgres = false;
    bool m_isDatabaseReady = false;
    QString m_databaseMode;
    QString m_lastError;
};

#endif // DATABASEMANAGER_H
