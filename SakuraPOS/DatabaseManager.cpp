#include "DatabaseManager.h"
#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QCoreApplication>
#include <QDir>
#include <QStringConverter>
#include <QtMath>
#include <algorithm>
#include <cmath>

DatabaseManager::DatabaseManager(QObject* parent)
    : QObject(parent),
      m_connectionName(QStringLiteral("SakuraPOS_MainConn")),
      m_databaseMode(QStringLiteral("Chưa kết nối"))
{
}

DatabaseManager::~DatabaseManager() noexcept
{
    closeDatabase();
}

void DatabaseManager::closeDatabase()
{
    if (m_db.isValid()) {
        if (m_db.isOpen()) {
            m_db.close();
        }
        m_db = QSqlDatabase();
    }
    if (QCoreApplication::instance() != nullptr
        && !m_connectionName.isEmpty()
        && QSqlDatabase::contains(m_connectionName)) {
        QSqlDatabase::removeDatabase(m_connectionName);
    }
}

void DatabaseManager::setLastError(const QString& error)
{
    if (m_lastError != error) {
        m_lastError = error;
        emit lastErrorChanged();
    }
    if (!error.isEmpty()) {
        qWarning() << "[DatabaseManager]" << error;
    }
}

void DatabaseManager::clearLastError()
{
    if (!m_lastError.isEmpty()) {
        m_lastError.clear();
        emit lastErrorChanged();
    }
}

bool DatabaseManager::isPlaceholderValue(const QString& value) const
{
    const QString trimmed = value.trimmed();
    if (trimmed.isEmpty()) {
        return true;
    }
    const QString lower = trimmed.toLower();
    return lower.contains(QStringLiteral("xxxxxxxx"))
        || lower == QStringLiteral("mat_khau_cua_ban")
        || lower == QStringLiteral("your_password")
        || lower == QStringLiteral("changeme");
}

QHash<QString, QString> DatabaseManager::loadEnvConfig() const
{
    QHash<QString, QString> config;

    // Tìm file .env ở các thư mục ứng dụng, thư mục hiện tại và tối đa 3 cấp thư mục cha
    QStringList candidatePaths;
    auto addCandidate = [&candidatePaths](const QString& path) {
        const QString clean = QDir::cleanPath(path);
        if (!candidatePaths.contains(clean)) {
            candidatePaths.append(clean);
        }
    };

    const QString appDirPath = QCoreApplication::applicationDirPath();
    if (!appDirPath.isEmpty()) {
        QDir dir(appDirPath);
        for (int depth = 0; depth < 4; ++depth) {
            addCandidate(dir.filePath(QStringLiteral(".env")));
            addCandidate(dir.filePath(QStringLiteral("SakuraPOS/.env")));
            if (!dir.cdUp()) {
                break;
            }
        }
    }

    QDir cwd(QDir::currentPath());
    for (int depth = 0; depth < 3; ++depth) {
        addCandidate(cwd.filePath(QStringLiteral(".env")));
        addCandidate(cwd.filePath(QStringLiteral("SakuraPOS/.env")));
        if (!cwd.cdUp()) {
            break;
        }
    }

    for (const QString& envPath : candidatePaths) {
        QFile file(envPath);
        if (!file.exists() || !file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            continue;
        }

        QTextStream in(&file);
        in.setEncoding(QStringConverter::Utf8);
        while (!in.atEnd()) {
            QString line = in.readLine().trimmed();
            if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
                continue;
            }
            if (line.startsWith(QStringLiteral("export "))) {
                line = line.mid(7).trimmed();
            }
            const int eqIdx = line.indexOf(QLatin1Char('='));
            if (eqIdx <= 0) {
                continue;
            }
            const QString key = line.left(eqIdx).trimmed();
            QString val = line.mid(eqIdx + 1).trimmed();

            // Gỡ dấu nháy bao quanh nếu có
            if (val.size() >= 2 &&
                ((val.startsWith(QLatin1Char('"')) && val.endsWith(QLatin1Char('"'))) ||
                 (val.startsWith(QLatin1Char('\'')) && val.endsWith(QLatin1Char('\''))))) {
                val = val.mid(1, val.size() - 2);
            }
            config.insert(key, val);
        }
        qDebug() << "[DatabaseManager] Da nap cau hinh .env tu:" << envPath;
        break;
    }

    // Biến môi trường hệ thống có độ ưu tiên cao hơn file .env
    const QStringList knownKeys = {
        QStringLiteral("DB_MODE"),
        QStringLiteral("SUPABASE_HOST"),
        QStringLiteral("SUPABASE_PORT"),
        QStringLiteral("SUPABASE_DB"),
        QStringLiteral("SUPABASE_USER"),
        QStringLiteral("SUPABASE_PASSWORD"),
        QStringLiteral("SUPABASE_SSLMODE"),
        QStringLiteral("SQLITE_PATH")
    };
    for (const QString& key : knownKeys) {
        const QString sysVal = qEnvironmentVariable(key.toUtf8().constData());
        if (!sysVal.isEmpty()) {
            config.insert(key, sysVal);
        }
    }

    return config;
}

