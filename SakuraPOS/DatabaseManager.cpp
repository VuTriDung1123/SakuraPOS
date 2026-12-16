#include "DatabaseManager.h"
#include <QCryptographicHash>
#include <QMessageAuthenticationCode>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QUrl>
#include <QTextStream>
#include <QCoreApplication>
#include <QDir>
#include <QStringConverter>
#include <QtMath>
#include <algorithm>
#include <cmath>

namespace {
constexpr int kPbkdf2Iterations = 100000;
constexpr int kSaltBytes = 16;
constexpr int kDerivedKeyBytes = 32;
constexpr int kMaxFailedLoginAttempts = 5;
constexpr qint64 kLoginLockDurationMs = 30 * 1000; // 30 giây
constexpr int kMinPasswordLength = 6;

// RFC 2898 PBKDF2-HMAC-SHA256 thuần QtCore (không cần thêm module QtNetwork)
QByteArray derivePbkdf2HmacSha256(const QByteArray& password, const QByteArray& salt, int iterations, int dkLen)
{
    QByteArray result;
    result.reserve(dkLen);
    constexpr int hLen = 32; // SHA-256 digest size
    const int blockCount = (dkLen + hLen - 1) / hLen;

    for (quint32 blockIdx = 1; blockIdx <= static_cast<quint32>(blockCount); ++blockIdx) {
        QByteArray saltWithIndex = salt;
        saltWithIndex.append(static_cast<char>((blockIdx >> 24) & 0xFF));
        saltWithIndex.append(static_cast<char>((blockIdx >> 16) & 0xFF));
        saltWithIndex.append(static_cast<char>((blockIdx >> 8) & 0xFF));
        saltWithIndex.append(static_cast<char>(blockIdx & 0xFF));

        QByteArray u = QMessageAuthenticationCode::hash(saltWithIndex, password, QCryptographicHash::Sha256);
        QByteArray t = u;
        for (int iter = 1; iter < iterations; ++iter) {
            u = QMessageAuthenticationCode::hash(u, password, QCryptographicHash::Sha256);
            for (int j = 0; j < hLen; ++j) {
                t[j] = static_cast<char>(static_cast<unsigned char>(t[j]) ^ static_cast<unsigned char>(u[j]));
            }
        }
        result.append(t);
    }

    return result.left(dkLen);
}
}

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

QString DatabaseManager::normalizeImageUrl(const QString& rawPath)
{
    const QString trimmed = rawPath.trimmed();
    if (trimmed.isEmpty()) {
        return QString();
    }

    // Cho phép đường dẫn tài nguyên Qt (qrc:/ hoặc :/)
    if (trimmed.startsWith(QStringLiteral("qrc:/"), Qt::CaseInsensitive)) {
        return trimmed;
    }
    if (trimmed.startsWith(QStringLiteral(":/"))) {
        return QStringLiteral("qrc") + trimmed;
    }

    // Kiểm tra URL có scheme rõ ràng (không phải ổ đĩa Windows như C:\...)
    const bool isWindowsDrivePath = trimmed.size() >= 2
        && trimmed.at(0).isLetter()
        && trimmed.at(1) == QLatin1Char(':');
    const bool isUncPath = trimmed.startsWith(QStringLiteral("\\\\")) || trimmed.startsWith(QStringLiteral("//"));

    if (!isWindowsDrivePath && !isUncPath) {
        const QUrl parsed(trimmed);
        if (parsed.isValid() && !parsed.scheme().isEmpty()) {
            const QString scheme = parsed.scheme().toLower();
            if (scheme == QStringLiteral("http") || scheme == QStringLiteral("https") || scheme == QStringLiteral("file")) {
                return parsed.toString();
            }
            // Từ chối các scheme không an toàn (vd: javascript:, data:, ...)
            return QString();
        }
    }

    // Đường dẫn file cục bộ (tuyệt đối hoặc tương đối)
    QString localPath = trimmed;
    if (QFileInfo(localPath).isRelative() && !QCoreApplication::applicationDirPath().isEmpty()) {
        const QString appRel = QDir(QCoreApplication::applicationDirPath()).filePath(localPath);
        if (QFileInfo::exists(appRel)) {
            localPath = appRel;
        } else {
            localPath = QFileInfo(localPath).absoluteFilePath();
        }
    }
    return QUrl::fromLocalFile(QDir::cleanPath(localPath)).toString();
}

QString DatabaseManager::urlToLocalPath(const QString& urlStr) const
{
    const QString trimmed = urlStr.trimmed();
    if (trimmed.isEmpty()) {
        return QString();
    }
    const QUrl url(trimmed);
    if (url.isLocalFile()) {
        return QDir::toNativeSeparators(url.toLocalFile());
    }
    return trimmed;
}

bool DatabaseManager::saveTextFile(const QString& filePath, const QString& content)
{
    clearLastError();
    if (!requireAuthenticated(QStringLiteral("lưu tệp hóa đơn/báo cáo"))) {
        return false;
    }

    const QString localPath = urlToLocalPath(filePath);
    if (localPath.isEmpty()) {
        setLastError(QStringLiteral("Đường dẫn lưu tệp không hợp lệ."));
        return false;
    }

    QFileInfo info(localPath);
    QDir().mkpath(info.absolutePath());

    QFile file(localPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        setLastError(QStringLiteral("Không thể ghi tệp '%1': %2").arg(localPath, file.errorString()));
        return false;
    }

    // Ghi UTF-8 BOM để mở trực tiếp trên Windows / Excel không bị lỗi font tiếng Việt
    file.write("\xEF\xBB\xBF");
    file.write(content.toUtf8());
    file.close();
    return true;
}

