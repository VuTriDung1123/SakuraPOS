#include "DatabaseManager.h"
#include <QCryptographicHash>

DatabaseManager::DatabaseManager(QObject* parent) : QObject(parent)
{
}

DatabaseManager::~DatabaseManager() noexcept
{
    if (m_db.isOpen()) {
        m_db.close();
    }
}

bool DatabaseManager::initializeDatabase()
{
    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName("sakurapos.db");

    if (!m_db.open()) {
        qCritical() << "Loi mo CSDL:" << m_db.lastError().text();
        return false;
    }

    QSqlQuery pragmaQuery(m_db);
    pragmaQuery.exec("PRAGMA foreign_keys = ON;");

    if (!createTables()) {
        return false;
    }

    // Luôn đảm bảo có ít nhất 1 tài khoản quản lý để đăng nhập
    createDefaultAdmin();

    qDebug() << "Khoi tao CSDL SakuraPOS hoan tat!";
    return true;
}

bool DatabaseManager::createTables()
{
    QSqlQuery query(m_db);

    // 1. Bảng Users
    QString createUsersTable = R"(
        CREATE TABLE IF NOT EXISTS Users (
            user_id INTEGER PRIMARY KEY AUTOINCREMENT,
            username TEXT NOT NULL UNIQUE,
            password_hash TEXT NOT NULL,
            full_name TEXT NOT NULL,
            role TEXT NOT NULL CHECK(role IN ('Admin', 'Cashier'))
        )
    )";
    if (!query.exec(createUsersTable)) return false;

    // 2. Bảng Categories
    QString createCategoriesTable = R"(
        CREATE TABLE IF NOT EXISTS Categories (
            category_id INTEGER PRIMARY KEY AUTOINCREMENT,
            category_name TEXT NOT NULL UNIQUE
        )
    )";
    if (!query.exec(createCategoriesTable)) return false;

    // 3. Bảng Products
    QString createProductsTable = R"(
        CREATE TABLE IF NOT EXISTS Products (
            product_id INTEGER PRIMARY KEY AUTOINCREMENT,
            category_id INTEGER,
            product_name TEXT NOT NULL,
            price REAL NOT NULL,
            image_path TEXT,
            is_available INTEGER DEFAULT 1,
            FOREIGN KEY (category_id) REFERENCES Categories(category_id)
        )
    )";
    if (!query.exec(createProductsTable)) return false;

    // 4. Bảng Orders (MỚI)
    QString createOrdersTable = R"(
        CREATE TABLE IF NOT EXISTS Orders (
            order_id INTEGER PRIMARY KEY AUTOINCREMENT,
            user_id INTEGER,
            table_number TEXT,
            total_amount REAL DEFAULT 0.0,
            status TEXT DEFAULT 'Pending' CHECK(status IN ('Pending', 'Paid', 'Cancelled')),
            created_at TEXT DEFAULT CURRENT_TIMESTAMP,
            FOREIGN KEY (user_id) REFERENCES Users(user_id)
        )
    )";
    if (!query.exec(createOrdersTable)) return false;

    // 5. Bảng OrderDetails (MỚI)
    QString createOrderDetailsTable = R"(
        CREATE TABLE IF NOT EXISTS OrderDetails (
            detail_id INTEGER PRIMARY KEY AUTOINCREMENT,
            order_id INTEGER,
            product_id INTEGER,
            quantity INTEGER NOT NULL CHECK(quantity > 0),
            unit_price REAL NOT NULL,
            notes TEXT,
            FOREIGN KEY (order_id) REFERENCES Orders(order_id) ON DELETE CASCADE,
            FOREIGN KEY (product_id) REFERENCES Products(product_id)
        )
    )";
    if (!query.exec(createOrderDetailsTable)) return false;

    return true;
}

bool DatabaseManager::createDefaultAdmin()
{
    QSqlQuery query(m_db);
    query.exec("SELECT COUNT(*) FROM Users");
    if (query.next() && query.value(0).toInt() == 0) {
        // Mã hóa SHA-256 cho mật khẩu "admin123"
        QString defaultPassword = "admin";
        QByteArray passwordHash = QCryptographicHash::hash(defaultPassword.toUtf8(), QCryptographicHash::Sha256).toHex();

        query.prepare("INSERT INTO Users (username, password_hash, full_name, role) VALUES (:username, :hash, :fullname, :role)");
        query.bindValue(":username", "admin");
        query.bindValue(":hash", passwordHash);
        query.bindValue(":fullname", "Administrator");
        query.bindValue(":role", "Admin");

        if (query.exec()) {
            qDebug() << "Da tao tai khoan Admin: Tên đăng nhập: admin | Mật khẩu: admin";
            return true;
        }
    }
    return false;
}


QVariantList DatabaseManager::getCategories()
{
    QVariantList list;
    QSqlQuery query("SELECT category_id, category_name FROM Categories", m_db);
    while (query.next()) {
        QVariantMap map;
        map["category_id"] = query.value("category_id");
        map["category_name"] = query.value("category_name");
        list.append(map);
    }
    return list;
}