QString DatabaseManager::resolveSqlitePath(const QHash<QString, QString>& env) const
{
    const QString customPath = env.value(QStringLiteral("SQLITE_PATH")).trimmed();
    if (!customPath.isEmpty()) {
        QFileInfo customInfo(customPath);
        if (customInfo.isAbsolute()) {
            return QDir::cleanPath(customPath);
        }
        const QString baseDir = !QCoreApplication::applicationDirPath().isEmpty()
            ? QCoreApplication::applicationDirPath()
            : QDir::currentPath();
        return QDir::cleanPath(QDir(baseDir).filePath(customPath));
    }

    // Ưu tiên tái sử dụng file sakurapos.db hiện có nếu đang chạy từ môi trường phát triển
    QStringList searchDirs;
    if (!QCoreApplication::applicationDirPath().isEmpty()) {
        QDir dir(QCoreApplication::applicationDirPath());
        for (int depth = 0; depth < 3; ++depth) {
            searchDirs.append(dir.absolutePath());
            searchDirs.append(dir.filePath(QStringLiteral("SakuraPOS")));
            if (!dir.cdUp()) {
                break;
            }
        }
    }
    searchDirs.append(QDir::currentPath());
    searchDirs.append(QDir(QDir::currentPath()).filePath(QStringLiteral("SakuraPOS")));

    for (const QString& d : searchDirs) {
        const QString candidate = QDir::cleanPath(QDir(d).filePath(QStringLiteral("sakurapos.db")));
        if (QFileInfo::exists(candidate)) {
            return candidate;
        }
    }

    const QString fallbackDir = !QCoreApplication::applicationDirPath().isEmpty()
        ? QCoreApplication::applicationDirPath()
        : QDir::currentPath();
    return QDir::cleanPath(QDir(fallbackDir).filePath(QStringLiteral("sakurapos.db")));
}

bool DatabaseManager::openPostgresConnection(const QHash<QString, QString>& env)
{
    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QPSQL"))) {
        setLastError(QStringLiteral("Driver PostgreSQL (QPSQL) chưa khả dụng trong bản Qt hiện tại."));
        return false;
    }

    const QString host = env.value(QStringLiteral("SUPABASE_HOST")).trimmed();
    const QString user = env.value(QStringLiteral("SUPABASE_USER")).trimmed();
    const QString pass = env.value(QStringLiteral("SUPABASE_PASSWORD"));
    const QString dbName = env.value(QStringLiteral("SUPABASE_DB"), QStringLiteral("postgres")).trimmed();
    const QString sslMode = env.value(QStringLiteral("SUPABASE_SSLMODE"), QStringLiteral("require")).trimmed();
    bool portOk = false;
    int port = env.value(QStringLiteral("SUPABASE_PORT"), QStringLiteral("5432")).trimmed().toInt(&portOk);
    if (!portOk || port <= 0 || port > 65535) {
        port = 5432;
    }

    if (isPlaceholderValue(host) || isPlaceholderValue(user) || isPlaceholderValue(pass)) {
        setLastError(QStringLiteral("Thông tin kết nối Supabase trong .env chưa đầy đủ hoặc vẫn là giá trị mẫu."));
        return false;
    }

    closeDatabase();
    m_db = QSqlDatabase::addDatabase(QStringLiteral("QPSQL"), m_connectionName);
    m_db.setHostName(host);
    m_db.setPort(port);
    m_db.setDatabaseName(dbName.isEmpty() ? QStringLiteral("postgres") : dbName);
    m_db.setUserName(user);
    m_db.setPassword(pass);

    // Bắt buộc SSL (mặc định sslmode=require) và giới hạn timeout kết nối để tránh treo UI
    const QString effectiveSsl = sslMode.isEmpty() ? QStringLiteral("require") : sslMode;
    m_db.setConnectOptions(QStringLiteral("sslmode=%1;connect_timeout=5").arg(effectiveSsl));

    if (!m_db.open()) {
        const QString err = m_db.lastError().text();
        closeDatabase();
        setLastError(QStringLiteral("Không thể kết nối Supabase PostgreSQL: %1").arg(err));
        return false;
    }

    m_isPostgres = true;
    m_databaseMode = QStringLiteral("Supabase (PostgreSQL)");
    return true;
}

bool DatabaseManager::openSqliteConnection(const QHash<QString, QString>& env)
{
    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE"))) {
        setLastError(QStringLiteral("Driver SQLite (QSQLITE) không khả dụng."));
        return false;
    }

    const QString dbPath = resolveSqlitePath(env);
    QDir().mkpath(QFileInfo(dbPath).absolutePath());

    closeDatabase();
    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    m_db.setDatabaseName(dbPath);

    if (!m_db.open()) {
        const QString err = m_db.lastError().text();
        closeDatabase();
        setLastError(QStringLiteral("Không thể mở SQLite (%1): %2").arg(dbPath, err));
        return false;
    }

    QSqlQuery pragmaQuery(m_db);
    pragmaQuery.exec(QStringLiteral("PRAGMA foreign_keys = ON;"));
    pragmaQuery.exec(QStringLiteral("PRAGMA busy_timeout = 5000;"));
    pragmaQuery.exec(QStringLiteral("PRAGMA journal_mode = WAL;"));

    m_isPostgres = false;
    m_databaseMode = QStringLiteral("SQLite (Local)");
    qDebug() << "[DatabaseManager] Da mo SQLite tai:" << dbPath;
    return true;
}

