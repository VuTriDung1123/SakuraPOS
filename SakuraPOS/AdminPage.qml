import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SakuraPOS.Backend 1.0

Item {
    id: root
    signal backToHome()

    property var categoryModel
    property var productModel

    Rectangle {
        anchors.fill: parent; color: "#F4F6F9"
        
        ColumnLayout {
            anchors.fill: parent; anchors.margins: 25; spacing: 20

            // Header
            RowLayout {
                Button { 
                    text: "⬅ Đăng xuất"; font.bold: true
                    onClicked: root.backToHome() 
                }
                Item { Layout.fillWidth: true }
                Text { text: "QUẢN TRỊ DANH MỤC & THỰC ĐƠN"; font.pixelSize: 26; font.bold: true; color: "#333333" }
            }

            TabBar {
                id: adminTabs
                Layout.fillWidth: true
                background: Rectangle { color: "transparent" }
                TabButton { text: "QUẢN LÝ THỰC ĐƠN"; font.bold: true; font.pixelSize: 16 }
                TabButton { text: "QUẢN LÝ NHÂN VIÊN"; font.bold: true; font.pixelSize: 16 }
            }

            StackLayout {
                Layout.fillWidth: true; Layout.fillHeight: true
                currentIndex: adminTabs.currentIndex

                // --- TAB 1: THỰC ĐƠN ---
                RowLayout {
                    spacing: 25
                    
                    // CỘT TRÁI: DANH MỤC
                    Rectangle {
                        Layout.preferredWidth: 350; Layout.fillHeight: true; radius: 12; color: "#FFFFFF"
                        ColumnLayout {
                            anchors.fill: parent; anchors.margins: 20; spacing: 15
                            Text { text: "Thêm Danh Mục Mới"; font.bold: true; font.pixelSize: 18 }
                            TextField { id: txtNewCat; Layout.fillWidth: true; placeholderText: "VD: Đồ ăn vặt"; font.pixelSize: 16 }
                            Button {
                                Layout.fillWidth: true; text: "LƯU DANH MỤC"
                                background: Rectangle { color: "#FF8EAF"; radius: 8 }
                                contentItem: Text { text: parent.text; color: "white"; font.bold: true; horizontalAlignment: Text.AlignHCenter }
                                onClicked: {
                                    if (txtNewCat.text !== "") {
                                        DBManager.addCategory(txtNewCat.text)
                                        categoryModel.loadCategories()
                                        txtNewCat.text = ""
                                    }
                                }
                            }
                            
                            Rectangle { Layout.fillWidth: true; height: 1; color: "#E0E0E0"; Layout.margins: 10 }
                            Text { text: "Danh sách hiện tại:"; font.bold: true; color: "#888888" }
                            
                            ListView {
                                Layout.fillWidth: true; Layout.fillHeight: true; clip: true
                                model: categoryModel; spacing: 10
                                delegate: RowLayout {
                                    width: ListView.view.width
                                    visible: categoryId !== -1 
                                    Text { text: categoryName; font.pixelSize: 16; Layout.fillWidth: true; color: "#333333" }
                                    Button {
                                        text: "Xóa"
                                        background: Rectangle { color: "#FFEAEA"; radius: 5; border.color: "#FF4D4F"; border.width: 1 }
                                        contentItem: Text { text: parent.text; color: "#FF4D4F"; font.bold: true }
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

                    // CỘT PHẢI: MÓN ĂN
                    Rectangle {
                        Layout.fillWidth: true; Layout.fillHeight: true; radius: 12; color: "#FFFFFF"
                        ColumnLayout {
                            anchors.fill: parent; anchors.margins: 25; spacing: 15
                            Text { text: "Quản Lý Món Ăn"; font.bold: true; font.pixelSize: 22 }
                            
                            // Form nhập nhanh nằm ngang
                            RowLayout {
                                Layout.fillWidth: true; spacing: 10
                                ComboBox { id: cbCategory; Layout.preferredWidth: 150; Layout.preferredHeight: 45; model: categoryModel; textRole: "categoryName"; valueRole: "categoryId"; font.pixelSize: 14 }
                                TextField { id: txtNewProd; Layout.fillWidth: true; Layout.preferredHeight: 45; placeholderText: "Tên món..."; font.pixelSize: 14 }
                                TextField { id: txtNewPrice; Layout.preferredWidth: 120; Layout.preferredHeight: 45; placeholderText: "Giá bán..."; font.pixelSize: 14; validator: IntValidator {bottom: 0} }
                            }
                            RowLayout {
                                Layout.fillWidth: true; spacing: 10
                                
                                // Đã đổi Placeholder để nhắc người dùng đây là tùy chọn
                                TextField { 
                                    id: txtNewImage
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 45
                                    placeholderText: "Hình ảnh (URL hoặc đường dẫn)... (Không bắt buộc)"
                                    font.pixelSize: 14 
                                }
                                
                                Button {
                                    Layout.preferredWidth: 120; Layout.preferredHeight: 45; text: "LƯU MÓN"
                                    background: Rectangle { color: "#1890FF"; radius: 8 }
                                    contentItem: Text { text: parent.text; color: "white"; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                    onClicked: {
                                        var catId = cbCategory.currentValue
                                        
                                        // 1. Chỉ kiểm tra Tên món và Giá tiền phải được nhập
                                        if (catId !== undefined && catId !== -1 && txtNewProd.text.trim() !== "" && txtNewPrice.text.trim() !== "") {
                                            
                                            // 2. Lấy link ảnh (nếu không nhập sẽ là chuỗi rỗng "", C++ vẫn xử lý tốt)
                                            var imgPath = txtNewImage.text.trim()
                                            
                                            // 3. Gọi C++ để thêm món
                                            var success = DBManager.addProduct(catId, txtNewProd.text, parseFloat(txtNewPrice.text), imgPath)
                                            
                                            if (success) {
                                                // 4. FIX LỖI TẢI LẠI: Đảm bảo truyền đúng ID lọc, nếu undefined thì truyền -1 (Tất cả)
                                                var filterId = cbFilter.currentValue !== undefined ? cbFilter.currentValue : -1
                                                productModel.loadProducts(filterId)
                                                
                                                // 5. Xóa trắng form sau khi lưu
                                                txtNewProd.text = ""
                                                txtNewPrice.text = ""
                                                txtNewImage.text = ""
                                                console.log("✅ Đã lưu món thành công!")
                                            } else {
                                                console.log("❌ Lỗi Database: Không thể thêm món.")
                                            }
                                        } else {
                                            console.log("⚠️ Vui lòng nhập Tên món, Giá bán và chọn Danh mục hợp lệ.")
                                        }
                                    }
                                }
                            }

                            Rectangle { Layout.fillWidth: true; height: 1; color: "#E0E0E0"; Layout.margins: 5 }

                            // Bảng danh sách & Bộ lọc
                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: "Danh sách món ăn:"; font.bold: true; color: "#888888" }
                                Item { Layout.fillWidth: true }
                                Text { text: "Lọc:"; color: "#888888" }
                                ComboBox {
                                    id: cbFilter
                                    Layout.preferredWidth: 150; Layout.preferredHeight: 35
                                    model: categoryModel; textRole: "categoryName"; valueRole: "categoryId"
                                    onActivated: productModel.loadProducts(currentValue)
                                }
                            }

                            ListView {
                                Layout.fillWidth: true; Layout.fillHeight: true; clip: true
                                model: productModel; spacing: 10
                                delegate: Rectangle {
                                    width: ListView.view.width; height: 60
                                    radius: 8; color: "#F8FAFC"; border.color: "#E0E0E0"; border.width: 1
                                    RowLayout {
                                        anchors.fill: parent; anchors.margins: 10
                                        Rectangle { width: 40; height: 40; radius: 5; color: "#FFE4EC"; Text { anchors.centerIn: parent; text: "🍵" } }
                                        ColumnLayout {
                                            Layout.fillWidth: true; spacing: 2
                                            Text { text: productName; font.pixelSize: 16; font.bold: true; color: "#333333" }
                                            Text { text: price.toLocaleString() + " VND"; color: "#FF8EAF"; font.pixelSize: 14 }
                                        }
                                        Button {
                                            text: "Xóa"
                                            background: Rectangle { color: "#FFEAEA"; radius: 5; border.color: "#FF4D4F"; border.width: 1 }
                                            contentItem: Text { text: parent.text; color: "#FF4D4F"; font.bold: true }
                                            onClicked: {
                                                DBManager.deleteProduct(productId)
                                                productModel.loadProducts(cbFilter.currentValue)
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                // --- TAB 2: NHÂN SỰ ---
                Rectangle {
                    Layout.fillWidth: true; Layout.fillHeight: true; radius: 12; color: "#FFFFFF"
                    ColumnLayout {
                        anchors.centerIn: parent; width: 400; spacing: 20
                        Text { text: "Tạo Tài Khoản Nhân Viên (POS)"; font.bold: true; font.pixelSize: 22; Layout.alignment: Qt.AlignHCenter }
                        
                        TextField { 
                            id: txtStaffName
                            Layout.fillWidth: true
                            Layout.preferredHeight: 50
                            placeholderText: "Họ và tên (VD: Nguyễn Văn A)"
                            font.pixelSize: 16
                            leftPadding: 15
                            background: Rectangle { 
                                radius: 8
                                border.color: "#E0E0E0" 
                            } 
                        }

                        TextField { 
                            id: txtStaffUser
                            Layout.fillWidth: true
                            Layout.preferredHeight: 50
                            placeholderText: "Tên đăng nhập (VD: nva)"
                            font.pixelSize: 16
                            leftPadding: 15
                            background: Rectangle { 
                                radius: 8
                                border.color: "#E0E0E0" 
                            } 
                        }

                        TextField { 
                            id: txtStaffPass
                            Layout.fillWidth: true
                            Layout.preferredHeight: 50
                            placeholderText: "Mật khẩu"
                            echoMode: TextInput.Password
                            font.pixelSize: 16
                            leftPadding: 15
                            background: Rectangle { 
                                radius: 8
                                border.color: "#E0E0E0" 
                            } 
                        }
                        Text { id: lblStaffSuccess; text: "✅ Tạo tài khoản thành công!"; color: "#2ECC71"; visible: false; font.pixelSize: 16; Layout.alignment: Qt.AlignHCenter }

                        Button {
                            Layout.fillWidth: true; Layout.preferredHeight: 50; Layout.topMargin: 10
                            text: "TẠO TÀI KHOẢN"
                            background: Rectangle { color: "#FF8EAF"; radius: 8 }
                            contentItem: Text { text: parent.text; color: "white"; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                            onClicked: {
                                if (txtStaffName.text !== "" && txtStaffUser.text !== "" && txtStaffPass.text !== "") {
                                    DBManager.addUser(txtStaffUser.text, txtStaffPass.text, txtStaffName.text)
                                    lblStaffSuccess.visible = true
                                    txtStaffName.text = ""; txtStaffUser.text = ""; txtStaffPass.text = ""
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}