#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include "DatabaseManager.h"

using namespace Qt::StringLiterals; // Khai báo namespace để dùng hậu tố _s

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);

    // GỌI KHỞI TẠO DATABASE NGAY TẠI ĐÂY
    DatabaseManager::instance().initializeDatabase();

    QQmlApplicationEngine engine;
    const QUrl url(u"qrc:/SakuraPOS/main.qml"_s); // Đã đổi _qs thành _s
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.load(url);

    return app.exec();
}