bool DatabaseManager::constantTimeEquals(const QByteArray& a, const QByteArray& b)
{
    if (a.size() != b.size()) {
        return false;
    }
    unsigned char diff = 0;
    for (int i = 0; i < a.size(); ++i) {
        diff |= static_cast<unsigned char>(a.at(i)) ^ static_cast<unsigned char>(b.at(i));
    }
    return diff == 0;
}

QString DatabaseManager::hashPassword(const QString& password)
{
    QByteArray salt(kSaltBytes, Qt::Uninitialized);
    QRandomGenerator::system()->generate(
        reinterpret_cast<quint32*>(salt.data()),
        reinterpret_cast<quint32*>(salt.data() + salt.size()));

    const QByteArray derived = derivePbkdf2HmacSha256(
        password.toUtf8(),
        salt,
        kPbkdf2Iterations,
        kDerivedKeyBytes);

    return QStringLiteral("pbkdf2_sha256$%1$%2$%3")
        .arg(kPbkdf2Iterations)
        .arg(QString::fromLatin1(salt.toHex()), QString::fromLatin1(derived.toHex()));
}

bool DatabaseManager::verifyPassword(const QString& password, const QString& storedHash, bool* needsUpgrade)
{
    if (needsUpgrade != nullptr) {
        *needsUpgrade = false;
    }

    if (storedHash.startsWith(QStringLiteral("pbkdf2_sha256$"))) {
        const QStringList parts = storedHash.split(QLatin1Char('$'));
        if (parts.size() != 4) {
            return false;
        }
        bool ok = false;
        const int iterations = parts[1].toInt(&ok);
        if (!ok || iterations <= 0) {
            return false;
        }
        const QByteArray salt = QByteArray::fromHex(parts[2].toLatin1());
        const QByteArray expectedHash = QByteArray::fromHex(parts[3].toLatin1());
        if (salt.isEmpty() || expectedHash.isEmpty()) {
            return false;
        }

        const QByteArray derived = derivePbkdf2HmacSha256(
            password.toUtf8(),
            salt,
            iterations,
            expectedHash.size());

        const bool matched = constantTimeEquals(derived, expectedHash);
        if (matched && iterations < kPbkdf2Iterations && needsUpgrade != nullptr) {
            *needsUpgrade = true;
        }
        return matched;
    }

    // Tương thích ngược với các tài khoản cũ băm SHA-256 không salt -> tự động nâng cấp sau khi đăng nhập
    const QByteArray legacyHashHex = QCryptographicHash::hash(password.toUtf8(), QCryptographicHash::Sha256).toHex();
    const bool matched = constantTimeEquals(legacyHashHex, storedHash.toLatin1().toLower());
    if (matched && needsUpgrade != nullptr) {
        *needsUpgrade = true;
    }
    return matched;
}

bool DatabaseManager::requireAuthenticated(const QString& action)
{
    if (!isLoggedIn()) {
        setLastError(QStringLiteral("Vui lòng đăng nhập để thực hiện: %1.").arg(action));
        return false;
    }
    return true;
}