bool DatabaseManager::initializeDatabase()
{
    if (QCoreApplication::instance() != nullptr) {
        connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit,
                this, &DatabaseManager::closeDatabase, Qt::UniqueConnection);
    }
    clearLastError();
    m_isDatabaseReady = false;

    const QHash<QString, QString> env = loadEnvConfig();
    const QString mode = env.value(QStringLiteral("DB_MODE"), QStringLiteral("auto")).trimmed().toLower();

    bool connected = false;
    QString fallbackWarning;

    if (mode == QStringLiteral("sqlite") || mode == QStringLiteral("local")) {
        connected = openSqliteConnection(env);
    } else if (mode == QStringLiteral("supabase") || mode == QStringLiteral("postgres") || mode == QStringLiteral("postgresql")) {
        connected = openPostgresConnection(env);
    } else {
        // Dual-Mode (auto): ưu tiên Supabase nếu cấu hình hợp lệ, tự động fallback về SQLite nếu lỗi/offline
        const bool hasSupabaseConfig =
            !isPlaceholderValue(env.value(QStringLiteral("SUPABASE_HOST"))) &&
            !isPlaceholderValue(env.value(QStringLiteral("SUPABASE_USER"))) &&
            !isPlaceholderValue(env.value(QStringLiteral("SUPABASE_PASSWORD")));

        if (hasSupabaseConfig) {
            connected = openPostgresConnection(env);
            if (!connected) {
                fallbackWarning = m_lastError;
                qWarning() << "[DatabaseManager] Khong the ket noi Supabase, dang chuyen sang che do SQLite cuc bo (Fallback).";
                connected = openSqliteConnection(env);
                if (connected) {
                    m_databaseMode = QStringLiteral("SQLite (Local - Fallback)");
                }
            }
        } else {
            connected = openSqliteConnection(env);
        }
    }

    if (!connected) {
        m_databaseMode = QStringLiteral("Lỗi kết nối");
        emit databaseStatusChanged();
        return false;
    }

    if (!createTables() || !migrateSchema()) {
        closeDatabase();
        m_databaseMode = QStringLiteral("Lỗi khởi tạo bảng");
        emit databaseStatusChanged();
        return false;
    }

    createDefaultAdmin();

    m_isDatabaseReady = true;
    if (fallbackWarning.isEmpty()) {
        clearLastError();
    } else {
        setLastError(QStringLiteral("Đã chuyển sang SQLite cục bộ do không kết nối được Supabase (%1)").arg(fallbackWarning));
    }
    emit databaseStatusChanged();

    qDebug() << "[DatabaseManager] Khoi tao CSDL SakuraPOS hoan tat! Che do:" << m_databaseMode;
    return true;
}

bool DatabaseManager::createTables()
{
    QSqlQuery query(m_db);

    const QString pkDef = m_isPostgres
        ? QStringLiteral("SERIAL PRIMARY KEY")
        : QStringLiteral("INTEGER PRIMARY KEY AUTOINCREMENT");
    const QString realType = m_isPostgres
        ? QStringLiteral("DOUBLE PRECISION")
        : QStringLiteral("REAL");

    // 1. Bảng Users
    const QString createUsersTable = QStringLiteral(R"(
        CREATE TABLE IF NOT EXISTS Users (
            user_id %1,
            username TEXT NOT NULL UNIQUE,
            password_hash TEXT NOT NULL,
            full_name TEXT NOT NULL,
            role TEXT NOT NULL CHECK(role IN ('Admin', 'Cashier')),
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
        )
    )").arg(pkDef);
    if (!query.exec(createUsersTable)) {
        setLastError(QStringLiteral("Lỗi tạo bảng Users: %1").arg(query.lastError().text()));
        return false;
    }

    // 2. Bảng Categories
    const QString createCategoriesTable = QStringLiteral(R"(
        CREATE TABLE IF NOT EXISTS Categories (
            category_id %1,
            category_name TEXT NOT NULL UNIQUE,
            display_order INTEGER DEFAULT 0
        )
    )").arg(pkDef);
    if (!query.exec(createCategoriesTable)) {
        setLastError(QStringLiteral("Lỗi tạo bảng Categories: %1").arg(query.lastError().text()));
        return false;
    }

    // 3. Bảng Products (hỗ trợ soft-delete is_deleted để không làm hỏng khóa ngoại hóa đơn cũ)
    const QString createProductsTable = QStringLiteral(R"(
        CREATE TABLE IF NOT EXISTS Products (
            product_id %1,
            category_id INTEGER,
            product_name TEXT NOT NULL,
            price %2 NOT NULL CHECK(price >= 0),
            image_path TEXT DEFAULT '',
            is_available INTEGER DEFAULT 1,
            is_deleted INTEGER DEFAULT 0,
            FOREIGN KEY (category_id) REFERENCES Categories(category_id) ON DELETE SET NULL
        )
    )").arg(pkDef, realType);
    if (!query.exec(createProductsTable)) {
        setLastError(QStringLiteral("Lỗi tạo bảng Products: %1").arg(query.lastError().text()));
        return false;
    }

    // 4. Bảng Orders
    const QString createOrdersTable = QStringLiteral(R"(
        CREATE TABLE IF NOT EXISTS Orders (
            order_id %1,
            user_id INTEGER,
            table_number TEXT,
            total_amount %2 DEFAULT 0.0 CHECK(total_amount >= 0),
            status TEXT DEFAULT 'Pending' CHECK(status IN ('Pending', 'Paid', 'Cancelled')),
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
            FOREIGN KEY (user_id) REFERENCES Users(user_id) ON DELETE SET NULL
        )
    )").arg(pkDef, realType);
    if (!query.exec(createOrdersTable)) {
        setLastError(QStringLiteral("Lỗi tạo bảng Orders: %1").arg(query.lastError().text()));
        return false;
    }

    // 5. Bảng OrderDetails (ON DELETE CASCADE theo Orders, ON DELETE SET NULL theo Products + lưu snapshot tên món)
    const QString createOrderDetailsTable = QStringLiteral(R"(
        CREATE TABLE IF NOT EXISTS OrderDetails (
            detail_id %1,
            order_id INTEGER NOT NULL,
            product_id INTEGER,
            product_name TEXT DEFAULT '',
            quantity INTEGER NOT NULL CHECK(quantity > 0),
            unit_price %2 NOT NULL CHECK(unit_price >= 0),
            notes TEXT DEFAULT '',
            FOREIGN KEY (order_id) REFERENCES Orders(order_id) ON DELETE CASCADE,
            FOREIGN KEY (product_id) REFERENCES Products(product_id) ON DELETE SET NULL
        )
    )").arg(pkDef, realType);
    if (!query.exec(createOrderDetailsTable)) {
        setLastError(QStringLiteral("Lỗi tạo bảng OrderDetails: %1").arg(query.lastError().text()));
        return false;
    }

    return true;
}

