import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SakuraPOS.Backend 1.0

Item {
    id: root
    
    // Phát tín hiệu ra ngoài khi đăng nhập thành công
    signal loginSuccess(int userId, string fullName, string role)

    Rectangle {
        anchors.fill: parent
        color: "#FFFFFF" // Nền trắng y hệt hình mẫu

        ColumnLayout {
            anchors.centerIn: parent
            spacing: 25
            width: 400

            // Logo & Tiêu đề
            ColumnLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: 5
                RowLayout {
                    Layout.alignment: Qt.AlignHCenter
                    Text { text: "🌸"; font.pixelSize: 45 }
                    Text { text: "SakuraPOS"; font.pixelSize: 45; font.bold: true; color: "#FF8EAF" }
                }
                Text { text: "Hệ thống quản lý bán hàng"; font.pixelSize: 18; color: "#95A5A6"; Layout.alignment: Qt.AlignHCenter }
            }

            Item { Layout.preferredHeight: 15 }

            // Ô nhập liệu đã FIX lỗi chữ nhỏ & tàng hình
            TextField {
                id: txtUsername
                Layout.fillWidth: true; Layout.preferredHeight: 55
                placeholderText: "admin"
                font.pixelSize: 18
                color: "#333333" // Màu chữ xám đen rõ nét
                leftPadding: 20
                background: Rectangle { radius: 12; border.color: "#E0E0E0"; color: "#FAFAFA" }
            }

            TextField {
                id: txtPassword
                Layout.fillWidth: true; Layout.preferredHeight: 55
                placeholderText: "•••••"
                echoMode: TextInput.Password
                font.pixelSize: 18
                color: "#333333"
                leftPadding: 20
                background: Rectangle { radius: 12; border.color: "#E0E0E0"; color: "#FAFAFA" }
            }

            Text { id: lblError; color: "#FF4D4F"; text: "Sai tài khoản hoặc mật khẩu!"; visible: false; font.pixelSize: 14; Layout.alignment: Qt.AlignHCenter }

            Button {
                Layout.fillWidth: true; Layout.preferredHeight: 55; Layout.topMargin: 10
                text: "ĐĂNG NHẬP"
                font.bold: true; font.pixelSize: 18
                background: Rectangle { color: "#FF8EAF"; radius: 12 }
                contentItem: Text { text: parent.text; color: "white"; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                onClicked: {
                    var result = DBManager.loginUser(txtUsername.text, txtPassword.text)
                    if (result.success) {
                        lblError.visible = false
                        root.loginSuccess(result.userId, result.fullName, result.role)
                    } else {
                        lblError.visible = true
                    }
                }
            }
        }
    }
}