bool DatabaseManager::requireAdmin(const QString& action)
{
    if (!requireAuthenticated(action)) {
        return false;
    }
    if (!isAdmin()) {
        setLastError(QStringLiteral("Từ chối truy cập: Chỉ quản trị viên (Admin) mới có quyền %1.").arg(action));
        return false;
    }
    return true;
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
    logout();
    m_loginThrottles.clear();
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
        // Dùng PBKDF2-HMAC-SHA256 kèm salt ngẫu nhiên, không ghi mật khẩu ra log
        const QString passwordHash = hashPassword(QStringLiteral("admin"));

        query.prepare(QStringLiteral(
            "INSERT INTO Users (username, password_hash, full_name, role) "
            "VALUES (:username, :hash, :fullname, :role)"));
        query.bindValue(QStringLiteral(":username"), QStringLiteral("admin"));
        query.bindValue(QStringLiteral(":hash"), passwordHash);
        query.bindValue(QStringLiteral(":fullname"), QStringLiteral("Administrator"));
        query.bindValue(QStringLiteral(":role"), QStringLiteral("Admin"));

        if (query.exec()) {
            qInfo() << "[DatabaseManager] Da khoi tao tai khoan quan tri mac dinh (username: admin). Hay doi mat khau sau lan dang nhap dau tien.";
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
    if (!requireAuthenticated(QStringLiteral("tạo hóa đơn"))) {
        return -1;
    }
    if (userId != m_currentUserId) {
        setLastError(QStringLiteral("Mã nhân viên không khớp với phiên đăng nhập hiện tại."));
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
    query.bindValue(QStringLiteral(":userId"), m_currentUserId);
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
    if (!requireAuthenticated(QStringLiteral("ghi chi tiết hóa đơn"))) {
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
    if (!requireAuthenticated(QStringLiteral("thanh toán hóa đơn"))) {
        return -1;
    }
    // Ngăn giả mạo userId của nhân viên khác
    if (userId > 0 && userId != m_currentUserId) {
        setLastError(QStringLiteral("Phiên đăng nhập không khớp với tài khoản thực hiện thanh toán."));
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
    const int orderId = createOrder(m_currentUserId, tableNumber, finalTotal);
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
        const QString err = QStringLiteral("Chưa kết nối được cơ sở dữ liệu.");
        result[QStringLiteral("error")] = err;
        setLastError(err);
        return result;
    }

    const QString trimmedUser = username.trimmed();
    if (trimmedUser.isEmpty() || password.isEmpty()) {
        result[QStringLiteral("error")] = QStringLiteral("Vui lòng nhập đầy đủ tên đăng nhập và mật khẩu.");
        return result;
    }

    // Kiểm tra chống thử sai mật khẩu liên tiếp (Brute-force protection)
    const QString throttleKey = trimmedUser.toLower();
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    LoginThrottle& throttle = m_loginThrottles[throttleKey];
    if (throttle.lockedUntilMs > nowMs) {
        const int remainSec = static_cast<int>((throttle.lockedUntilMs - nowMs + 999) / 1000);
        result[QStringLiteral("locked")] = true;
        result[QStringLiteral("remainingSeconds")] = remainSec;
        result[QStringLiteral("error")] = QStringLiteral("Đăng nhập sai quá nhiều lần. Vui lòng thử lại sau %1 giây.").arg(remainSec);
        return result;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "SELECT user_id, password_hash, full_name, role FROM Users WHERE username = :username"));
    query.bindValue(QStringLiteral(":username"), trimmedUser);

    bool authenticated = false;
    bool needsUpgrade = false;
    int userId = -1;
    QString fullName;
    QString role;

    if (query.exec() && query.next()) {
        const QString storedHash = query.value(QStringLiteral("password_hash")).toString();
        if (verifyPassword(password, storedHash, &needsUpgrade)) {
            authenticated = true;
            userId = query.value(QStringLiteral("user_id")).toInt();
            fullName = query.value(QStringLiteral("full_name")).toString();
            role = query.value(QStringLiteral("role")).toString();
        }
    }

    if (!authenticated) {
        throttle.failedAttempts += 1;
        if (throttle.failedAttempts >= kMaxFailedLoginAttempts) {
            throttle.lockedUntilMs = nowMs + kLoginLockDurationMs;
            throttle.failedAttempts = 0;
            const int lockSec = static_cast<int>(kLoginLockDurationMs / 1000);
            result[QStringLiteral("locked")] = true;
            result[QStringLiteral("remainingSeconds")] = lockSec;
            result[QStringLiteral("error")] = QStringLiteral("Sai mật khẩu %1 lần liên tiếp. Tài khoản tạm khóa %2 giây.")
                                                  .arg(kMaxFailedLoginAttempts)
                                                  .arg(lockSec);
        } else {
            const int remainingTries = kMaxFailedLoginAttempts - throttle.failedAttempts;
            result[QStringLiteral("error")] = QStringLiteral("Sai tài khoản hoặc mật khẩu! (Còn %1 lần thử)").arg(remainingTries);
        }
        return result;
    }

    // Đăng nhập thành công -> reset bộ đếm thử sai
    m_loginThrottles.remove(throttleKey);

    // Tự động nâng cấp hash SHA-256 cũ lên PBKDF2-HMAC-SHA256 kèm salt ngẫu nhiên
    if (needsUpgrade) {
        QSqlQuery upgradeQuery(m_db);
        upgradeQuery.prepare(QStringLiteral("UPDATE Users SET password_hash = :hash WHERE user_id = :id"));
        upgradeQuery.bindValue(QStringLiteral(":hash"), hashPassword(password));
        upgradeQuery.bindValue(QStringLiteral(":id"), userId);
        upgradeQuery.exec();
    }

    // Lưu phiên làm việc tập trung ở Backend
    m_currentUserId = userId;
    m_currentUserName = fullName;
    m_currentUserRole = role;
    emit sessionChanged();

    result[QStringLiteral("success")] = true;
    result[QStringLiteral("userId")] = userId;
    result[QStringLiteral("fullName")] = fullName;
    result[QStringLiteral("role")] = role;
    return result;
}

void DatabaseManager::logout()
{
    if (m_currentUserId != -1 || !m_currentUserName.isEmpty() || !m_currentUserRole.isEmpty()) {
        m_currentUserId = -1;
        m_currentUserName.clear();
        m_currentUserRole.clear();
        emit sessionChanged();
    }
}

bool DatabaseManager::changePassword(const QString& oldPassword, const QString& newPassword)
{
    clearLastError();
    if (!m_db.isOpen()) {
        setLastError(QStringLiteral("Cơ sở dữ liệu chưa sẵn sàng."));
        return false;
    }
    if (!requireAuthenticated(QStringLiteral("đổi mật khẩu"))) {
        return false;
    }
    if (newPassword.size() < kMinPasswordLength) {
        setLastError(QStringLiteral("Mật khẩu mới phải có ít nhất %1 ký tự.").arg(kMinPasswordLength));
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("SELECT password_hash FROM Users WHERE user_id = :id"));
    query.bindValue(QStringLiteral(":id"), m_currentUserId);
    if (!query.exec() || !query.next()) {
        setLastError(QStringLiteral("Không tìm thấy tài khoản hiện tại."));
        return false;
    }

    const QString storedHash = query.value(QStringLiteral("password_hash")).toString();
    if (!verifyPassword(oldPassword, storedHash)) {
        setLastError(QStringLiteral("Mật khẩu hiện tại không chính xác."));
        return false;
    }

    QSqlQuery updateQuery(m_db);
    updateQuery.prepare(QStringLiteral("UPDATE Users SET password_hash = :hash WHERE user_id = :id"));
    updateQuery.bindValue(QStringLiteral(":hash"), hashPassword(newPassword));
    updateQuery.bindValue(QStringLiteral(":id"), m_currentUserId);
    if (!updateQuery.exec()) {
        setLastError(QStringLiteral("Lỗi cập nhật mật khẩu: %1").arg(updateQuery.lastError().text()));
        return false;
    }
    return true;
}

bool DatabaseManager::deleteCategory(int categoryId)
{
    clearLastError();
    if (!m_db.isOpen()) {
        setLastError(QStringLiteral("Cơ sở dữ liệu chưa sẵn sàng."));
        return false;
    }
    if (!requireAdmin(QStringLiteral("xóa danh mục"))) {
        return false;
    }
    if (categoryId <= 0) {
        setLastError(QStringLiteral("Danh mục không hợp lệ."));
        return false;
    }

    if (!m_db.transaction()) {
        setLastError(QStringLiteral("Không thể khởi tạo giao dịch xóa danh mục: %1").arg(m_db.lastError().text()));
        return false;
    }

    QSqlQuery query(m_db);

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
    if (!requireAdmin(QStringLiteral("cấp phát tài khoản nhân viên"))) {
        return false;
    }

    const QString cleanUser = username.trimmed();
    const QString cleanName = fullName.trimmed();
    if (cleanUser.isEmpty() || password.isEmpty() || cleanName.isEmpty()) {
        setLastError(QStringLiteral("Vui lòng nhập đầy đủ họ tên, tên đăng nhập và mật khẩu."));
        return false;
    }

    static const QRegularExpression kUsernamePattern(QStringLiteral("^[A-Za-z0-9_.-]{3,32}$"));
    if (!kUsernamePattern.match(cleanUser).hasMatch()) {
        setLastError(QStringLiteral("Tên đăng nhập phải dài 3-32 ký tự và chỉ gồm chữ cái, số, '_', '.', '-'."));
        return false;
    }

    if (password.size() < kMinPasswordLength) {
        setLastError(QStringLiteral("Mật khẩu phải có ít nhất %1 ký tự.").arg(kMinPasswordLength));
        return false;
    }

    const QString passwordHash = hashPassword(password);

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "INSERT INTO Users (username, password_hash, full_name, role) "
        "VALUES (:username, :hash, :fullname, 'Cashier')"));
    query.bindValue(QStringLiteral(":username"), cleanUser);
    query.bindValue(QStringLiteral(":hash"), passwordHash);
    query.bindValue(QStringLiteral(":fullname"), cleanName);

    if (!query.exec()) {
        setLastError(QStringLiteral("Không thể tạo tài khoản (tên đăng nhập '%1' có thể đã tồn tại).").arg(cleanUser));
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
    if (!requireAdmin(QStringLiteral("thêm món ăn"))) {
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
    if (!m_db.isOpen()) {
        setLastError(QStringLiteral("Cơ sở dữ liệu chưa sẵn sàng."));
        return false;
    }
    if (!requireAdmin(QStringLiteral("xóa món ăn"))) {
        return false;
    }
    if (productId <= 0) {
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

QString DatabaseManager::buildPeriodWhereClause(const QString& period, const QString& columnExpr) const
{
    const QString p = period.trimmed().toLower();
    if (p == QStringLiteral("today")) {
        return m_isPostgres
            ? QStringLiteral("%1 >= CURRENT_DATE").arg(columnExpr)
            : QStringLiteral("date(%1, 'localtime') = date('now', 'localtime')").arg(columnExpr);
    }
    if (p == QStringLiteral("week")) {
        return m_isPostgres
            ? QStringLiteral("%1 >= (CURRENT_DATE - INTERVAL '6 days')").arg(columnExpr)
            : QStringLiteral("date(%1, 'localtime') >= date('now', 'localtime', '-6 days')").arg(columnExpr);
    }
    if (p == QStringLiteral("month")) {
        return m_isPostgres
            ? QStringLiteral("%1 >= date_trunc('month', CURRENT_DATE)").arg(columnExpr)
            : QStringLiteral("strftime('%Y-%m', %1, 'localtime') = strftime('%Y-%m', 'now', 'localtime')").arg(columnExpr);
    }
    return QStringLiteral("1=1");
}

QString DatabaseManager::escapeCsvField(const QString& value)
{
    QString safe = value;
    // Chống CSV Formula Injection khi mở bằng Excel
    if (!safe.isEmpty()) {
        const QChar first = safe.at(0);
        if (first == QLatin1Char('=') || first == QLatin1Char('+') || first == QLatin1Char('-') || first == QLatin1Char('@')) {
            safe.prepend(QLatin1Char('\''));
        }
    }
    safe.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    return QStringLiteral("\"%1\"").arg(safe);
}

QVariantList DatabaseManager::getAllOrders()
{
    return getOrdersByPeriod(QStringLiteral("all"));
}

QVariantList DatabaseManager::getOrdersByPeriod(const QString& period)
{
    QVariantList list;
    clearLastError();
    if (!m_db.isOpen()) return list;
    if (!requireAdmin(QStringLiteral("xem lịch sử hóa đơn"))) return list;

    const QString periodWhere = buildPeriodWhereClause(period, QStringLiteral("o.created_at"));
    const QString sql = QStringLiteral(
        "SELECT o.order_id, o.user_id, COALESCE(u.full_name, 'Không rõ') AS cashier_name, "
        "o.table_number, o.total_amount, o.status, o.created_at "
        "FROM Orders o LEFT JOIN Users u ON o.user_id = u.user_id "
        "WHERE %1 "
        "ORDER BY o.created_at DESC, o.order_id DESC").arg(periodWhere);

    QSqlQuery query(m_db);
    if (!query.exec(sql)) {
        setLastError(QStringLiteral("Lỗi tải danh sách hóa đơn: %1").arg(query.lastError().text()));
        return list;
    }
    while (query.next()) {
        QVariantMap map;
        map[QStringLiteral("orderId")] = query.value(QStringLiteral("order_id")).toInt();
        map[QStringLiteral("userId")] = query.value(QStringLiteral("user_id")).toInt();
        map[QStringLiteral("cashierName")] = query.value(QStringLiteral("cashier_name")).toString();
        map[QStringLiteral("tableNumber")] = query.value(QStringLiteral("table_number")).toString();
        map[QStringLiteral("totalAmount")] = query.value(QStringLiteral("total_amount")).toDouble();
        map[QStringLiteral("status")] = query.value(QStringLiteral("status")).toString();
        map[QStringLiteral("createdAt")] = query.value(QStringLiteral("created_at")).toString();
        list.append(map);
    }
    return list;
}

QVariantList DatabaseManager::getOrderDetails(int orderId)
{
    QVariantList list;
    clearLastError();
    if (!m_db.isOpen() || orderId <= 0) return list;
    if (!requireAdmin(QStringLiteral("xem chi tiết hóa đơn"))) return list;

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "SELECT d.detail_id, d.product_id, "
        "COALESCE(NULLIF(d.product_name, ''), p.product_name, 'Món đã xóa') AS display_name, "
        "d.quantity, d.unit_price, COALESCE(d.notes, '') AS notes "
        "FROM OrderDetails d "
        "LEFT JOIN Products p ON d.product_id = p.product_id "
        "WHERE d.order_id = :orderId "
        "ORDER BY d.detail_id ASC"));
    query.bindValue(QStringLiteral(":orderId"), orderId);

    if (!query.exec()) {
        setLastError(QStringLiteral("Lỗi tải chi tiết hóa đơn: %1").arg(query.lastError().text()));
        return list;
    }

    while (query.next()) {
        const int qty = query.value(QStringLiteral("quantity")).toInt();
        const double price = query.value(QStringLiteral("unit_price")).toDouble();
        QVariantMap map;
        map[QStringLiteral("detailId")] = query.value(QStringLiteral("detail_id")).toInt();
        map[QStringLiteral("productId")] = query.value(QStringLiteral("product_id")).toInt();
        map[QStringLiteral("productName")] = query.value(QStringLiteral("display_name")).toString();
        map[QStringLiteral("quantity")] = qty;
        map[QStringLiteral("unitPrice")] = price;
        map[QStringLiteral("lineTotal")] = price * qty;
        map[QStringLiteral("notes")] = query.value(QStringLiteral("notes")).toString();
        list.append(map);
    }
    return list;
}

QVariantMap DatabaseManager::getRevenueSummary(const QString& period)
{
    QVariantMap summary;
    summary[QStringLiteral("totalRevenue")] = 0.0;
    summary[QStringLiteral("paidOrderCount")] = 0;
    summary[QStringLiteral("cancelledOrderCount")] = 0;
    summary[QStringLiteral("avgOrderValue")] = 0.0;
    summary[QStringLiteral("totalItemsSold")] = 0;

    clearLastError();
    if (!m_db.isOpen()) return summary;
    if (!requireAdmin(QStringLiteral("xem báo cáo doanh thu"))) return summary;

    const QString periodWhere = buildPeriodWhereClause(period, QStringLiteral("created_at"));
    QSqlQuery orderStats(m_db);
    const QString orderSql = QStringLiteral(
        "SELECT "
        "COALESCE(SUM(CASE WHEN status = 'Paid' THEN total_amount ELSE 0 END), 0.0) AS rev, "
        "COALESCE(SUM(CASE WHEN status = 'Paid' THEN 1 ELSE 0 END), 0) AS paid_cnt, "
        "COALESCE(SUM(CASE WHEN status = 'Cancelled' THEN 1 ELSE 0 END), 0) AS cancel_cnt "
        "FROM Orders WHERE %1").arg(periodWhere);

    if (!orderStats.exec(orderSql)) {
        setLastError(QStringLiteral("Lỗi thống kê doanh thu: %1").arg(orderStats.lastError().text()));
        return summary;
    }

    double rev = 0.0;
    int paidCount = 0;
    int cancelledCount = 0;
    if (orderStats.next()) {
        rev = orderStats.value(QStringLiteral("rev")).toDouble();
        paidCount = orderStats.value(QStringLiteral("paid_cnt")).toInt();
        cancelledCount = orderStats.value(QStringLiteral("cancel_cnt")).toInt();
    }

    const QString itemsPeriodWhere = buildPeriodWhereClause(period, QStringLiteral("o.created_at"));
    QSqlQuery itemStats(m_db);
    const QString itemSql = QStringLiteral(
        "SELECT COALESCE(SUM(d.quantity), 0) AS qty_sum "
        "FROM OrderDetails d INNER JOIN Orders o ON d.order_id = o.order_id "
        "WHERE o.status = 'Paid' AND %1").arg(itemsPeriodWhere);

    int totalItems = 0;
    if (itemStats.exec(itemSql) && itemStats.next()) {
        totalItems = itemStats.value(QStringLiteral("qty_sum")).toInt();
    }

    summary[QStringLiteral("totalRevenue")] = rev;
    summary[QStringLiteral("paidOrderCount")] = paidCount;
    summary[QStringLiteral("cancelledOrderCount")] = cancelledCount;
    summary[QStringLiteral("avgOrderValue")] = paidCount > 0 ? (rev / paidCount) : 0.0;
    summary[QStringLiteral("totalItemsSold")] = totalItems;
    return summary;
}

QVariantList DatabaseManager::getBestSellers(const QString& period, int limit)
{
    QVariantList list;
    clearLastError();
    if (!m_db.isOpen()) return list;
    if (!requireAdmin(QStringLiteral("xem thống kê món bán chạy"))) return list;

    const int safeLimit = std::clamp(limit, 1, 100);
    const QString periodWhere = buildPeriodWhereClause(period, QStringLiteral("o.created_at"));
    const QString sql = QStringLiteral(
        "SELECT COALESCE(NULLIF(d.product_name, ''), p.product_name, 'Món đã xóa') AS item_name, "
        "SUM(d.quantity) AS total_qty, "
        "SUM(d.quantity * d.unit_price) AS total_rev "
        "FROM OrderDetails d "
        "INNER JOIN Orders o ON d.order_id = o.order_id "
        "LEFT JOIN Products p ON d.product_id = p.product_id "
        "WHERE o.status = 'Paid' AND %1 "
        "GROUP BY COALESCE(NULLIF(d.product_name, ''), p.product_name, 'Món đã xóa') "
        "ORDER BY total_qty DESC, total_rev DESC "
        "LIMIT :lim").arg(periodWhere);

    QSqlQuery query(m_db);
    query.prepare(sql);
    query.bindValue(QStringLiteral(":lim"), safeLimit);

    if (!query.exec()) {
        setLastError(QStringLiteral("Lỗi thống kê món bán chạy: %1").arg(query.lastError().text()));
        return list;
    }

    while (query.next()) {
        QVariantMap map;
        map[QStringLiteral("productName")] = query.value(QStringLiteral("item_name")).toString();
        map[QStringLiteral("totalQuantity")] = query.value(QStringLiteral("total_qty")).toInt();
        map[QStringLiteral("totalRevenue")] = query.value(QStringLiteral("total_rev")).toDouble();
        list.append(map);
    }
    return list;
}

bool DatabaseManager::cancelOrder(int orderId)
{
    clearLastError();
    if (!m_db.isOpen()) {
        setLastError(QStringLiteral("Cơ sở dữ liệu chưa sẵn sàng."));
        return false;
    }
    if (!requireAdmin(QStringLiteral("hủy hóa đơn lỗi"))) {
        return false;
    }
    if (orderId <= 0) {
        setLastError(QStringLiteral("Mã hóa đơn không hợp lệ."));
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "UPDATE Orders SET status = 'Cancelled' WHERE order_id = :id AND status != 'Cancelled'"));
    query.bindValue(QStringLiteral(":id"), orderId);
    if (!query.exec()) {
        setLastError(QStringLiteral("Lỗi hủy hóa đơn: %1").arg(query.lastError().text()));
        return false;
    }
    if (query.numRowsAffected() == 0) {
        setLastError(QStringLiteral("Hóa đơn không tồn tại hoặc đã bị hủy trước đó."));
        return false;
    }
    return true;
}

bool DatabaseManager::exportRevenueCsv(const QString& filePath, const QString& period)
{
    clearLastError();
    if (!m_db.isOpen()) {
        setLastError(QStringLiteral("Cơ sở dữ liệu chưa sẵn sàng."));
        return false;
    }
    if (!requireAdmin(QStringLiteral("xuất báo cáo doanh thu CSV"))) {
        return false;
    }

    const QVariantMap summary = getRevenueSummary(period);
    const QVariantList orders = getOrdersByPeriod(period);
    const QVariantList bestSellers = getBestSellers(period, 20);

    QStringList lines;
    lines << QStringLiteral("BAO CAO DOANH THU SAKURAPOS");
    lines << QStringLiteral("Ky bao cao,%1").arg(escapeCsvField(period));
    lines << QStringLiteral("Ngay xuat,%1").arg(escapeCsvField(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))));
    lines << QStringLiteral("Tong doanh thu (VND),%1").arg(QString::number(summary[QStringLiteral("totalRevenue")].toDouble(), 'f', 0));
    lines << QStringLiteral("So hoa don da thanh toan,%1").arg(summary[QStringLiteral("paidOrderCount")].toInt());
    lines << QStringLiteral("So hoa don da huy,%1").arg(summary[QStringLiteral("cancelledOrderCount")].toInt());
    lines << QStringLiteral("Tong so mon da ban,%1").arg(summary[QStringLiteral("totalItemsSold")].toInt());
    lines << QString();

    lines << QStringLiteral("LICH SU HOA DON");
    lines << QStringLiteral("Ma hoa don,Thoi gian,Thu ngan,Ban/Phuc vu,Trang thai,Tong tien (VND)");
    for (const QVariant& item : orders) {
        const QVariantMap o = item.toMap();
        lines << QStringLiteral("%1,%2,%3,%4,%5,%6")
                     .arg(o[QStringLiteral("orderId")].toInt())
                     .arg(escapeCsvField(o[QStringLiteral("createdAt")].toString()),
                          escapeCsvField(o[QStringLiteral("cashierName")].toString()),
                          escapeCsvField(o[QStringLiteral("tableNumber")].toString()),
                          escapeCsvField(o[QStringLiteral("status")].toString()),
                          QString::number(o[QStringLiteral("totalAmount")].toDouble(), 'f', 0));
    }

    lines << QString();
    lines << QStringLiteral("TOP MON BAN CHAY (BEST-SELLERS)");
    lines << QStringLiteral("Hang,Ten mon,So luong ban,Doanh thu (VND)");
    int rank = 1;
    for (const QVariant& item : bestSellers) {
        const QVariantMap b = item.toMap();
        lines << QStringLiteral("%1,%2,%3,%4")
                     .arg(rank++)
                     .arg(escapeCsvField(b[QStringLiteral("productName")].toString()))
                     .arg(b[QStringLiteral("totalQuantity")].toInt())
                     .arg(QString::number(b[QStringLiteral("totalRevenue")].toDouble(), 'f', 0));
    }

    return saveTextFile(filePath, lines.join(QStringLiteral("\r\n")) + QStringLiteral("\r\n"));
}