bool DatabaseManager::sqliteHasColumn(const QString& tableName, const QString& columnName)
{
    QSqlQuery query(m_db);
    if (!query.exec(QStringLiteral("PRAGMA table_info(%1)").arg(tableName))) {
        return false;
    }
    while (query.next()) {
        if (query.value(QStringLiteral("name")).toString().compare(columnName, Qt::CaseInsensitive) == 0) {
            return true;
        }
    }
    return false;
}

bool DatabaseManager::migrateSchema()
{
    QSqlQuery query(m_db);

    if (m_isPostgres) {
        const QStringList statements = {
            QStringLiteral("ALTER TABLE Users ADD COLUMN IF NOT EXISTS created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP"),
            QStringLiteral("ALTER TABLE Categories ADD COLUMN IF NOT EXISTS display_order INTEGER DEFAULT 0"),
            QStringLiteral("ALTER TABLE Products ADD COLUMN IF NOT EXISTS is_available INTEGER DEFAULT 1"),
            QStringLiteral("ALTER TABLE Products ADD COLUMN IF NOT EXISTS is_deleted INTEGER DEFAULT 0"),
            QStringLiteral("ALTER TABLE OrderDetails ADD COLUMN IF NOT EXISTS product_name TEXT DEFAULT ''"),
            QStringLiteral("ALTER TABLE OrderDetails ADD COLUMN IF NOT EXISTS notes TEXT DEFAULT ''")
        };
        for (const QString& sql : statements) {
            if (!query.exec(sql)) {
                setLastError(QStringLiteral("Lỗi nâng cấp schema PostgreSQL: %1").arg(query.lastError().text()));
                return false;
            }
        }
    } else {
        struct MigrationCol {
            QString table;
            QString column;
            QString alterSql;
        };
        const QList<MigrationCol> cols = {
            { QStringLiteral("Users"), QStringLiteral("created_at"),
              QStringLiteral("ALTER TABLE Users ADD COLUMN created_at TEXT DEFAULT ''") },
            { QStringLiteral("Categories"), QStringLiteral("display_order"),
              QStringLiteral("ALTER TABLE Categories ADD COLUMN display_order INTEGER DEFAULT 0") },
            { QStringLiteral("Products"), QStringLiteral("is_available"),
              QStringLiteral("ALTER TABLE Products ADD COLUMN is_available INTEGER DEFAULT 1") },
            { QStringLiteral("Products"), QStringLiteral("is_deleted"),
              QStringLiteral("ALTER TABLE Products ADD COLUMN is_deleted INTEGER DEFAULT 0") },
            { QStringLiteral("OrderDetails"), QStringLiteral("product_name"),
              QStringLiteral("ALTER TABLE OrderDetails ADD COLUMN product_name TEXT DEFAULT ''") },
            { QStringLiteral("OrderDetails"), QStringLiteral("notes"),
              QStringLiteral("ALTER TABLE OrderDetails ADD COLUMN notes TEXT DEFAULT ''") }
        };

        for (const auto& col : cols) {
            if (!sqliteHasColumn(col.table, col.column)) {
                if (!query.exec(col.alterSql)) {
                    setLastError(QStringLiteral("Lỗi nâng cấp schema SQLite (%1.%2): %3")
                                     .arg(col.table, col.column, query.lastError().text()));
                    return false;
                }
            }
        }
    }

    return true;
}

bool DatabaseManager::createDefaultAdmin()
{
    QSqlQuery query(m_db);
    if (!query.exec(QStringLiteral("SELECT COUNT(*) FROM Users"))) {
        return false;
    }
    if (query.next() && query.value(0).toInt() == 0) {
        const QString defaultPassword = QStringLiteral("admin");
        const QString passwordHash = QString::fromLatin1(
            QCryptographicHash::hash(defaultPassword.toUtf8(), QCryptographicHash::Sha256).toHex());

        query.prepare(QStringLiteral(
            "INSERT INTO Users (username, password_hash, full_name, role) "
            "VALUES (:username, :hash, :fullname, :role)"));
        query.bindValue(QStringLiteral(":username"), QStringLiteral("admin"));
        query.bindValue(QStringLiteral(":hash"), passwordHash);
        query.bindValue(QStringLiteral(":fullname"), QStringLiteral("Administrator"));
        query.bindValue(QStringLiteral(":role"), QStringLiteral("Admin"));

        if (query.exec()) {
            qDebug() << "[DatabaseManager] Da tao tai khoan Admin mac dinh (username: admin).";
            return true;
        }
    }
    return false;
}

