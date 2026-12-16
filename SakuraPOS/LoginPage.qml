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
            txtPassword.text = ""
            root.loginSuccess(result.userId, result.fullName, result.role)
        } else {
            lblError.text = result.error ? result.error : "Sai tài khoản hoặc mật khẩu!"
            lblError.visible = true
            txtPassword.text = ""
            txtPassword.forceActiveFocus()
        }
    }

    // Nền hồng pastel Kawaii Sakura với họa tiết hoa anh đào dịu nhẹ
    Rectangle {
        anchors.fill: parent
        color: "#FFF0F5"

        // Họa tiết pastel nền mềm mại
        Rectangle {
            width: 340; height: 340; radius: 170
            x: -90; y: -90
            color: "#33FF8EAF"
        }
        Rectangle {
            width: 420; height: 420; radius: 210
            anchors.right: parent.right; anchors.bottom: parent.bottom
            anchors.rightMargin: -130; anchors.bottomMargin: -130
            color: "#29FF8EAF"
        }

        // Thẻ đăng nhập trắng tinh bo góc 20px kèm đổ bóng chìm Sakura
        SakuraCard {
            anchors.centerIn: parent
            width: 450
            height: loginContent.implicitHeight + 68
            radius: 20

            ColumnLayout {
                id: loginContent
                anchors.fill: parent
                anchors.margins: 34
                spacing: 18

                // Logo & Tiêu đề
                ColumnLayout {
                    Layout.alignment: Qt.AlignHCenter
                    spacing: 4
                    RowLayout {
                        Layout.alignment: Qt.AlignHCenter
                        spacing: 8
                        Text { text: "🌸"; font.pixelSize: 42 }
                        Text { text: "SakuraPOS"; font.pixelSize: 40; font.bold: true; color: "#FF8EAF" }
                    }
                    Text {
                        text: "Hệ thống quản lý bán hàng F&B"
                        font.pixelSize: 15
                        color: "#8A7C84"
                        Layout.alignment: Qt.AlignHCenter
                    }
                }

                Item { Layout.preferredHeight: 6 }

                TextField {
                    id: txtUsername
                    Layout.fillWidth: true
                    Layout.preferredHeight: 52
                    placeholderText: "Tên đăng nhập"
                    font.pixelSize: 16
                    color: "#3D3439"
                    leftPadding: 18
                    background: Rectangle {
                        radius: 14
                        border.color: txtUsername.activeFocus ? "#FF8EAF" : "#FFE4EC"
                        border.width: txtUsername.activeFocus ? 2 : 1
                        color: "#FFF7FA"
                    }
                    onAccepted: txtPassword.forceActiveFocus()
                }

                TextField {
                    id: txtPassword
                    Layout.fillWidth: true
                    Layout.preferredHeight: 52
                    placeholderText: "Mật khẩu"
                    echoMode: TextInput.Password
                    font.pixelSize: 16
                    color: "#3D3439"
                    leftPadding: 18
                    background: Rectangle {
                        radius: 14
                        border.color: txtPassword.activeFocus ? "#FF8EAF" : "#FFE4EC"
                        border.width: txtPassword.activeFocus ? 2 : 1
                        color: "#FFF7FA"
                    }
                    onAccepted: root.attemptLogin()
                }

                Text {
                    id: lblError
                    color: "#FF4D4F"
                    text: ""
                    visible: false
                    font.pixelSize: 13
                    font.bold: true
                    wrapMode: Text.WordWrap
                    horizontalAlignment: Text.AlignHCenter
                    Layout.fillWidth: true
                }

                SakuraButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 52
                    Layout.topMargin: 4
                    text: "ĐĂNG NHẬP"
                    textSize: 16
                    buttonRadius: 14
                    variant: "primary"
                    enabled: DBManager.isDatabaseReady
                    onClicked: root.attemptLogin()
                }

                // Hiển thị trạng thái chế độ CSDL Dual-Mode (Supabase / SQLite)
                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 4
                    Layout.preferredHeight: 30
                    Layout.preferredWidth: dbModeRow.implicitWidth + 24
                    radius: 15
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
                            color: DBManager.isDatabaseReady ? "#6E6168" : "#CF1322"
                        }
                    }
                }
            }
        }
    }
}