bool DatabaseManager::addCategory(const QString& categoryName)
{
    clearLastError();
    if (!m_db.isOpen()) {
        setLastError(QStringLiteral("Cơ sở dữ liệu chưa sẵn sàng."));
        return false;
    }
    if (!requireAdmin(QStringLiteral("thêm danh mục"))) {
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
        setLastError(QStringLiteral("Không thể thêm danh mục (tên danh mục có thể đã tồn tại)."));
        return false;
    }
    return true;
}

bool DatabaseManager::updateCategory(int categoryId, const QString& newName)
{
    clearLastError();
    if (!m_db.isOpen()) {
        setLastError(QStringLiteral("Cơ sở dữ liệu chưa sẵn sàng."));
        return false;
    }
    if (!requireAdmin(QStringLiteral("cập nhật danh mục"))) {
        return false;
    }
    if (categoryId <= 0) {
        setLastError(QStringLiteral("Danh mục không hợp lệ."));
        return false;
    }
    const QString cleanName = newName.trimmed();
    if (cleanName.isEmpty()) {
        setLastError(QStringLiteral("Tên danh mục không được để trống."));
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("UPDATE Categories SET category_name = :name WHERE category_id = :id"));
    query.bindValue(QStringLiteral(":name"), cleanName);
    query.bindValue(QStringLiteral(":id"), categoryId);
    if (!query.exec()) {
        setLastError(QStringLiteral("Không thể đổi tên danh mục (tên có thể đã trùng)."));
        return false;
    }
    if (query.numRowsAffected() == 0) {
        setLastError(QStringLiteral("Không tìm thấy danh mục cần cập nhật."));
        return false;
    }
    return true;
}