QVariantList DatabaseManager::getCategories()
{
    QVariantList list;
    if (!m_db.isOpen()) return list;

    QSqlQuery query(m_db);
    if (!query.exec(QStringLiteral(
            "SELECT category_id, category_name FROM Categories ORDER BY display_order ASC, category_id ASC"))) {
        setLastError(QStringLiteral("Lỗi tải danh mục: %1").arg(query.lastError().text()));
        return list;
    }
    while (query.next()) {
        QVariantMap map;
        map[QStringLiteral("category_id")] = query.value(QStringLiteral("category_id"));
        map[QStringLiteral("category_name")] = query.value(QStringLiteral("category_name"));
        list.append(map);
    }
    return list;
}

QVariantList DatabaseManager::getProducts(int categoryId)
{
    QVariantList list;
    if (!m_db.isOpen()) return list;

    QSqlQuery query(m_db);
    if (categoryId == -1) {
        query.prepare(QStringLiteral(
            "SELECT product_id, category_id, product_name, price, image_path, is_available "
            "FROM Products WHERE COALESCE(is_deleted, 0) = 0 ORDER BY product_id ASC"));
    } else {
        query.prepare(QStringLiteral(
            "SELECT product_id, category_id, product_name, price, image_path, is_available "
            "FROM Products WHERE category_id = :catId AND COALESCE(is_deleted, 0) = 0 ORDER BY product_id ASC"));
        query.bindValue(QStringLiteral(":catId"), categoryId);
    }

    if (query.exec()) {
        while (query.next()) {
            QVariantMap map;
            map[QStringLiteral("product_id")] = query.value(QStringLiteral("product_id"));
            map[QStringLiteral("category_id")] = query.value(QStringLiteral("category_id"));
            map[QStringLiteral("product_name")] = query.value(QStringLiteral("product_name"));
            map[QStringLiteral("price")] = query.value(QStringLiteral("price"));
            map[QStringLiteral("image_path")] = query.value(QStringLiteral("image_path"));
            map[QStringLiteral("is_available")] = query.value(QStringLiteral("is_available"));
            list.append(map);
        }
    } else {
        setLastError(QStringLiteral("Lỗi tải thực đơn: %1").arg(query.lastError().text()));
    }
    return list;
}

int DatabaseManager::createOrder(int userId, const QString& tableNumber, double totalAmount)
{
    clearLastError();
    if (!m_db.isOpen()) {
        setLastError(QStringLiteral("Cơ sở dữ liệu chưa sẵn sàng."));
        return -1;
    }
    if (userId <= 0) {
        setLastError(QStringLiteral("Mã nhân viên không hợp lệ."));
        return -1;
    }
    if (std::isnan(totalAmount) || totalAmount < 0.0) {
        setLastError(QStringLiteral("Tổng tiền hóa đơn không hợp lệ."));
        return -1;
    }

    QSqlQuery query(m_db);
    if (m_isPostgres) {
        query.prepare(QStringLiteral(
            "INSERT INTO Orders (user_id, table_number, total_amount, status) "
            "VALUES (:userId, :table, :total, 'Paid') RETURNING order_id"));
    } else {
        query.prepare(QStringLiteral(
            "INSERT INTO Orders (user_id, table_number, total_amount, status) "
            "VALUES (:userId, :table, :total, 'Paid')"));
    }

    const QString cleanTable = tableNumber.trimmed().isEmpty() ? QStringLiteral("Tại quầy") : tableNumber.trimmed();
    query.bindValue(QStringLiteral(":userId"), userId);
    query.bindValue(QStringLiteral(":table"), cleanTable);
    query.bindValue(QStringLiteral(":total"), totalAmount);

    if (!query.exec()) {
        setLastError(QStringLiteral("Lỗi tạo hóa đơn: %1").arg(query.lastError().text()));
        return -1;
    }

    if (m_isPostgres) {
        if (query.next()) {
            return query.value(0).toInt();
        }
        setLastError(QStringLiteral("Không lấy được mã hóa đơn vừa tạo (PostgreSQL)."));
        return -1;
    }

    const int insertedId = query.lastInsertId().toInt();
    if (insertedId <= 0) {
        setLastError(QStringLiteral("Không lấy được mã hóa đơn vừa tạo (SQLite)."));
        return -1;
    }
    return insertedId;
}

bool DatabaseManager::addOrderDetail(int orderId, int productId, int quantity, double unitPrice, const QString& notes, const QString& productName)
{
    if (!m_db.isOpen()) {
        setLastError(QStringLiteral("Cơ sở dữ liệu chưa sẵn sàng."));
        return false;
    }
    if (orderId <= 0 || productId <= 0 || quantity <= 0 || std::isnan(unitPrice) || unitPrice < 0.0) {
        setLastError(QStringLiteral("Dữ liệu chi tiết hóa đơn không hợp lệ."));
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "INSERT INTO OrderDetails (order_id, product_id, product_name, quantity, unit_price, notes) "
        "VALUES (:orderId, :productId, :productName, :quantity, :price, :notes)"));
    query.bindValue(QStringLiteral(":orderId"), orderId);
    query.bindValue(QStringLiteral(":productId"), productId);
    query.bindValue(QStringLiteral(":productName"), productName);
    query.bindValue(QStringLiteral(":quantity"), quantity);
    query.bindValue(QStringLiteral(":price"), unitPrice);
    query.bindValue(QStringLiteral(":notes"), notes.trimmed());

    if (!query.exec()) {
        setLastError(QStringLiteral("Lỗi lưu chi tiết hóa đơn: %1").arg(query.lastError().text()));
        return false;
    }
    return true;
}

