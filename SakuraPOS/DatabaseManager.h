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

    // Trạng thái phiên đăng nhập tập trung ở Backend (Single Source of Truth)
    Q_PROPERTY(int currentUserId READ currentUserId NOTIFY sessionChanged)
    Q_PROPERTY(QString currentUserName READ currentUserName NOTIFY sessionChanged)
    Q_PROPERTY(QString currentUserRole READ currentUserRole NOTIFY sessionChanged)
    Q_PROPERTY(bool isLoggedIn READ isLoggedIn NOTIFY sessionChanged)
    Q_PROPERTY(bool isAdmin READ isAdmin NOTIFY sessionChanged)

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
    Q_INVOKABLE QString toImageUrl(const QString& rawPath) const { return normalizeImageUrl(rawPath); }
    Q_INVOKABLE QString urlToLocalPath(const QString& urlStr) const;
    Q_INVOKABLE bool saveTextFile(const QString& filePath, const QString& content);
    static QString normalizeImageUrl(const QString& rawPath);

    // Trạng thái phiên làm việc
    int currentUserId() const { return m_currentUserId; }
    QString currentUserName() const { return m_currentUserName; }
    QString currentUserRole() const { return m_currentUserRole; }
    bool isLoggedIn() const { return m_currentUserId > 0; }
    bool isAdmin() const { return m_currentUserId > 0 && m_currentUserRole == QStringLiteral("Admin"); }

    // --- CÁC HÀM NGHIỆP VỤ THỰC TẾ ---

    // 1. Phân hệ User (Xác thực & Phiên làm việc)
    Q_INVOKABLE QVariantMap loginUser(const QString& username, const QString& password);
    Q_INVOKABLE void logout();
    Q_INVOKABLE bool changePassword(const QString& oldPassword, const QString& newPassword);

    // --- Phân hệ Admin (Bắt buộc quyền Admin ở Backend) ---
    Q_INVOKABLE bool addCategory(const QString& categoryName);
    Q_INVOKABLE bool updateCategory(int categoryId, const QString& newName);
    Q_INVOKABLE int getProductCountInCategory(int categoryId);
    Q_INVOKABLE bool deleteCategory(int categoryId);
    Q_INVOKABLE bool addProduct(int categoryId, const QString& name, double price, const QString& imagePath);
    Q_INVOKABLE bool updateProduct(int productId, int categoryId, const QString& name, double price, const QString& imagePath, bool isAvailable);
    Q_INVOKABLE bool setProductAvailability(int productId, bool isAvailable);
    Q_INVOKABLE bool deleteProduct(int productId);
    Q_INVOKABLE QVariantList getAllOrders();
    Q_INVOKABLE QVariantList getOrdersByPeriod(const QString& period = QStringLiteral("all"));
    Q_INVOKABLE QVariantList getOrderDetails(int orderId);
    Q_INVOKABLE QVariantMap getRevenueSummary(const QString& period = QStringLiteral("today"));
    Q_INVOKABLE QVariantList getBestSellers(const QString& period = QStringLiteral("month"), int limit = 10);
    Q_INVOKABLE bool cancelOrder(int orderId);
    Q_INVOKABLE bool exportRevenueCsv(const QString& filePath, const QString& period = QStringLiteral("all"));

    // --- Phân hệ Nhân viên (Bắt buộc quyền Admin ở Backend) ---
    Q_INVOKABLE bool addUser(const QString& username, const QString& password, const QString& fullName);
    Q_INVOKABLE QVariantList getAllUsers();
    Q_INVOKABLE bool deleteUser(int userId);
    Q_INVOKABLE bool resetUserPassword(int userId, const QString& newPassword);

    // 2. Phân hệ Menu (Lấy danh mục & Món ăn)
    QVariantList getCategories();
    QVariantList getProducts(int categoryId = -1); // -1 để lấy toàn bộ món

    // 3. Phân hệ Bán hàng (Orders & Chi tiết - Bắt buộc đã đăng nhập)
    int createOrder(int userId, const QString& tableNumber, double totalAmount);
    bool addOrderDetail(int orderId, int productId, int quantity, double unitPrice, const QString& notes, const QString& productName = QString());
    int checkoutOrder(int userId, const QString& tableNumber, const QVariantList& items, double discountPercent = 0.0);

signals:
    void databaseStatusChanged();
    void lastErrorChanged();
    void sessionChanged();

private:
    explicit DatabaseManager(QObject* parent = nullptr);
    ~DatabaseManager() noexcept;

    struct LoginThrottle {
        int failedAttempts = 0;
        qint64 lockedUntilMs = 0;
    };

    void closeDatabase();
    void setLastError(const QString& error);
    void clearLastError();

    // Bảo mật: PBKDF2-HMAC-SHA256 + Constant-Time Compare + RBAC
    static QString hashPassword(const QString& password);
    static bool verifyPassword(const QString& password, const QString& storedHash, bool* needsUpgrade = nullptr);
    static bool constantTimeEquals(const QByteArray& a, const QByteArray& b);
    bool requireAuthenticated(const QString& action);
    bool requireAdmin(const QString& action);

    QHash<QString, QString> loadEnvConfig() const;
    QString resolveSqlitePath(const QHash<QString, QString>& env) const;
    bool openPostgresConnection(const QHash<QString, QString>& env);
    bool openSqliteConnection(const QHash<QString, QString>& env);
    bool isPlaceholderValue(const QString& value) const;

    bool createTables();
    bool migrateSchema();
    bool sqliteHasColumn(const QString& tableName, const QString& columnName);
    bool createDefaultAdmin();
    QString buildPeriodWhereClause(const QString& period, const QString& columnExpr) const;
    static QString escapeCsvField(const QString& value);

    QSqlDatabase m_db;
    QString m_connectionName;
    bool m_isPostgres = false;
    bool m_isDatabaseReady = false;
    QString m_databaseMode;
    QString m_lastError;

    // Session state
    int m_currentUserId = -1;
    QString m_currentUserName;
    QString m_currentUserRole;
    QHash<QString, LoginThrottle> m_loginThrottles;
};

#endif // DATABASEMANAGER_H