int DatabaseManager::getProductCountInCategory(int categoryId)
{
    if (!m_db.isOpen() || categoryId <= 0) {
        return 0;
    }
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM Products WHERE category_id = :id AND COALESCE(is_deleted, 0) = 0"));
    query.bindValue(QStringLiteral(":id"), categoryId);
    if (query.exec() && query.next()) {
        return query.value(0).toInt();
    }
    return 0;
}

bool DatabaseManager::updateProduct(int productId, int categoryId, const QString& name, double price, const QString& imagePath, bool isAvailable)
{
    clearLastError();
    if (!m_db.isOpen()) {
        setLastError(QStringLiteral("Cơ sở dữ liệu chưa sẵn sàng."));
        return false;
    }
    if (!requireAdmin(QStringLiteral("cập nhật món ăn"))) {
        return false;
    }
    if (productId <= 0) {
        setLastError(QStringLiteral("Món ăn không hợp lệ."));
        return false;
    }
    if (categoryId <= 0) {
        setLastError(QStringLiteral("Vui lòng chọn danh mục hợp lệ."));
        return false;
    }
    const QString cleanName = name.trimmed();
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
        "UPDATE Products "
        "SET category_id = :cat, product_name = :name, price = :price, image_path = :img, is_available = :avail "
        "WHERE product_id = :id AND COALESCE(is_deleted, 0) = 0"));
    query.bindValue(QStringLiteral(":cat"), categoryId);
    query.bindValue(QStringLiteral(":name"), cleanName);
    query.bindValue(QStringLiteral(":price"), price);
    query.bindValue(QStringLiteral(":img"), imagePath.trimmed());
    query.bindValue(QStringLiteral(":avail"), isAvailable ? 1 : 0);
    query.bindValue(QStringLiteral(":id"), productId);

    if (!query.exec()) {
        setLastError(QStringLiteral("Lỗi cập nhật món ăn: %1").arg(query.lastError().text()));
        return false;
    }
    if (query.numRowsAffected() == 0) {
        setLastError(QStringLiteral("Không tìm thấy món ăn cần cập nhật."));
        return false;
    }
    return true;
}

