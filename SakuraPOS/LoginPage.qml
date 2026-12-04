import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SakuraPOS.Backend 1.0

Item {
    id: root

    // Phát tín hiệu ra ngoài khi đăng nhập thành công
    signal loginSuccess(int userId, string fullName, string role)

    // Xóa sạch thông tin đăng nhập khi quay về màn hình này (tránh lộ mật khẩu sau khi đăng xuất)
    function resetForm() {
        txtUsername.text = ""
        txtPassword.text = ""
        lblError.text = ""
        lblError.visible = false
        txtUsername.forceActiveFocus()
    }

    function attemptLogin() {
        if (!DBManager.isDatabaseReady) {
            lblError.text = DBManager.lastError !== "" ? DBManager.lastError : "Cơ sở dữ liệu chưa sẵn sàng!"
            lblError.visible = true
            return
        }
        var result = DBManager.loginUser(txtUsername.text, txtPassword.text)
        if (result.success) {
            lblError.visible = false
            lblError.text = ""
            // Xóa mật khẩu ngay lập tức khỏi ô nhập liệu sau khi đăng nhập thành công
            txtPassword.text = ""
            root.loginSuccess(result.userId, result.fullName, result.role)
        } else {
            lblError.text = result.error ? result.error : "Sai tài khoản hoặc mật khẩu!"
            lblError.visible = true
            txtPassword.text = ""
            txtPassword.forceActiveFocus()
        }
    }

    Rectangle {
        anchors.fill: parent
        color: "#FFFFFF"

        ColumnLayout {
            anchors.centerIn: parent
            spacing: 20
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

            Item { Layout.preferredHeight: 10 }

            TextField {
                id: txtUsername
                Layout.fillWidth: true; Layout.preferredHeight: 55
                placeholderText: "Tên đăng nhập"
                font.pixelSize: 18
                color: "#333333"
                leftPadding: 20
                background: Rectangle { radius: 12; border.color: txtUsername.activeFocus ? "#FF8EAF" : "#FFE4EC"; border.width: txtUsername.activeFocus ? 2 : 1; color: "#FFF7FA" }
                onAccepted: txtPassword.forceActiveFocus()
            }

            TextField {
                id: txtPassword
                Layout.fillWidth: true; Layout.preferredHeight: 55
                placeholderText: "Mật khẩu"
                echoMode: TextInput.Password
                font.pixelSize: 18
                color: "#333333"
                leftPadding: 20
                background: Rectangle { radius: 12; border.color: txtPassword.activeFocus ? "#FF8EAF" : "#FFE4EC"; border.width: txtPassword.activeFocus ? 2 : 1; color: "#FFF7FA" }
                onAccepted: root.attemptLogin()
            }

            Text {
                id: lblError
                color: "#FF4D4F"
                text: ""
                visible: false
                font.pixelSize: 14
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
                Layout.fillWidth: true
            }

            Button {
                Layout.fillWidth: true; Layout.preferredHeight: 55; Layout.topMargin: 5
                text: "ĐĂNG NHẬP"
                font.bold: true; font.pixelSize: 18
                enabled: DBManager.isDatabaseReady
                background: Rectangle { color: parent.enabled ? (parent.pressed ? "#E87699" : "#FF8EAF") : "#D9D9D9"; radius: 12 }
                contentItem: Text { text: parent.text; color: "white"; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                onClicked: root.attemptLogin()
            }

            // Hiển thị trạng thái chế độ CSDL Dual-Mode (Supabase / SQLite)
            Rectangle {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 8
                Layout.preferredHeight: 28
                Layout.preferredWidth: dbModeRow.implicitWidth + 24
                radius: 14
                color: DBManager.isDatabaseReady ? "#FFF7FA" : "#FFF1F0"
                border.color: DBManager.isDatabaseReady ? "#FFE4EC" : "#FFA39E"
                border.width: 1

                RowLayout {
                    id: dbModeRow
                    anchors.centerIn: parent
                    spacing: 6
                    Rectangle {
                        Layout.preferredWidth: 8
                        Layout.preferredHeight: 8
                        radius: 4
                        color: DBManager.isDatabaseReady ? "#2ECC71" : "#FF4D4F"
                    }
                    Text {
                        text: "CSDL: " + DBManager.databaseMode
                        font.pixelSize: 12
                        color: DBManager.isDatabaseReady ? "#666666" : "#CF1322"
                    }
                }
            }
        }
    }
}
