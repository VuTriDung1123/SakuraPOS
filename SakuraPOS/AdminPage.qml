import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SakuraPOS.Backend 1.0

Item {
    id: root
    signal backToHome()

    property var categoryModel
    property var productModel

    property color bgMain: "#FFF0F5"
    property color surface: "#FFFFFF"
    property color primary: "#FF8EAF"
    property color borderSoft: "#FFE4EC"
    property color inputBg: "#FFF7FA"
    property color textMain: "#4A4A4A"
    property color textSub: "#888888"

    Rectangle {
        anchors.fill: parent
        color: bgMain

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 25
            spacing: 20

            RowLayout {
                Button {
                    text: "⬅ Đăng xuất"
                    font.bold: true
                    font.pixelSize: 15
                    Layout.preferredHeight: 40
                    background: Rectangle { color: surface; radius: 8; border.color: borderSoft; border.width: 1 }
                    contentItem: Text { text: parent.text; color: primary; font: parent.font; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    onClicked: root.backToHome()
                }
                Item { Layout.fillWidth: true }
                Text {
                    text: "QUẢN TRỊ DANH MỤC & THỰC ĐƠN"
                    font.pixelSize: 26
                    font.bold: true
                    color: primary
                }
            }

            TabBar {
                id: adminTabs
                Layout.fillWidth: true
                background: Rectangle { color: "transparent" }

                TabButton {
                    id: tabMenu
                    text: "QUẢN LÝ THỰC ĐƠN"
                    font.bold: true
                    font.pixelSize: 16
                    contentItem: Text { text: tabMenu.text; font: tabMenu.font; color: tabMenu.checked ? primary : textSub; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    background: Rectangle { color: "transparent"; Rectangle { width: parent.width; height: 3; color: primary; anchors.bottom: parent.bottom; visible: tabMenu.checked } }
                }
                TabButton {
                    id: tabStaff
                    text: "QUẢN LÝ NHÂN VIÊN"
                    font.bold: true
                    font.pixelSize: 16
                    contentItem: Text { text: tabStaff.text; font: tabStaff.font; color: tabStaff.checked ? primary : textSub; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    background: Rectangle { color: "transparent"; Rectangle { width: parent.width; height: 3; color: primary; anchors.bottom: parent.bottom; visible: tabStaff.checked } }
                }
            }

            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: adminTabs.currentIndex

                RowLayout {
                    spacing: 25

                    Rectangle {
                        Layout.preferredWidth: 350
                        Layout.fillHeight: true
                        radius: 12
                        color: surface
                        border.color: borderSoft
                        border.width: 1

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 20
                            spacing: 15

                            Text { text: "Thêm Danh Mục Mới"; font.bold: true; font.pixelSize: 18; color: textMain }
                            TextField {
                                id: txtNewCat
                                Layout.fillWidth: true
                                Layout.preferredHeight: 45
                                placeholderText: "VD: Đồ ăn vặt"
                                font.pixelSize: 15
                                leftPadding: 15
                                background: Rectangle { radius: 8; color: inputBg; border.color: borderSoft; border.width: 1 }
                            }
                            Button {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 45
                                text: "LƯU DANH MỤC"
                                background: Rectangle { color: primary; radius: 8 }
                                contentItem: Text { text: parent.text; color: "white"; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                onClicked: {
                                    if (txtNewCat.text.trim() !== "") {
                                        DBManager.addCategory(txtNewCat.text.trim())
                                        categoryModel.loadCategories()
                                        txtNewCat.text = ""
                                    }
                                }
                            }

                            Rectangle { Layout.fillWidth: true; height: 1; color: borderSoft; Layout.margins: 10 }
                            Text { text: "Danh sách hiện tại:"; font.bold: true; color: textSub; font.pixelSize: 14 }

                            ListView {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                model: categoryModel
                                spacing: 10
                                delegate: RowLayout {
                                    width: ListView.view.width
                                    visible: categoryId !== -1
                                    Text { text: categoryName; font.pixelSize: 16; font.bold: true; Layout.fillWidth: true; color: textMain }
                                    Button {
                                        text: "Xóa"
                                        Layout.preferredHeight: 30
                                        background: Rectangle { color: "#FFF0F0"; radius: 6; border.color: "#FF4D4F"; border.width: 1 }
                                        contentItem: Text { text: parent.text; color: "#FF4D4F"; font.bold: true; font.pixelSize: 13; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                        onClicked: {
                                            DBManager.deleteCategory(categoryId)
                                            categoryModel.loadCategories()
                                            productModel.loadProducts(-1)
                                        }
                                    }
                                }
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: 12
                        color: surface
                        border.color: borderSoft
                        border.width: 1

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 25
                            spacing: 15

                            Text { text: "Quản Lý Món Ăn"; font.bold: true; font.pixelSize: 22; color: textMain }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10
                                ComboBox {
                                    id: cbCategory
                                    Layout.preferredWidth: 150
                                    Layout.preferredHeight: 45
                                    model: categoryModel
                                    textRole: "categoryName"
                                    valueRole: "categoryId"
                                    font.pixelSize: 14
                                    background: Rectangle { radius: 8; color: inputBg; border.color: borderSoft; border.width: 1 }
                                }
                                TextField {
                                    id: txtNewProd
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 45
                                    placeholderText: "Tên món..."
                                    font.pixelSize: 14
                                    leftPadding: 15
                                    background: Rectangle { radius: 8; color: inputBg; border.color: borderSoft; border.width: 1 }
                                }
                                TextField {
                                    id: txtNewPrice
                                    Layout.preferredWidth: 120
                                    Layout.preferredHeight: 45
                                    placeholderText: "Giá bán..."
                                    font.pixelSize: 14
                                    leftPadding: 15
                                    validator: IntValidator {bottom: 0}
                                    background: Rectangle { radius: 8; color: inputBg; border.color: borderSoft; border.width: 1 }
                                }
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10

                                TextField {
                                    id: txtNewImage
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 45
                                    placeholderText: "Hình ảnh (URL hoặc đường dẫn)... (Không bắt buộc)"
                                    font.pixelSize: 14
                                    leftPadding: 15
                                    background: Rectangle { radius: 8; color: inputBg; border.color: borderSoft; border.width: 1 }
                                }

                                Button {
                                    Layout.preferredWidth: 120
                                    Layout.preferredHeight: 45
                                    text: "LƯU MÓN"
                                    background: Rectangle { color: primary; radius: 8 }
                                    contentItem: Text { text: parent.text; color: "white"; font.bold: true; font.pixelSize: 14; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                    onClicked: {
                                        var catId = cbCategory.currentValue;
                                        var priceVal = parseFloat(txtNewPrice.text.trim());

                                        if (catId === undefined || catId === -1) return;
                                        if (txtNewProd.text.trim() === "" || isNaN(priceVal)) return;

                                        var imgPath = txtNewImage.text.trim();
                                        var success = DBManager.addProduct(catId, txtNewProd.text.trim(), priceVal, imgPath);

                                        if (success) {
                                            var filterId = cbFilter.currentValue !== undefined ? cbFilter.currentValue : -1;
                                            productModel.loadProducts(filterId);

                                            txtNewProd.text = "";
                                            txtNewPrice.text = "";
                                            txtNewImage.text = "";
                                        }
                                    }
                                }
                            }

                            Rectangle { Layout.fillWidth: true; height: 1; color: borderSoft; Layout.margins: 5 }

                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: "Danh sách món ăn:"; font.bold: true; color: textSub; font.pixelSize: 15 }
                                Item { Layout.fillWidth: true }
                                Text { text: "Lọc:"; color: textSub; font.pixelSize: 15 }
                                ComboBox {
                                    id: cbFilter
                                    Layout.preferredWidth: 150
                                    Layout.preferredHeight: 35
                                    model: categoryModel
                                    textRole: "categoryName"
                                    valueRole: "categoryId"
                                    font.pixelSize: 14
                                    background: Rectangle { radius: 8; color: inputBg; border.color: borderSoft; border.width: 1 }
                                    onActivated: productModel.loadProducts(currentValue)
                                }
                            }

                            ListView {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                model: productModel
                                spacing: 10
                                delegate: Rectangle {
                                    width: ListView.view.width
                                    height: 60
                                    radius: 8
                                    color: inputBg
                                    border.color: borderSoft
                                    border.width: 1
                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.margins: 10
                                        Rectangle { width: 40; height: 40; radius: 5; color: surface; Text { anchors.centerIn: parent; text: "🍵"; font.pixelSize: 20 } }
                                        ColumnLayout {
                                            Layout.fillWidth: true
                                            spacing: 2
                                            Text { text: productName; font.pixelSize: 16; font.bold: true; color: textMain }
                                            Text { text: price.toLocaleString() + " VND"; color: primary; font.pixelSize: 14 }
                                        }
                                        Button {
                                            text: "Xóa"
                                            Layout.preferredHeight: 35
                                            background: Rectangle { color: "#FFF0F0"; radius: 6; border.color: "#FF4D4F"; border.width: 1 }
                                            contentItem: Text { text: parent.text; color: "#FF4D4F"; font.bold: true; font.pixelSize: 13; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                            onClicked: {
                                                DBManager.deleteProduct(productId)
                                                var filterId = cbFilter.currentValue !== undefined ? cbFilter.currentValue : -1
                                                productModel.loadProducts(filterId)
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 12
                    color: surface
                    border.color: borderSoft
                    border.width: 1

                    ColumnLayout {
                        anchors.centerIn: parent
                        width: 400
                        spacing: 20

                        Text {
                            text: "Tạo Tài Khoản Nhân Viên 🌸"
                            font.bold: true
                            font.pixelSize: 22
                            color: textMain
                            Layout.alignment: Qt.AlignHCenter
                            Layout.bottomMargin: 10
                        }

                        TextField {
                            id: txtStaffName
                            Layout.fillWidth: true
                            Layout.preferredHeight: 50
                            placeholderText: "Họ và tên (VD: Nguyễn Văn A)"
                            font.pixelSize: 15
                            leftPadding: 15
                            background: Rectangle { radius: 8; color: inputBg; border.color: borderSoft; border.width: 1 }
                        }

                        TextField {
                            id: txtStaffUser
                            Layout.fillWidth: true
                            Layout.preferredHeight: 50
                            placeholderText: "Tên đăng nhập (VD: nva)"
                            font.pixelSize: 15
                            leftPadding: 15
                            background: Rectangle { radius: 8; color: inputBg; border.color: borderSoft; border.width: 1 }
                        }

                        TextField {
                            id: txtStaffPass
                            Layout.fillWidth: true
                            Layout.preferredHeight: 50
                            placeholderText: "Mật khẩu"
                            echoMode: TextInput.Password
                            font.pixelSize: 15
                            leftPadding: 15
                            background: Rectangle { radius: 8; color: inputBg; border.color: borderSoft; border.width: 1 }
                        }

                        Text {
                            id: lblStaffStatus
                            text: ""
                            color: "#2ECC71"
                            visible: false
                            font.pixelSize: 14
                            font.bold: true
                            wrapMode: Text.WordWrap
                            horizontalAlignment: Text.AlignHCenter
                            Layout.fillWidth: true
                        }

                        Button {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 50
                            Layout.topMargin: 10
                            text: "TẠO TÀI KHOẢN"
                            background: Rectangle { color: primary; radius: 8 }
                            contentItem: Text { text: parent.text; color: "white"; font.bold: true; font.pixelSize: 15; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                            onClicked: {
                                var fullName = txtStaffName.text.trim()
                                var username = txtStaffUser.text.trim()
                                var password = txtStaffPass.text

                                if (fullName === "" || username === "" || password === "") {
                                    lblStaffStatus.text = "⚠ Vui lòng nhập đầy đủ họ tên, tên đăng nhập và mật khẩu!"
                                    lblStaffStatus.color = "#FF4D4F"
                                    lblStaffStatus.visible = true
                                    return
                                }

                                var ok = DBManager.addUser(username, password, fullName)
                                if (ok) {
                                    lblStaffStatus.text = "✅ Tạo tài khoản thu ngân thành công!"
                                    lblStaffStatus.color = "#2ECC71"
                                    lblStaffStatus.visible = true
                                    txtStaffName.text = ""
                                    txtStaffUser.text = ""
                                    txtStaffPass.text = ""
                                } else {
                                    lblStaffStatus.text = "❌ " + (DBManager.lastError !== "" ? DBManager.lastError : "Không thể tạo tài khoản!")
                                    lblStaffStatus.color = "#FF4D4F"
                                    lblStaffStatus.visible = true
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}