int DatabaseManager::checkoutOrder(int userId, const QString& tableNumber, const QVariantList& items, double discountPercent)
{
    clearLastError();
    if (!m_db.isOpen()) {
        setLastError(QStringLiteral("Cơ sở dữ liệu chưa sẵn sàng."));
        return -1;
    }
    if (userId <= 0) {
        setLastError(QStringLiteral("Vui lòng đăng nhập trước khi thanh toán."));
        return -1;
    }
    if (items.isEmpty()) {
        setLastError(QStringLiteral("Giỏ hàng đang trống."));
        return -1;
    }

    const double clampedDiscount = std::clamp(std::isnan(discountPercent) ? 0.0 : discountPercent, 0.0, 100.0);

    if (!m_db.transaction()) {
        setLastError(QStringLiteral("Không thể khởi tạo giao dịch thanh toán: %1").arg(m_db.lastError().text()));
        return -1;
    }

    struct VerifiedLine {
        int productId;
        QString productName;
        int quantity;
        double unitPrice;
        QString notes;
    };

    QList<VerifiedLine> verifiedLines;
    verifiedLines.reserve(items.size());
    double subtotal = 0.0;

    QSqlQuery lookupQuery(m_db);
    lookupQuery.prepare(QStringLiteral(
        "SELECT product_name, price, is_available FROM Products "
        "WHERE product_id = :id AND COALESCE(is_deleted, 0) = 0"));

    for (const QVariant& entry : items) {
        const QVariantMap map = entry.toMap();
        const int productId = map.value(QStringLiteral("productId")).toInt();
        const int quantity = map.value(QStringLiteral("quantity")).toInt();
        const QString notes = map.value(QStringLiteral("notes")).toString().trimmed();

        if (productId <= 0 || quantity <= 0) {
            m_db.rollback();
            setLastError(QStringLiteral("Thông tin món ăn hoặc số lượng không hợp lệ."));
            return -1;
        }

        lookupQuery.bindValue(QStringLiteral(":id"), productId);
        if (!lookupQuery.exec() || !lookupQuery.next()) {
            m_db.rollback();
            setLastError(QStringLiteral("Món ăn (ID %1) không còn tồn tại trong thực đơn.").arg(productId));
            return -1;
        }

        const QString dbName = lookupQuery.value(QStringLiteral("product_name")).toString();
        const double dbPrice = lookupQuery.value(QStringLiteral("price")).toDouble();
        const int isAvailable = lookupQuery.value(QStringLiteral("is_available")).toInt();

        if (isAvailable == 0) {
            m_db.rollback();
            setLastError(QStringLiteral("Món '%1' hiện đã hết hàng.").arg(dbName));
            return -1;
        }

        verifiedLines.append({ productId, dbName, quantity, dbPrice, notes });
        subtotal += (dbPrice * quantity);
    }

    const double finalTotal = std::max(0.0, subtotal * (1.0 - clampedDiscount / 100.0));
    const int orderId = createOrder(userId, tableNumber, finalTotal);
    if (orderId <= 0) {
        m_db.rollback();
        return -1;
    }

    for (const VerifiedLine& line : verifiedLines) {
        if (!addOrderDetail(orderId, line.productId, line.quantity, line.unitPrice, line.notes, line.productName)) {
            m_db.rollback();
            return -1;
        }
    }

    if (!m_db.commit()) {
        const QString err = m_db.lastError().text();
        m_db.rollback();
        setLastError(QStringLiteral("Lỗi xác nhận giao dịch thanh toán: %1").arg(err));
        return -1;
    }

    return orderId;
}

QVariantMap DatabaseManager::loginUser(const QString& username, const QString& password)
{
    clearLastError();
    QVariantMap result;
    result[QStringLiteral("success")] = false;

    if (!m_db.isOpen()) {
        result[QStringLiteral("error")] = QStringLiteral("Chưa kết nối được cơ sở dữ liệu.");
        return result;
    }

    const QString trimmedUser = username.trimmed();
    if (trimmedUser.isEmpty() || password.isEmpty()) {
        result[QStringLiteral("error")] = QStringLiteral("Vui lòng nhập đầy đủ tài khoản và mật khẩu.");
        return result;
    }

    const QString passwordHash = QString::fromLatin1(
        QCryptographicHash::hash(password.toUtf8(), QCryptographicHash::Sha256).toHex());

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "SELECT user_id, full_name, role FROM Users WHERE username = :username AND password_hash = :hash"));
    query.bindValue(QStringLiteral(":username"), trimmedUser);
    query.bindValue(QStringLiteral(":hash"), passwordHash);

    if (query.exec() && query.next()) {
        result[QStringLiteral("success")] = true;
        result[QStringLiteral("userId")] = query.value(QStringLiteral("user_id")).toInt();
        result[QStringLiteral("fullName")] = query.value(QStringLiteral("full_name")).toString();
        result[QStringLiteral("role")] = query.value(QStringLiteral("role")).toString();
    } else {
        result[QStringLiteral("error")] = QStringLiteral("Sai tài khoản hoặc mật khẩu!");
    }
    return result;
}