bool DatabaseManager::setProductAvailability(int productId, bool isAvailable)
{
    clearLastError();
    if (!m_db.isOpen()) {
        setLastError(QStringLiteral("Cơ sở dữ liệu chưa sẵn sàng."));
        return false;
    }
    if (!requireAdmin(QStringLiteral("cập nhật trạng thái món ăn"))) {
        return false;
    }
    if (productId <= 0) {
        setLastError(QStringLiteral("Món ăn không hợp lệ."));
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "UPDATE Products SET is_available = :avail "
        "WHERE product_id = :id AND COALESCE(is_deleted, 0) = 0"));
    query.bindValue(QStringLiteral(":avail"), isAvailable ? 1 : 0);
    query.bindValue(QStringLiteral(":id"), productId);
    if (!query.exec()) {
        setLastError(QStringLiteral("Lỗi cập nhật trạng thái còn hàng: %1").arg(query.lastError().text()));
        return false;
    }
    return query.numRowsAffected() > 0;
}

QVariantList DatabaseManager::getAllUsers()
{
    QVariantList list;
    clearLastError();
    if (!m_db.isOpen()) return list;
    if (!requireAdmin(QStringLiteral("xem danh sách nhân viên"))) return list;

    QSqlQuery query(m_db);
    if (!query.exec(QStringLiteral(
            "SELECT user_id, username, full_name, role, created_at "
            "FROM Users ORDER BY CASE WHEN role = 'Admin' THEN 0 ELSE 1 END, user_id ASC"))) {
        setLastError(QStringLiteral("Lỗi tải danh sách nhân viên: %1").arg(query.lastError().text()));
        return list;
    }

    while (query.next()) {
        QVariantMap map;
        map[QStringLiteral("userId")] = query.value(QStringLiteral("user_id")).toInt();
        map[QStringLiteral("username")] = query.value(QStringLiteral("username")).toString();
        map[QStringLiteral("fullName")] = query.value(QStringLiteral("full_name")).toString();
        map[QStringLiteral("role")] = query.value(QStringLiteral("role")).toString();
        map[QStringLiteral("createdAt")] = query.value(QStringLiteral("created_at")).toString();
        list.append(map);
    }
    return list;
}

