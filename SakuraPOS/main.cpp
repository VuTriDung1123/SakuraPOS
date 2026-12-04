#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include "DatabaseManager.h"
#include "ProductModel.h"
#include "CategoryModel.h"
#include "CartModel.h"

using namespace Qt::StringLiterals;

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);

    const bool dbReady = DatabaseManager::instance().initializeDatabase();
    if (!dbReady) {
        qCritical() << "CANH BAO: Khoi tao CSDL that bai:" << DatabaseManager::instance().lastError();
    } else {
        qInfo() << "SakuraPOS DB Mode:" << DatabaseManager::instance().databaseMode();
    }

    // 2. Đăng ký cả 2 Model cho QML
    qmlRegisterType<ProductModel>("SakuraPOS.Models", 1, 0, "ProductModel");
    qmlRegisterType<CategoryModel>("SakuraPOS.Models", 1, 0, "CategoryModel");
    qmlRegisterType<CartModel>("SakuraPOS.Models", 1, 0, "CartModel");
    qmlRegisterSingletonInstance("SakuraPOS.Backend", 1, 0, "DBManager", &DatabaseManager::instance());

    QQmlApplicationEngine engine;
    const QUrl url(u"qrc:/qt/qml/sakurapos/main.qml"_s);
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.load(url);
    if (engine.rootObjects().isEmpty()) {
        qCritical() << "LỖI NẶNG: Không tìm thấy file main.qml. Hãy kiểm tra lại file qml.qrc!";
        return -1;
    }

    return app.exec();
}