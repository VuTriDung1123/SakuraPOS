import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SakuraPOS.Models 1.0
import SakuraPOS.Backend 1.0

ApplicationWindow {
    id: mainWindow
    visible: true
    width: 1280
    height: 720
    title: "SakuraPOS"

    property int currentUserId: -1
    property string currentUserName: ""
    property string currentUserRole: ""

    // Models dùng chung
    CategoryModel { id: mainCategoryModel }
    ProductModel { id: mainProductModel }
    CartModel { id: mainCartModel }

    StackView {
        id: stackView
        anchors.top: dbErrorBanner.visible ? dbErrorBanner.bottom : parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        
        initialItem: LoginPage {
            onLoginSuccess: function(userId, fullName, role) {
                mainWindow.currentUserId = userId
                mainWindow.currentUserName = fullName
                mainWindow.currentUserRole = role
                
                // PHÂN QUYỀN ĐÚNG CHUẨN: Admin & Nhân viên
                if (role === "Admin") {
                    stackView.push(adminComponent)
                } else {
                    stackView.push(posComponent)
                }
            }
        }
    }

    // Cảnh báo trực quan nếu khởi tạo cơ sở dữ liệu thất bại
    Rectangle {
        id: dbErrorBanner
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: visible ? 44 : 0
        visible: !DBManager.isDatabaseReady
        color: "#FFF1F0"
        border.color: "#FFA39E"
        border.width: 1
        z: 100

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 16
            anchors.rightMargin: 16
            spacing: 10
            Text {
                text: "⚠ Lỗi kết nối CSDL: " + (DBManager.lastError !== "" ? DBManager.lastError : "Không thể khởi tạo cơ sở dữ liệu.")
                color: "#CF1322"
                font.bold: true
                font.pixelSize: 13
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
        }
    }

    Component {
        id: adminComponent
        AdminPage {
            categoryModel: mainCategoryModel
            productModel: mainProductModel
            onBackToHome: stackView.pop()
        }
    }

    Component {
        id: posComponent
        PosPage {
            categoryModel: mainCategoryModel
            productModel: mainProductModel
            cartModel: mainCartModel
            onLogout: stackView.pop()
        }
    }
}