bool DatabaseManager::deleteUser(int userId)
{
    clearLastError();
    if (!m_db.isOpen()) {
        setLastError(QStringLiteral("Cơ sở dữ liệu chưa sẵn sàng."));
        return false;
    }
    if (!requireAdmin(QStringLiteral("xóa tài khoản nhân viên"))) {
        return false;
    }
    if (userId <= 0) {
        setLastError(QStringLiteral("Tài khoản không hợp lệ."));
        return false;
    }
    if (userId == m_currentUserId) {
        setLastError(QStringLiteral("Không thể tự xóa tài khoản quản trị đang đăng nhập."));
        return false;
    }

    QSqlQuery roleQuery(m_db);
    roleQuery.prepare(QStringLiteral("SELECT username, role FROM Users WHERE user_id = :id"));
    roleQuery.bindValue(QStringLiteral(":id"), userId);
    if (!roleQuery.exec() || !roleQuery.next()) {
        setLastError(QStringLiteral("Không tìm thấy tài khoản cần xóa."));
        return false;
    }
    if (roleQuery.value(QStringLiteral("role")).toString() == QStringLiteral("Admin")) {
        setLastError(QStringLiteral("Không được phép xóa tài khoản quản trị viên (Admin)."));
        return false;
    }

    const QString username = roleQuery.value(QStringLiteral("username")).toString();

    if (!m_db.transaction()) {
        setLastError(QStringLiteral("Không thể khởi tạo giao dịch xóa nhân viên: %1").arg(m_db.lastError().text()));
        return false;
    }

    // Tách liên kết Orders.user_id -> NULL trước khi xóa để tương thích cả SQLite cũ không có ON DELETE SET NULL
    QSqlQuery detachOrders(m_db);
    detachOrders.prepare(QStringLiteral("UPDATE Orders SET user_id = NULL WHERE user_id = :id"));
    detachOrders.bindValue(QStringLiteral(":id"), userId);
    if (!detachOrders.exec()) {
        const QString err = detachOrders.lastError().text();
        m_db.rollback();
        setLastError(QStringLiteral("Lỗi cập nhật hóa đơn liên quan nhân viên: %1").arg(err));
        return false;
    }

    QSqlQuery delQuery(m_db);
    delQuery.prepare(QStringLiteral("DELETE FROM Users WHERE user_id = :id"));
    delQuery.bindValue(QStringLiteral(":id"), userId);
    if (!delQuery.exec()) {
        const QString err = delQuery.lastError().text();
        m_db.rollback();
        setLastError(QStringLiteral("Lỗi xóa tài khoản nhân viên: %1").arg(err));
        return false;
    }

    if (!m_db.commit()) {
        const QString err = m_db.lastError().text();
        m_db.rollback();
        setLastError(QStringLiteral("Lỗi xác nhận xóa nhân viên: %1").arg(err));
        return false;
    }

    m_loginThrottles.remove(username.toLower());
    return true;
}