QVariantList DatabaseManager::getProducts(int categoryId)
{
    QVariantList list;
    QSqlQuery query(m_db);

    if (categoryId == -1) {
        query.prepare("SELECT product_id, category_id, product_name, price, image_path, is_available FROM Products");
    }
    else {
        query.prepare("SELECT product_id, category_id, product_name, price, image_path, is_available FROM Products WHERE category_id = :catId");
        query.bindValue(":catId", categoryId);
    }

    if (query.exec()) {
        while (query.next()) {
            QVariantMap map;
            map["product_id"] = query.value("product_id");
            map["category_id"] = query.value("category_id");
            map["product_name"] = query.value("product_name");
            map["price"] = query.value("price");
            map["image_path"] = query.value("image_path");
            map["is_available"] = query.value("is_available");
            list.append(map);
        }
    }
    return list;
}

int DatabaseManager::createOrder(int userId, const QString& tableNumber)
{
    QSqlQuery query(m_db);
    query.prepare("INSERT INTO Orders (user_id, table_number, status) VALUES (:userId, :table, 'Pending')");
    query.bindValue(":userId", userId);
    query.bindValue(":table", tableNumber);

    if (query.exec()) {
        return query.lastInsertId().toInt(); // Trả về ID của hóa đơn vừa tạo để dùng cho OrderDetails
    }
    return -1;
}

bool DatabaseManager::addOrderDetail(int orderId, int productId, int quantity, double unitPrice, const QString& notes)
{
    QSqlQuery query(m_db);
    query.prepare("INSERT INTO OrderDetails (order_id, product_id, quantity, unit_price, notes) VALUES (:orderId, :productId, :quantity, :price, :notes)");
    query.bindValue(":orderId", orderId);
    query.bindValue(":productId", productId);
    query.bindValue(":quantity", quantity);
    query.bindValue(":price", unitPrice);
    query.bindValue(":notes", notes);

    return query.exec();
}

QVariantMap DatabaseManager::loginUser(const QString& username, const QString& password)
{
    QVariantMap result;
    result["success"] = false;

    QByteArray passwordHash = QCryptographicHash::hash(password.toUtf8(), QCryptographicHash::Sha256).toHex();

    QSqlQuery query(m_db);
    // Lấy thêm user_id để sau này lưu vào hóa đơn
    query.prepare("SELECT user_id, full_name, role FROM Users WHERE username = :username AND password_hash = :hash");
    query.bindValue(":username", username);
    query.bindValue(":hash", passwordHash);

    if (query.exec() && query.next()) {
        result["success"] = true;
        result["userId"] = query.value("user_id").toInt();
        result["fullName"] = query.value("full_name").toString();
        result["role"] = query.value("role").toString();
    }
    return result;
}

bool DatabaseManager::deleteCategory(int categoryId)
{
    QSqlQuery query(m_db);

    // 1. Phải xóa các món ăn thuộc danh mục này trước (Gỡ lỗi khóa ngoại)
    query.prepare("DELETE FROM Products WHERE category_id = :id");
    query.bindValue(":id", categoryId);
    query.exec();

    // 2. Sau đó mới xóa danh mục
    query.prepare("DELETE FROM Categories WHERE category_id = :id");
    query.bindValue(":id", categoryId);
    return query.exec();
}

bool DatabaseManager::addUser(const QString& username, const QString& password, const QString& fullName)
{
    // Mã hóa mật khẩu nhân viên trước khi lưu
    QByteArray passwordHash = QCryptographicHash::hash(password.toUtf8(), QCryptographicHash::Sha256).toHex();

    QSqlQuery query(m_db);
    // Mặc định gán quyền là 'Cashier' (Thu ngân)
    query.prepare("INSERT INTO Users (username, password_hash, full_name, role) VALUES (:username, :hash, :fullname, 'Cashier')");
    query.bindValue(":username", username);
    query.bindValue(":hash", passwordHash);
    query.bindValue(":fullname", fullName);

    return query.exec();
}

bool DatabaseManager::addProduct(int categoryId, const QString& name, double price, const QString& imagePath)
{
    QSqlQuery query(m_db);  
    // Đã bổ sung biến :img để lưu đường dẫn hình ảnh
    query.prepare("INSERT INTO Products (category_id, product_name, price, image_path) VALUES (:cat, :name, :price, :img)");
    query.bindValue(":cat", categoryId);
    query.bindValue(":name", name);
    query.bindValue(":price", price);
    query.bindValue(":img", imagePath);
    return query.exec();
}

bool DatabaseManager::deleteProduct(int productId)
{
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM Products WHERE product_id = :id");
    query.bindValue(":id", productId);
    return query.exec();
}

QVariantList DatabaseManager::getAllOrders()
{
    QVariantList list;
    QSqlQuery query("SELECT order_id, table_number, total_amount, created_at FROM Orders ORDER BY created_at DESC", m_db);
    while (query.next()) {
        QVariantMap map;
        map["orderId"] = query.value("order_id");
        map["tableNumber"] = query.value("table_number");
        map["totalAmount"] = query.value("total_amount");
        map["createdAt"] = query.value("created_at");
        list.append(map);
    }
    return list;
}

bool DatabaseManager::addCategory(const QString& categoryName)
{
    QSqlQuery query(m_db);
    query.prepare("INSERT INTO Categories (category_name) VALUES (:name)");
    query.bindValue(":name", categoryName);
    return query.exec();
}