bool DatabaseManager::deleteCategory(int categoryId)
{
    clearLastError();
    if (!m_db.isOpen() || categoryId <= 0) {
        setLastError(QStringLiteral("Danh mục không hợp lệ."));
        return false;
    }

    if (!m_db.transaction()) {
        setLastError(QStringLiteral("Không thể khởi tạo giao dịch xóa danh mục: %1").arg(m_db.lastError().text()));
        return false;
    }

    QSqlQuery query(m_db);

    // 1. Bảo toàn tên món trong OrderDetails cho các món từng được bán thuộc danh mục này
    query.prepare(QStringLiteral(
        "UPDATE OrderDetails "
        "SET product_name = (SELECT p.product_name FROM Products p WHERE p.product_id = OrderDetails.product_id) "
        "WHERE product_id IN (SELECT product_id FROM Products WHERE category_id = :id) "
        "AND (product_name IS NULL OR product_name = '')"));
    query.bindValue(QStringLiteral(":id"), categoryId);
    if (!query.exec()) {
        const QString err = query.lastError().text();
        m_db.rollback();
        setLastError(QStringLiteral("Lỗi sao lưu tên món khi xóa danh mục: %1").arg(err));
        return false;
    }

    // 2. Xóa cứng các món trong danh mục chưa từng xuất hiện trong hóa đơn
    query.prepare(QStringLiteral(
        "DELETE FROM Products "
        "WHERE category_id = :id "
        "AND product_id NOT IN (SELECT DISTINCT product_id FROM OrderDetails WHERE product_id IS NOT NULL)"));
    query.bindValue(QStringLiteral(":id"), categoryId);
    if (!query.exec()) {
        const QString err = query.lastError().text();
        m_db.rollback();
        setLastError(QStringLiteral("Lỗi xóa món ăn thuộc danh mục: %1").arg(err));
        return false;
    }

    // 3. Soft-delete (ẩn & tách khỏi danh mục) các món đã nằm trong lịch sử hóa đơn để không vi phạm khóa ngoại
    query.prepare(QStringLiteral(
        "UPDATE Products SET is_deleted = 1, is_available = 0, category_id = NULL "
        "WHERE category_id = :id"));
    query.bindValue(QStringLiteral(":id"), categoryId);
    if (!query.exec()) {
        const QString err = query.lastError().text();
        m_db.rollback();
        setLastError(QStringLiteral("Lỗi lưu trữ món ăn đã bán thuộc danh mục: %1").arg(err));
        return false;
    }

    // 4. Xóa danh mục
    query.prepare(QStringLiteral("DELETE FROM Categories WHERE category_id = :id"));
    query.bindValue(QStringLiteral(":id"), categoryId);
    if (!query.exec()) {
        const QString err = query.lastError().text();
        m_db.rollback();
        setLastError(QStringLiteral("Lỗi xóa danh mục: %1").arg(err));
        return false;
    }

    if (!m_db.commit()) {
        const QString err = m_db.lastError().text();
        m_db.rollback();
        setLastError(QStringLiteral("Lỗi xác nhận xóa danh mục: %1").arg(err));
        return false;
    }

    return true;
}

bool DatabaseManager::addUser(const QString& username, const QString& password, const QString& fullName)
{
    clearLastError();
    if (!m_db.isOpen()) {
        setLastError(QStringLiteral("Cơ sở dữ liệu chưa sẵn sàng."));
        return false;
    }

    const QString cleanUser = username.trimmed();
    const QString cleanName = fullName.trimmed();
    if (cleanUser.isEmpty() || password.isEmpty() || cleanName.isEmpty()) {
        setLastError(QStringLiteral("Vui lòng nhập đầy đủ họ tên, tên đăng nhập và mật khẩu."));
        return false;
    }

    const QString passwordHash = QString::fromLatin1(
        QCryptographicHash::hash(password.toUtf8(), QCryptographicHash::Sha256).toHex());

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "INSERT INTO Users (username, password_hash, full_name, role) "
        "VALUES (:username, :hash, :fullname, 'Cashier')"));
    query.bindValue(QStringLiteral(":username"), cleanUser);
    query.bindValue(QStringLiteral(":hash"), passwordHash);
    query.bindValue(QStringLiteral(":fullname"), cleanName);

    if (!query.exec()) {
        setLastError(QStringLiteral("Không thể tạo tài khoản (tên đăng nhập có thể đã tồn tại): %1")
                         .arg(query.lastError().text()));
        return false;
    }
    return true;
}

bool DatabaseManager::addProduct(int categoryId, const QString& name, double price, const QString& imagePath)
{
    clearLastError();
    if (!m_db.isOpen()) {
        setLastError(QStringLiteral("Cơ sở dữ liệu chưa sẵn sàng."));
        return false;
    }

    const QString cleanName = name.trimmed();
    if (categoryId <= 0) {
        setLastError(QStringLiteral("Vui lòng chọn danh mục hợp lệ."));
        return false;
    }
    if (cleanName.isEmpty()) {
        setLastError(QStringLiteral("Tên món ăn không được để trống."));
        return false;
    }
    if (std::isnan(price) || price <= 0.0) {
        setLastError(QStringLiteral("Giá bán phải lớn hơn 0."));
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "INSERT INTO Products (category_id, product_name, price, image_path, is_available, is_deleted) "
        "VALUES (:cat, :name, :price, :img, 1, 0)"));
    query.bindValue(QStringLiteral(":cat"), categoryId);
    query.bindValue(QStringLiteral(":name"), cleanName);
    query.bindValue(QStringLiteral(":price"), price);
    query.bindValue(QStringLiteral(":img"), imagePath.trimmed());

    if (!query.exec()) {
        setLastError(QStringLiteral("Lỗi thêm món ăn: %1").arg(query.lastError().text()));
        return false;
    }
    return true;
}