bool DatabaseManager::resetUserPassword(int userId, const QString& newPassword)
{
    clearLastError();
    if (!m_db.isOpen()) {
        setLastError(QStringLiteral("Cơ sở dữ liệu chưa sẵn sàng."));
        return false;
    }
    if (!requireAdmin(QStringLiteral("đặt lại mật khẩu nhân viên"))) {
        return false;
    }
    if (userId <= 0) {
        setLastError(QStringLiteral("Tài khoản không hợp lệ."));
        return false;
    }
    if (newPassword.size() < kMinPasswordLength) {
        setLastError(QStringLiteral("Mật khẩu mới phải có ít nhất %1 ký tự.").arg(kMinPasswordLength));
        return false;
    }

    QSqlQuery userQuery(m_db);
    userQuery.prepare(QStringLiteral("SELECT username FROM Users WHERE user_id = :id"));
    userQuery.bindValue(QStringLiteral(":id"), userId);
    if (!userQuery.exec() || !userQuery.next()) {
        setLastError(QStringLiteral("Không tìm thấy tài khoản."));
        return false;
    }
    const QString username = userQuery.value(QStringLiteral("username")).toString();

    QSqlQuery updateQuery(m_db);
    updateQuery.prepare(QStringLiteral("UPDATE Users SET password_hash = :hash WHERE user_id = :id"));
    updateQuery.bindValue(QStringLiteral(":hash"), hashPassword(newPassword));
    updateQuery.bindValue(QStringLiteral(":id"), userId);
    if (!updateQuery.exec()) {
        setLastError(QStringLiteral("Lỗi đặt lại mật khẩu: %1").arg(updateQuery.lastError().text()));
        return false;
    }

    m_loginThrottles.remove(username.toLower());
    return true;
}
