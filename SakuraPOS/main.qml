import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SakuraPOS.Models 1.0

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
        anchors.fill: parent
        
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