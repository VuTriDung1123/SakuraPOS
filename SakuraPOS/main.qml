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

    // Đồng bộ phiên đăng nhập từ Backend (Single Source of Truth)
    readonly property int currentUserId: DBManager.currentUserId
    readonly property string currentUserName: DBManager.currentUserName
    readonly property string currentUserRole: DBManager.currentUserRole

    // Models dùng chung
    CategoryModel { id: mainCategoryModel }
    ProductModel { id: mainProductModel }
    CartModel { id: mainCartModel }

    // Đăng xuất an toàn: hủy phiên C++, dọn sạch giỏ hàng, reset bộ lọc & xóa form đăng nhập
    function performLogout() {
        DBManager.logout()
        mainCartModel.clearCart()
        mainProductModel.setSearchQuery("")
        mainProductModel.loadProducts(-1)
        stackView.pop(null)
        if (loginPageItem && loginPageItem.resetForm) {
            loginPageItem.resetForm()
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

    StackView {
        id: stackView
        anchors.top: dbErrorBanner.visible ? dbErrorBanner.bottom : parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom

        initialItem: LoginPage {
            id: loginPageItem
            onLoginSuccess: function(userId, fullName, role) {
                // Tải lại danh mục & thực đơn sạch cho phiên mới
                mainCategoryModel.loadCategories()
                mainProductModel.setSearchQuery("")
                mainProductModel.loadProducts(-1)
                mainCartModel.clearCart()

                // PHÂN QUYỀN ĐÚNG CHUẨN: Admin & Nhân viên (Cashier)
                if (role === "Admin") {
                    stackView.push(adminComponent)
                } else {
                    stackView.push(posComponent)
                }
            }
        }
    }

    Component {
        id: adminComponent
        AdminPage {
            categoryModel: mainCategoryModel
            productModel: mainProductModel
            onBackToHome: mainWindow.performLogout()
        }
    }

    Component {
        id: posComponent
        PosPage {
            categoryModel: mainCategoryModel
            productModel: mainProductModel
            cartModel: mainCartModel
            onLogout: mainWindow.performLogout()
        }
    }
}
