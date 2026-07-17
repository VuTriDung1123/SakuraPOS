import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SakuraPOS.Backend 1.0

Item {
    id: root
    signal logout()

    property var categoryModel
    property var productModel
    property var cartModel

    Rectangle {
        anchors.fill: parent
        color: "#F2F4F6"
        
        RowLayout {
            anchors.fill: parent
            spacing: 0

            // CỘT 1: DANH MỤC
            Rectangle {
                Layout.preferredWidth: 220; Layout.fillHeight: true
                color: "#F8F9FA"; border.color: "#E0E0E0"; border.width: 1
                ColumnLayout {
                    anchors.fill: parent; spacing: 0
                    
                    Rectangle {
                        Layout.fillWidth: true; Layout.preferredHeight: 70; color: "#FFFFFF"; border.color: "#E0E0E0"; border.width: 1
                        RowLayout {
                            anchors.fill: parent; anchors.margins: 10
                            Text { text: "👤"; font.pixelSize: 24 }
                            ColumnLayout {
                                Text { text: mainWindow.currentUserName; font.bold: true; color: "#333333" }
                                Text { text: "Thu ngân"; color: "#888888"; font.pixelSize: 12 }
                            }
                        }
                    }
                    
                    ListView {
                        id: catList
                        Layout.fillWidth: true; Layout.fillHeight: true
                        model: categoryModel; clip: true
                        delegate: Rectangle {
                            width: ListView.view.width; height: 60
                            color: catList.currentIndex === index ? "#E6F7FF" : "transparent"
                            Rectangle { width: 4; height: parent.height; color: "#1890FF"; visible: catList.currentIndex === index }
                            Text { anchors.verticalCenter: parent.verticalCenter; anchors.left: parent.left; anchors.leftMargin: 20; text: categoryName; font.bold: catList.currentIndex === index; color: catList.currentIndex === index ? "#1890FF" : "#333333" }
                            MouseArea { anchors.fill: parent; onClicked: { catList.currentIndex = index; productModel.loadProducts(categoryId); } }
                        }
                    }
                    
                    Button {
                        Layout.fillWidth: true; Layout.preferredHeight: 60
                        text: "ĐĂNG XUẤT"
                        background: Rectangle { color: "#FF4D4F" }
                        contentItem: Text { text: parent.text; color: "white"; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                        onClicked: root.logout()
                    }
                }
            }

            // CỘT 2: LƯỚI MÓN ĂN
            Rectangle {
                Layout.fillWidth: true; Layout.fillHeight: true; color: "#FFFFFF"
                GridView {
                    id: prodGrid
                    anchors.fill: parent; anchors.margins: 15
                    model: productModel
                    cellWidth: 180; cellHeight: 220; clip: true
                    delegate: Item {
                        width: prodGrid.cellWidth; height: prodGrid.cellHeight
                        Rectangle {
                            anchors.fill: parent; anchors.margins: 8; radius: 8; border.color: "#E0E0E0"; border.width: 1
                            ColumnLayout {
                                anchors.fill: parent; spacing: 0
                                Rectangle {
                                    Layout.fillWidth: true; Layout.preferredHeight: 120; radius: 8; color: "#FFE4EC"
                                    Rectangle { width: parent.width; height: 8; color: parent.color; anchors.bottom: parent.bottom } 
                                    Rectangle { anchors.top: parent.top; anchors.right: parent.right; anchors.margins: 5; width: 50; height: 25; radius: 5; color: "black"; opacity: 0.7 }
                                    Text { anchors.top: parent.top; anchors.right: parent.right; anchors.margins: 5; width: 50; height: 25; text: (price/1000) + "K"; color: "white"; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                }
                                Rectangle {
                                    Layout.fillWidth: true; Layout.fillHeight: true; color: "#333333"; radius: 8
                                    Rectangle { width: parent.width; height: 8; color: parent.color; anchors.top: parent.top }
                                    Text { anchors.fill: parent; anchors.margins: 10; text: productName; color: "white"; font.bold: true; wrapMode: Text.WordWrap; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                }
                            }
                            MouseArea { anchors.fill: parent; onClicked: cartModel.addToCart(productId, productName, price) }
                        }
                    }
                }
            }

            // CỘT 3: GIỎ HÀNG & THANH TOÁN
            Rectangle {
                Layout.preferredWidth: 380; Layout.fillHeight: true; color: "#FFFFFF"; border.color: "#E0E0E0"; border.width: 1
                ColumnLayout {
                    anchors.fill: parent; spacing: 0
                    
                    Rectangle {
                        Layout.fillWidth: true; Layout.preferredHeight: 60; color: "#F8F9FA"; border.color: "#E0E0E0"; border.width: 1
                        RowLayout {
                            anchors.fill: parent; anchors.margins: 15
                            Text { text: "🛒 Giỏ hàng (" + cartModel.rowCount() + ")"; font.pixelSize: 16; font.bold: true; color: "#333333"; Layout.fillWidth: true }
                            Text { text: "🗑 Xóa hết"; color: "red"; font.pixelSize: 14; MouseArea { anchors.fill: parent; onClicked: cartModel.clearCart() } }
                        }
                    }

                    ListView {
                        Layout.fillWidth: true; Layout.fillHeight: true; Layout.margins: 15
                        model: cartModel; clip: true; spacing: 15
                        delegate: RowLayout {
                            width: parent.width
                            ColumnLayout {
                                Layout.fillWidth: true; spacing: 4
                                Text { text: cartProductName; font.pixelSize: 16; font.bold: true; color: "#333333" }
                                Text { text: cartPrice.toLocaleString() + " đ"; font.pixelSize: 14; color: "#888888" }
                            }
                            RowLayout {
                                Button { text: "-"; Layout.preferredWidth: 30; onClicked: cartModel.updateQuantity(index, -1) }
                                Text { text: quantity; font.pixelSize: 16; font.bold: true }
                                Button { text: "+"; Layout.preferredWidth: 30; onClicked: cartModel.updateQuantity(index, 1) }
                            }
                            Text { text: itemTotal.toLocaleString() + " đ"; Layout.preferredWidth: 80; horizontalAlignment: Text.AlignRight; font.pixelSize: 16; font.bold: true }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true; Layout.preferredHeight: 120; color: "#F8F9FA"
                        ColumnLayout {
                            anchors.fill: parent; anchors.margins: 15; spacing: 10
                            RowLayout {
                                Text { text: "Tổng cộng:"; font.pixelSize: 18; color: "#333333"; Layout.fillWidth: true }
                                Text { text: cartModel.totalAmount.toLocaleString() + " đ"; font.pixelSize: 24; font.bold: true; color: "#FF8EAF" }
                            }
                            Button {
                                Layout.fillWidth: true; Layout.fillHeight: true
                                background: Rectangle { color: cartModel.totalAmount > 0 ? "#1890FF" : "#E0E0E0"; radius: 5 }
                                contentItem: Text { text: "THANH TOÁN"; color: "white"; font.pixelSize: 20; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                enabled: cartModel.totalAmount > 0
                                onClicked: cartModel.checkout(mainWindow.currentUserId, "Tại quầy")
                            }
                        }
                    }
                }
            }
        }
    }
}