bool DatabaseManager::deleteProduct(int productId)
{
    clearLastError();
    if (!m_db.isOpen() || productId <= 0) {
        setLastError(QStringLiteral("Món ăn không hợp lệ."));
        return false;
    }

    if (!m_db.transaction()) {
        setLastError(QStringLiteral("Không thể khởi tạo giao dịch xóa món: %1").arg(m_db.lastError().text()));
        return false;
    }

    QSqlQuery checkQuery(m_db);
    checkQuery.prepare(QStringLiteral("SELECT COUNT(*) FROM OrderDetails WHERE product_id = :id"));
    checkQuery.bindValue(QStringLiteral(":id"), productId);
    if (!checkQuery.exec() || !checkQuery.next()) {
        const QString err = checkQuery.lastError().text();
        m_db.rollback();
        setLastError(QStringLiteral("Lỗi kiểm tra lịch sử món ăn: %1").arg(err));
        return false;
    }

    const int usedCount = checkQuery.value(0).toInt();
    QSqlQuery query(m_db);

    if (usedCount > 0) {
        // Món đã từng xuất hiện trong hóa đơn -> lưu snapshot tên món và soft-delete để giữ toàn vẹn hóa đơn cũ
        query.prepare(QStringLiteral(
            "UPDATE OrderDetails "
            "SET product_name = (SELECT product_name FROM Products WHERE product_id = :id) "
            "WHERE product_id = :id AND (product_name IS NULL OR product_name = '')"));
        query.bindValue(QStringLiteral(":id"), productId);
        if (!query.exec()) {
            const QString err = query.lastError().text();
            m_db.rollback();
            setLastError(QStringLiteral("Lỗi sao lưu tên món: %1").arg(err));
            return false;
        }

        query.prepare(QStringLiteral(
            "UPDATE Products SET is_deleted = 1, is_available = 0, category_id = NULL WHERE product_id = :id"));
        query.bindValue(QStringLiteral(":id"), productId);
        if (!query.exec()) {
            const QString err = query.lastError().text();
            m_db.rollback();
            setLastError(QStringLiteral("Lỗi ẩn món ăn đã bán: %1").arg(err));
            return false;
        }
    } else {
        query.prepare(QStringLiteral("DELETE FROM Products WHERE product_id = :id"));
        query.bindValue(QStringLiteral(":id"), productId);
        if (!query.exec()) {
            const QString err = query.lastError().text();
            m_db.rollback();
            setLastError(QStringLiteral("Lỗi xóa món ăn: %1").arg(err));
            return false;
        }
    }

    if (!m_db.commit()) {
        const QString err = m_db.lastError().text();
        m_db.rollback();
        setLastError(QStringLiteral("Lỗi xác nhận xóa món ăn: %1").arg(err));
        return false;
    }

    return true;
}

QVariantList DatabaseManager::getAllOrders()
{
    QVariantList list;
    if (!m_db.isOpen()) return list;

    QSqlQuery query(m_db);
    if (!query.exec(QStringLiteral(
            "SELECT o.order_id, o.user_id, COALESCE(u.full_name, 'Không rõ') AS cashier_name, "
            "o.table_number, o.total_amount, o.status, o.created_at "
            "FROM Orders o LEFT JOIN Users u ON o.user_id = u.user_id "
            "ORDER BY o.created_at DESC, o.order_id DESC"))) {
        setLastError(QStringLiteral("Lỗi tải danh sách hóa đơn: %1").arg(query.lastError().text()));
        return list;
    }
    while (query.next()) {
        QVariantMap map;
        map[QStringLiteral("orderId")] = query.value(QStringLiteral("order_id"));
        map[QStringLiteral("userId")] = query.value(QStringLiteral("user_id"));
        map[QStringLiteral("cashierName")] = query.value(QStringLiteral("cashier_name"));
        map[QStringLiteral("tableNumber")] = query.value(QStringLiteral("table_number"));
        map[QStringLiteral("totalAmount")] = query.value(QStringLiteral("total_amount"));
        map[QStringLiteral("status")] = query.value(QStringLiteral("status"));
        map[QStringLiteral("createdAt")] = query.value(QStringLiteral("created_at"));
        list.append(map);
    }
    return list;
}

bool DatabaseManager::addCategory(const QString& categoryName)
{
    clearLastError();
    if (!m_db.isOpen()) {
        setLastError(QStringLiteral("Cơ sở dữ liệu chưa sẵn sàng."));
        return false;
    }

    const QString cleanName = categoryName.trimmed();
    if (cleanName.isEmpty()) {
        setLastError(QStringLiteral("Tên danh mục không được để trống."));
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("INSERT INTO Categories (category_name) VALUES (:name)"));
    query.bindValue(QStringLiteral(":name"), cleanName);
    if (!query.exec()) {
        setLastError(QStringLiteral("Không thể thêm danh mục (có thể đã tồn tại): %1")
                         .arg(query.lastError().text()));
        return false;
    }
    return true;
}
