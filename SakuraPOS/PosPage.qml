import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import SakuraPOS.Backend 1.0

Item {
    id: root
    signal logout()

    property var categoryModel
    property var productModel
    property var cartModel

    // Bảng màu Sakura Pastel chuẩn Kawaii (không viền xám thô cứng)
    readonly property color bgMain: "#FFF0F5"
    readonly property color surface: "#FFFFFF"
    readonly property color primary: "#FF8EAF"
    readonly property color primaryHover: "#F5749B"
    readonly property color primarySoft: "#FFE4EC"
    readonly property color inputBg: "#FFF7FA"
    readonly property color textMain: "#3D3439"
    readonly property color textSub: "#8A7C84"
    readonly property color dangerColor: "#FF4D4F"
    readonly property color dangerSoft: "#FFF1F0"
    readonly property color successColor: "#2ECC71"
    readonly property color successSoft: "#F0FFF4"

    // Bàn / hình thức phục vụ
    readonly property var tableOptions: [
        "Tại quầy", "Mang đi",
        "Bàn 01", "Bàn 02", "Bàn 03", "Bàn 04",
        "Bàn 05", "Bàn 06", "Bàn 07", "Bàn 08",
        "Bàn 09", "Bàn 10", "Bàn 11", "Bàn 12"
    ]
    property string selectedTable: "Tại quầy"

    // Ghi chú / topping cho dòng giỏ hàng đang chọn
    property int editingNoteRow: -1
    property string editingNoteProductName: ""
    readonly property var quickNoteTags: [
        "Ít đường", "50% đường", "Không đường",
        "Ít đá", "Không đá", "Đá riêng",
        "Thêm trân châu", "Thêm thạch", "Size L"
    ]

    // Dữ liệu hộp thoại thanh toán & hóa đơn tóm tắt
    property double checkoutDiscountPercent: 0
    property double checkoutSubtotal: cartModel ? cartModel.totalAmount : 0
    property double checkoutDiscountAmount: Math.round(checkoutSubtotal * checkoutDiscountPercent / 100.0)
    property double checkoutFinalTotal: Math.max(0, checkoutSubtotal - checkoutDiscountAmount)
    property double checkoutCashGiven: 0
    property bool checkoutCashEntered: false
    property double checkoutChange: checkoutCashEntered ? (checkoutCashGiven - checkoutFinalTotal) : 0

    // Snapshot hóa đơn vừa thanh toán thành công
    property int receiptOrderId: -1
    property string receiptTable: ""
    property string receiptCashier: ""
    property string receiptTime: ""
    property var receiptItems: []
    property double receiptSubtotal: 0
    property double receiptDiscountPercent: 0
    property double receiptFinalTotal: 0
    property double receiptCashGiven: 0
    property double receiptChange: 0

    // Toast thông báo nhẹ
    property string toastMessage: ""
    property bool toastIsError: false

    function showToast(message, isError) {
        toastMessage = message
        toastIsError = !!isError
        toastBanner.visible = true
        toastTimer.restart()
    }

    function formatVnd(amount) {
        var rounded = Math.round(Number(amount || 0))
        return rounded.toString().replace(/\B(?=(\d{3})+(?!\d))/g, ".") + " đ"
    }

    function formatShortPrice(amount) {
        var val = Number(amount || 0)
        if (val >= 1000) {
            var k = val / 1000.0
            var formatted = (Math.abs(k - Math.round(k)) < 0.001) ? Math.round(k).toString() : k.toFixed(1)
            return formatted + "K"
        }
        return Math.round(val) + "đ"
    }

    function buildReceiptText() {
        var lines = []
        lines.push("========================================")
        lines.push("            SAKURAPOS F&B")
        lines.push("         HOA DON THANH TOAN")
        lines.push("========================================")
        lines.push("Ma hoa don : #" + receiptOrderId)
        lines.push("Thoi gian  : " + receiptTime)
        lines.push("Thu ngan   : " + receiptCashier)
        lines.push("Ban/Phuc vu: " + receiptTable)
        lines.push("----------------------------------------")
        for (var i = 0; i < receiptItems.length; ++i) {
            var it = receiptItems[i]
            lines.push((i + 1) + ". " + it.name + " x" + it.quantity + " = " + formatVnd(it.itemTotal))
            if (it.notes && it.notes !== "") {
                lines.push("   Ghi chu: " + it.notes)
            }
        }
        lines.push("----------------------------------------")
        lines.push("Tam tinh   : " + formatVnd(receiptSubtotal))
        if (receiptDiscountPercent > 0) {
            lines.push("Giam gia   : " + receiptDiscountPercent + "% (-" + formatVnd(receiptSubtotal - receiptFinalTotal) + ")")
        }
        lines.push("TONG CONG  : " + formatVnd(receiptFinalTotal))
        if (receiptCashGiven > 0) {
            lines.push("Khach dua  : " + formatVnd(receiptCashGiven))
            lines.push("Tien thoi  : " + formatVnd(receiptChange))
        }
        lines.push("========================================")
        lines.push("   Cam on quy khach va hen gap lai!")
        return lines.join("\n") + "\n"
    }

    Timer {
        id: toastTimer
        interval: 3000
        onTriggered: toastBanner.visible = false
    }

    FileDialog {
        id: saveReceiptDialog
        title: "Lưu hóa đơn (.txt)"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "txt"
        nameFilters: ["Tệp văn bản (*.txt)", "Tất cả tệp (*)"]
        onAccepted: {
            if (DBManager.saveTextFile(selectedFile.toString(), root.buildReceiptText())) {
                root.showToast("Đã lưu hóa đơn #" + root.receiptOrderId + " thành công!", false)
            } else {
                root.showToast(DBManager.lastError, true)
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: root.bgMain

        RowLayout {
            anchors.fill: parent
            anchors.margins: 16
            spacing: 16

            // =================================================================
            // CỘT 1: HỒ SƠ THU NGÂN & DANH MỤC (Card bo góc 16px, không viền xám)
            // =================================================================
            Rectangle {
                Layout.preferredWidth: 230
                Layout.fillHeight: true
                radius: 18
                color: root.surface

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 12

                    // Hồ sơ thu ngân trực ca
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 74
                        radius: 14
                        color: root.inputBg

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 10

                            Rectangle {
                                Layout.preferredWidth: 44
                                Layout.preferredHeight: 44
                                radius: 22
                                color: root.primarySoft
                                Text { anchors.centerIn: parent; text: "🌸"; font.pixelSize: 22 }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2
                                Text {
                                    text: DBManager.currentUserName !== "" ? DBManager.currentUserName : "Thu ngân"
                                    font.bold: true
                                    font.pixelSize: 14
                                    color: root.textMain
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                                Text {
                                    text: "Thu ngân trực ca"
                                    color: root.primary
                                    font.bold: true
                                    font.pixelSize: 11
                                }
                                Text {
                                    text: DBManager.databaseMode
                                    color: root.textSub
                                    font.pixelSize: 10
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                            }
                        }
                    }

                    Text {
                        text: "DANH MỤC MÓN"
                        font.bold: true
                        font.pixelSize: 12
                        color: root.textSub
                        Layout.leftMargin: 6
                    }

                    ListView {
                        id: catList
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        model: root.categoryModel
                        clip: true
                        spacing: 6

                        delegate: Rectangle {
                            width: ListView.view.width
                            height: 48
                            radius: 12
                            color: catList.currentIndex === index ? root.bgMain : (catMouse.containsMouse ? root.inputBg : "transparent")

                            Behavior on color { ColorAnimation { duration: 120 } }

                            Rectangle {
                                width: 4
                                height: parent.height - 16
                                radius: 2
                                anchors.verticalCenter: parent.verticalCenter
                                anchors.left: parent.left
                                anchors.leftMargin: 4
                                color: root.primary
                                visible: catList.currentIndex === index
                            }

                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                anchors.left: parent.left
                                anchors.leftMargin: 18
                                anchors.right: parent.right
                                anchors.rightMargin: 10
                                text: categoryName
                                font.pixelSize: 14
                                font.bold: catList.currentIndex === index
                                color: catList.currentIndex === index ? root.primary : root.textMain
                                elide: Text.ElideRight
                            }

                            MouseArea {
                                id: catMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    catList.currentIndex = index
                                    if (root.productModel) {
                                        root.productModel.loadProducts(categoryId)
                                    }
                                }
                            }
                        }
                    }

                    Button {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 46
                        text: "⬅ ĐĂNG XUẤT"
                        background: Rectangle {
                            color: parent.hovered ? "#E03B3E" : root.dangerColor
                            radius: 12
                        }
                        contentItem: Text {
                            text: parent.text
                            color: "white"
                            font.bold: true
                            font.pixelSize: 14
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: root.logout()
                    }
                }
            }

            // =================================================================
            // CỘT 2: THANH TÌM KIẾM, CHỌN BÀN & LƯỚI MÓN ĂN
            // =================================================================
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 12

                // Thanh công cụ trên cùng
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 62
                    radius: 16
                    color: root.surface

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 14
                        anchors.rightMargin: 14
                        spacing: 10

                        TextField {
                            id: txtPosSearch
                            Layout.fillWidth: true
                            Layout.preferredHeight: 40
                            placeholderText: "🔍 Tìm nhanh trà sữa, cà phê, bánh ngọt..."
                            font.pixelSize: 14
                            color: root.textMain
                            leftPadding: 14
                            rightPadding: 34
                            background: Rectangle {
                                radius: 12
                                color: root.inputBg
                                border.color: txtPosSearch.activeFocus ? root.primary : root.primarySoft
                                border.width: txtPosSearch.activeFocus ? 2 : 1
                            }
                            onTextChanged: {
                                if (root.productModel) {
                                    root.productModel.setSearchQuery(text)
                                }
                            }

                            Button {
                                anchors.right: parent.right
                                anchors.rightMargin: 4
                                anchors.verticalCenter: parent.verticalCenter
                                width: 28; height: 28
                                visible: txtPosSearch.text.length > 0
                                text: "✕"
                                background: Rectangle { color: "transparent" }
                                contentItem: Text { text: "✕"; color: root.textSub; font.pixelSize: 12; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                onClicked: txtPosSearch.text = ""
                            }
                        }

                        RowLayout {
                            spacing: 6
                            Text { text: "🪑"; font.pixelSize: 16 }
                            ComboBox {
                                id: cbTable
                                Layout.preferredWidth: 135
                                Layout.preferredHeight: 40
                                model: root.tableOptions
                                font.pixelSize: 13
                                background: Rectangle {
                                    radius: 12
                                    color: root.inputBg
                                    border.color: root.primarySoft
                                    border.width: 1
                                }
                                onCurrentTextChanged: root.selectedTable = currentText
                            }
                        }

                        Button {
                            Layout.preferredWidth: 40
                            Layout.preferredHeight: 40
                            text: "↻"
                            ToolTip.visible: hovered
                            ToolTip.text: "Đồng bộ lại thực đơn từ CSDL"
                            background: Rectangle {
                                color: parent.hovered ? root.primarySoft : root.inputBg
                                radius: 12
                            }
                            contentItem: Text {
                                text: parent.text
                                color: root.primary
                                font.bold: true
                                font.pixelSize: 18
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            onClicked: {
                                if (root.categoryModel) root.categoryModel.loadCategories()
                                if (root.productModel) root.productModel.refresh()
                                root.showToast("Đã đồng bộ thực đơn mới nhất!", false)
                            }
                        }
                    }
                }

                // Toast thông báo nhỏ
                Rectangle {
                    id: toastBanner
                    Layout.fillWidth: true
                    Layout.preferredHeight: visible ? 38 : 0
                    visible: false
                    radius: 12
                    color: root.toastIsError ? root.dangerSoft : root.successSoft

                    Text {
                        anchors.centerIn: parent
                        text: (root.toastIsError ? "⚠ " : "✅ ") + root.toastMessage
                        color: root.toastIsError ? root.dangerColor : "#1E8449"
                        font.bold: true
                        font.pixelSize: 13
                    }
                }

                // Lưới thẻ món ăn
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 18
                    color: root.surface

                    GridView {
                        id: prodGrid
                        anchors.fill: parent
                        anchors.margins: 12
                        model: root.productModel
                        cellWidth: Math.max(175, Math.floor(width / Math.max(1, Math.floor(width / 185))))
                        cellHeight: 230
                        clip: true

                        delegate: Item {
                            width: prodGrid.cellWidth
                            height: prodGrid.cellHeight

                            // Lớp đổ bóng mềm Sakura
                            Rectangle {
                                anchors.fill: cardRect
                                anchors.topMargin: 4
                                anchors.leftMargin: 2
                                anchors.rightMargin: -2
                                anchors.bottomMargin: -4
                                radius: 16
                                color: cardMouse.containsMouse && isAvailable ? "#30FF8EAF" : "#18D4A5B5"
                            }

                            Rectangle {
                                id: cardRect
                                anchors.fill: parent
                                anchors.margins: 8
                                radius: 16
                                color: root.surface
                                border.color: cardMouse.containsMouse && isAvailable ? root.primary : root.primarySoft
                                border.width: cardMouse.containsMouse && isAvailable ? 2 : 1
                                opacity: isAvailable ? 1.0 : 0.58
                                scale: cardMouse.pressed && isAvailable ? 0.97 : (cardMouse.containsMouse && isAvailable ? 1.015 : 1.0)

                                Behavior on scale { NumberAnimation { duration: 100 } }

                                ColumnLayout {
                                    anchors.fill: parent
                                    spacing: 0

                                    // Khu vực ảnh món ăn thật + Fallback Pastel
                                    Rectangle {
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: 132
                                        radius: 15
                                        color: root.bgMain
                                        clip: true

                                        // Che bo góc dưới của khung ảnh để nối liền phần chữ
                                        Rectangle {
                                            width: parent.width
                                            height: 14
                                            color: parent.color
                                            anchors.bottom: parent.bottom
                                            visible: cardImg.status !== Image.Ready
                                        }

                                        Image {
                                            id: cardImg
                                            anchors.fill: parent
                                            source: imageUrl
                                            fillMode: Image.PreserveAspectCrop
                                            asynchronous: true
                                            visible: status === Image.Ready
                                        }

                                        Text {
                                            anchors.centerIn: parent
                                            text: "🧋"
                                            font.pixelSize: 44
                                            visible: cardImg.status !== Image.Ready
                                        }

                                        // Huy hiệu giá gọn đẹp (tự co giãn theo chữ, không bao giờ tràn)
                                        Rectangle {
                                            anchors.top: parent.top
                                            anchors.right: parent.right
                                            anchors.margins: 8
                                            height: 26
                                            width: priceBadgeTxt.implicitWidth + 16
                                            radius: 13
                                            color: "#D9FF8EAF"

                                            Text {
                                                id: priceBadgeTxt
                                                anchors.centerIn: parent
                                                text: root.formatShortPrice(price)
                                                color: "white"
                                                font.bold: true
                                                font.pixelSize: 12
                                            }
                                        }

                                        // Lớp phủ "HẾT HÀNG" nếu sản phẩm tạm ngưng bán
                                        Rectangle {
                                            anchors.fill: parent
                                            color: "#883D3439"
                                            visible: !isAvailable
                                            Rectangle {
                                                anchors.centerIn: parent
                                                width: soldOutTxt.implicitWidth + 24
                                                height: 28
                                                radius: 14
                                                color: root.dangerColor
                                                Text {
                                                    id: soldOutTxt
                                                    anchors.centerIn: parent
                                                    text: "HẾT HÀNG"
                                                    color: "white"
                                                    font.bold: true
                                                    font.pixelSize: 12
                                                }
                                            }
                                        }
                                    }

                                    // Tên món & giá chi tiết trên nền trắng tinh
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        Layout.fillHeight: true
                                        Layout.margins: 10
                                        spacing: 4

                                        Text {
                                            Layout.fillWidth: true
                                            text: productName
                                            color: root.textMain
                                            font.bold: true
                                            font.pixelSize: 14
                                            wrapMode: Text.WordWrap
                                            maximumLineCount: 2
                                            elide: Text.ElideRight
                                            horizontalAlignment: Text.AlignHCenter
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            text: root.formatVnd(price)
                                            color: root.primary
                                            font.bold: true
                                            font.pixelSize: 13
                                            horizontalAlignment: Text.AlignHCenter
                                        }
                                    }
                                }

                                MouseArea {
                                    id: cardMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: isAvailable ? Qt.PointingHandCursor : Qt.ForbiddenCursor
                                    onClicked: {
                                        if (!isAvailable) {
                                            root.showToast("Món \"" + productName + "\" hiện đang hết hàng!", true)
                                            return
                                        }
                                        if (root.cartModel) {
                                            root.cartModel.addToCart(productId, productName, price)
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // Trạng thái trống khi không có món phù hợp
                    ColumnLayout {
                        anchors.centerIn: parent
                        spacing: 8
                        visible: prodGrid.count === 0
                        Text { text: "🌸"; font.pixelSize: 40; Layout.alignment: Qt.AlignHCenter }
                        Text {
                            text: txtPosSearch.text.trim() !== ""
                                  ? "Không tìm thấy món phù hợp với \"" + txtPosSearch.text.trim() + "\""
                                  : "Danh mục này hiện chưa có món nào"
                            color: root.textSub
                            font.pixelSize: 14
                            Layout.alignment: Qt.AlignHCenter
                        }
                    }
                }
            }

            // =================================================================
            // CỘT 3: GIỎ HÀNG REAL-TIME & THANH TOÁN
            // =================================================================
            Rectangle {
                Layout.preferredWidth: 400
                Layout.fillHeight: true
                radius: 18
                color: root.surface

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0

                    // Tiêu đề giỏ hàng (reactive real-time với cartModel.totalQuantity)
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 62
                        radius: 18
                        color: root.inputBg

                        Rectangle {
                            width: parent.width
                            height: 16
                            color: parent.color
                            anchors.bottom: parent.bottom
                        }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 16
                            anchors.rightMargin: 12
                            spacing: 8

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 1
                                Text {
                                    text: "🛒 Giỏ hàng (" + (root.cartModel ? root.cartModel.totalQuantity : 0) + " món)"
                                    font.pixelSize: 16
                                    font.bold: true
                                    color: root.textMain
                                }
                                Text {
                                    text: "Phục vụ: " + root.selectedTable
                                    font.pixelSize: 12
                                    color: root.primary
                                    font.bold: true
                                }
                            }

                            Button {
                                text: "🗑 Xóa hết"
                                visible: root.cartModel && root.cartModel.itemCount > 0
                                Layout.preferredHeight: 32
                                Layout.preferredWidth: 88
                                background: Rectangle {
                                    color: parent.hovered ? "#FFD6D6" : root.dangerSoft
                                    radius: 10
                                }
                                contentItem: Text {
                                    text: parent.text
                                    color: root.dangerColor
                                    font.bold: true
                                    font.pixelSize: 12
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                                onClicked: confirmClearCartDialog.open()
                            }
                        }
                    }

                    // Danh sách món trong giỏ
                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true

                        ListView {
                            id: cartListView
                            anchors.fill: parent
                            anchors.margins: 12
                            model: root.cartModel
                            clip: true
                            spacing: 10

                            delegate: Rectangle {
                                width: ListView.view.width
                                height: cartItemCol.implicitHeight + 20
                                radius: 14
                                color: root.inputBg

                                ColumnLayout {
                                    id: cartItemCol
                                    anchors.fill: parent
                                    anchors.margins: 10
                                    spacing: 6

                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: 8

                                        ColumnLayout {
                                            Layout.fillWidth: true
                                            spacing: 2
                                            Text {
                                                text: cartProductName
                                                font.pixelSize: 14
                                                font.bold: true
                                                color: root.textMain
                                                elide: Text.ElideRight
                                                Layout.fillWidth: true
                                            }
                                            Text {
                                                text: root.formatVnd(cartPrice)
                                                font.pixelSize: 12
                                                color: root.textSub
                                            }
                                        }

                                        // Nút ghi chú/topping
                                        Button {
                                            text: notes !== "" ? "✎ Ghi chú" : "+ Ghi chú"
                                            Layout.preferredHeight: 28
                                            Layout.preferredWidth: 74
                                            background: Rectangle {
                                                color: notes !== "" ? root.primarySoft : root.surface
                                                radius: 8
                                            }
                                            contentItem: Text {
                                                text: parent.text
                                                color: root.primary
                                                font.bold: true
                                                font.pixelSize: 11
                                                horizontalAlignment: Text.AlignHCenter
                                                verticalAlignment: Text.AlignVCenter
                                            }
                                            onClicked: {
                                                root.editingNoteRow = index
                                                root.editingNoteProductName = cartProductName
                                                txtItemNote.text = notes
                                                noteDialog.open()
                                            }
                                        }
                                    }

                                    // Dòng hiển thị ghi chú topping/đá/đường nếu có
                                    Text {
                                        visible: notes !== ""
                                        text: "📝 " + notes
                                        font.pixelSize: 12
                                        font.italic: true
                                        color: root.primaryHover
                                        wrapMode: Text.WordWrap
                                        Layout.fillWidth: true
                                    }

                                    // Hàng tăng/giảm số lượng & thành tiền dòng (không bị cắt số tiền lớn)
                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: 8

                                        RowLayout {
                                            spacing: 6
                                            Button {
                                                text: "−"
                                                Layout.preferredWidth: 30
                                                Layout.preferredHeight: 30
                                                background: Rectangle {
                                                    color: parent.hovered ? root.primarySoft : root.surface
                                                    radius: 8
                                                }
                                                contentItem: Text { text: parent.text; color: root.textMain; font.bold: true; font.pixelSize: 15; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                                onClicked: root.cartModel.updateQuantity(index, -1)
                                            }
                                            Text {
                                                text: quantity
                                                font.pixelSize: 15
                                                font.bold: true
                                                color: root.textMain
                                                Layout.minimumWidth: 22
                                                horizontalAlignment: Text.AlignHCenter
                                            }
                                            Button {
                                                text: "+"
                                                Layout.preferredWidth: 30
                                                Layout.preferredHeight: 30
                                                background: Rectangle {
                                                    color: parent.hovered ? root.primaryHover : root.primary
                                                    radius: 8
                                                }
                                                contentItem: Text { text: parent.text; color: "white"; font.bold: true; font.pixelSize: 15; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                                onClicked: root.cartModel.updateQuantity(index, 1)
                                            }
                                        }

                                        Item { Layout.fillWidth: true }

                                        Text {
                                            text: root.formatVnd(itemTotal)
                                            font.pixelSize: 15
                                            font.bold: true
                                            color: root.textMain
                                            horizontalAlignment: Text.AlignRight
                                        }
                                    }
                                }
                            }
                        }

                        // Giỏ hàng trống
                        ColumnLayout {
                            anchors.centerIn: parent
                            spacing: 8
                            visible: !root.cartModel || root.cartModel.itemCount === 0
                            Text { text: "🛍️"; font.pixelSize: 38; Layout.alignment: Qt.AlignHCenter }
                            Text {
                                text: "Chưa có món nào trong giỏ"
                                color: root.textSub
                                font.bold: true
                                font.pixelSize: 14
                                Layout.alignment: Qt.AlignHCenter
                            }
                            Text {
                                text: "Chạm vào thẻ món ăn bên trái để thêm"
                                color: root.textSub
                                font.pixelSize: 12
                                Layout.alignment: Qt.AlignHCenter
                            }
                        }
                    }

                    // Khu vực tổng cộng & nút Thanh toán
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 132
                        radius: 18
                        color: root.inputBg

                        Rectangle {
                            width: parent.width
                            height: 16
                            color: parent.color
                            anchors.top: parent.top
                        }

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 16
                            spacing: 12

                            RowLayout {
                                Layout.fillWidth: true
                                Text {
                                    text: "Tổng cộng:"
                                    font.pixelSize: 16
                                    font.bold: true
                                    color: root.textMain
                                    Layout.fillWidth: true
                                }
                                Text {
                                    text: root.formatVnd(root.cartModel ? root.cartModel.totalAmount : 0)
                                    font.pixelSize: 22
                                    font.bold: true
                                    color: root.primary
                                }
                            }

                            Button {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 52
                                enabled: root.cartModel && root.cartModel.totalAmount > 0
                                background: Rectangle {
                                    color: parent.enabled ? (parent.hovered ? root.primaryHover : root.primary) : "#E6DCE0"
                                    radius: 14
                                }
                                contentItem: Text {
                                    text: "THANH TOÁN"
                                    color: "white"
                                    font.pixelSize: 18
                                    font.bold: true
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                                onClicked: {
                                    root.checkoutDiscountPercent = 0
                                    txtDiscountPct.text = "0"
                                    txtCashGiven.text = ""
                                    root.checkoutCashGiven = 0
                                    root.checkoutCashEntered = false
                                    lblCheckoutErr.visible = false
                                    checkoutDialog.open()
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // =========================================================================
    // HỘP THOẠI XÁC NHẬN XÓA HẾT GIỎ HÀNG
    // =========================================================================
    Dialog {
        id: confirmClearCartDialog
        title: "Xóa toàn bộ giỏ hàng"
        modal: true
        anchors.centerIn: parent
        width: 360
        standardButtons: Dialog.Yes | Dialog.Cancel

        Text {
            width: parent.width
            text: "Bạn có chắc muốn xóa tất cả món đang chọn khỏi giỏ hàng?"
            wrapMode: Text.WordWrap
            color: root.textMain
            font.pixelSize: 14
        }

        onAccepted: {
            if (root.cartModel) root.cartModel.clearCart()
        }
    }

    // =========================================================================
    // HỘP THOẠI GHI CHÚ / TOPPING CHO MÓN ĂN
    // =========================================================================
    Dialog {
        id: noteDialog
        title: "Ghi chú / Topping — " + root.editingNoteProductName
        modal: true
        anchors.centerIn: parent
        width: 440
        standardButtons: Dialog.Save | Dialog.Cancel

        ColumnLayout {
            width: parent.width
            spacing: 12

            Text {
                text: "Chọn nhanh yêu cầu phổ biến:"
                font.bold: true
                font.pixelSize: 13
                color: root.textSub
            }

            Flow {
                Layout.fillWidth: true
                spacing: 8

                Repeater {
                    model: root.quickNoteTags
                    delegate: Button {
                        text: modelData
                        height: 32
                        background: Rectangle {
                            color: parent.hovered ? root.primarySoft : root.inputBg
                            radius: 16
                            border.color: root.primarySoft
                            border.width: 1
                        }
                        contentItem: Text {
                            text: parent.text
                            color: root.textMain
                            font.pixelSize: 12
                            font.bold: true
                            leftPadding: 10
                            rightPadding: 10
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: {
                            var current = txtItemNote.text.trim()
                            if (current === "") {
                                txtItemNote.text = modelData
                            } else if (current.toLowerCase().indexOf(modelData.toLowerCase()) === -1) {
                                txtItemNote.text = current + ", " + modelData
                            }
                        }
                    }
                }
            }

            Text {
                text: "Hoặc nhập ghi chú tùy chỉnh:"
                font.bold: true
                font.pixelSize: 13
                color: root.textSub
            }

            TextField {
                id: txtItemNote
                Layout.fillWidth: true
                Layout.preferredHeight: 42
                placeholderText: "VD: Ít đường, không đá, thêm trân châu trắng..."
                font.pixelSize: 14
                background: Rectangle { radius: 10; color: root.inputBg; border.color: root.primarySoft; border.width: 1 }
            }
        }

        onAccepted: {
            if (root.cartModel && root.editingNoteRow >= 0) {
                root.cartModel.updateNotes(root.editingNoteRow, txtItemNote.text)
            }
        }
    }

    // =========================================================================
    // HỘP THOẠI THANH TOÁN (GIẢM GIÁ, TIỀN KHÁCH ĐƯA, TIỀN THỐI)
    // =========================================================================
    Dialog {
        id: checkoutDialog
        title: "Xác nhận Thanh toán 🌸"
        modal: true
        anchors.centerIn: parent
        width: 470
        standardButtons: Dialog.Cancel

        ColumnLayout {
            width: parent.width
            spacing: 12

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 54
                radius: 12
                color: root.inputBg
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    Text { text: "🪑 " + root.selectedTable; font.bold: true; color: root.textMain; font.pixelSize: 14; Layout.fillWidth: true }
                    Text { text: "👤 " + DBManager.currentUserName; color: root.textSub; font.pixelSize: 13 }
                }
            }

            // Giảm giá (%)
            Text { text: "Giảm giá (%):"; font.bold: true; font.pixelSize: 13; color: root.textSub }
            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                Repeater {
                    model: [0, 5, 10, 15, 20]
                    delegate: Button {
                        text: modelData + "%"
                        Layout.preferredHeight: 34
                        Layout.fillWidth: true
                        background: Rectangle {
                            color: root.checkoutDiscountPercent === modelData ? root.primary : root.inputBg
                            radius: 10
                        }
                        contentItem: Text {
                            text: parent.text
                            color: root.checkoutDiscountPercent === modelData ? "white" : root.textMain
                            font.bold: true
                            font.pixelSize: 13
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: {
                            root.checkoutDiscountPercent = modelData
                            txtDiscountPct.text = modelData.toString()
                        }
                    }
                }
                TextField {
                    id: txtDiscountPct
                    Layout.preferredWidth: 64
                    Layout.preferredHeight: 34
                    text: "0"
                    horizontalAlignment: Text.AlignHCenter
                    validator: DoubleValidator { bottom: 0; top: 100; decimals: 1; notation: DoubleValidator.StandardNotation }
                    background: Rectangle { radius: 10; color: root.inputBg; border.color: root.primarySoft; border.width: 1 }
                    onTextChanged: {
                        var v = parseFloat(text.replace(",", "."))
                        root.checkoutDiscountPercent = isNaN(v) ? 0 : Math.max(0, Math.min(100, v))
                    }
                }
            }

            // Bảng tổng kết tiền
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: summaryCol.implicitHeight + 20
                radius: 12
                color: root.inputBg

                ColumnLayout {
                    id: summaryCol
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 6

                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "Tạm tính:"; color: root.textSub; font.pixelSize: 13; Layout.fillWidth: true }
                        Text { text: root.formatVnd(root.checkoutSubtotal); color: root.textMain; font.bold: true; font.pixelSize: 14 }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        visible: root.checkoutDiscountPercent > 0
                        Text { text: "Giảm giá (" + root.checkoutDiscountPercent + "%):"; color: root.textSub; font.pixelSize: 13; Layout.fillWidth: true }
                        Text { text: "-" + root.formatVnd(root.checkoutDiscountAmount); color: root.dangerColor; font.bold: true; font.pixelSize: 14 }
                    }
                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: root.primarySoft }
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "Thành tiền phải thu:"; color: root.textMain; font.bold: true; font.pixelSize: 15; Layout.fillWidth: true }
                        Text { text: root.formatVnd(root.checkoutFinalTotal); color: root.primary; font.bold: true; font.pixelSize: 20 }
                    }
                }
            }

            // Tiền khách đưa & tiền thối lại
            Text { text: "Tiền khách đưa (để trống = đúng số tiền):"; font.bold: true; font.pixelSize: 13; color: root.textSub }
            TextField {
                id: txtCashGiven
                Layout.fillWidth: true
                Layout.preferredHeight: 44
                placeholderText: "VD: " + Math.round(root.checkoutFinalTotal)
                font.pixelSize: 15
                validator: DoubleValidator { bottom: 0; decimals: 0; notation: DoubleValidator.StandardNotation }
                background: Rectangle { radius: 10; color: root.inputBg; border.color: root.primarySoft; border.width: 1 }
                onTextChanged: {
                    var t = text.trim()
                    if (t === "") {
                        root.checkoutCashEntered = false
                        root.checkoutCashGiven = 0
                    } else {
                        var v = parseFloat(t)
                        root.checkoutCashEntered = !isNaN(v)
                        root.checkoutCashGiven = isNaN(v) ? 0 : v
                    }
                }
            }

            // Mệnh giá gợi ý nhanh
            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                Button {
                    text: "Đúng tiền"
                    Layout.fillWidth: true; Layout.preferredHeight: 32
                    background: Rectangle { color: root.primarySoft; radius: 8 }
                    contentItem: Text { text: parent.text; color: root.primary; font.bold: true; font.pixelSize: 12; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    onClicked: txtCashGiven.text = Math.round(root.checkoutFinalTotal).toString()
                }
                Repeater {
                    model: [50000, 100000, 200000, 500000]
                    delegate: Button {
                        text: (modelData / 1000) + "K"
                        Layout.fillWidth: true; Layout.preferredHeight: 32
                        background: Rectangle { color: root.inputBg; radius: 8 }
                        contentItem: Text { text: parent.text; color: root.textMain; font.bold: true; font.pixelSize: 12; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                        onClicked: txtCashGiven.text = modelData.toString()
                    }
                }
            }

            // Hiển thị tiền thối
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 42
                radius: 10
                visible: root.checkoutCashEntered
                color: root.checkoutChange >= 0 ? root.successSoft : root.dangerSoft

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    Text {
                        text: root.checkoutChange >= 0 ? "Tiền thối lại cho khách:" : "Khách đưa còn thiếu:"
                        font.bold: true
                        font.pixelSize: 13
                        color: root.checkoutChange >= 0 ? "#1E8449" : root.dangerColor
                        Layout.fillWidth: true
                    }
                    Text {
                        text: root.formatVnd(Math.abs(root.checkoutChange))
                        font.bold: true
                        font.pixelSize: 16
                        color: root.checkoutChange >= 0 ? "#1E8449" : root.dangerColor
                    }
                }
            }

            Text {
                id: lblCheckoutErr
                visible: false
                color: root.dangerColor
                font.bold: true
                font.pixelSize: 13
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }

            Button {
                Layout.fillWidth: true
                Layout.preferredHeight: 48
                text: "✓ XÁC NHẬN THANH TOÁN"
                enabled: !root.checkoutCashEntered || root.checkoutChange >= 0
                background: Rectangle {
                    color: parent.enabled ? (parent.hovered ? root.primaryHover : root.primary) : "#D9D9D9"
                    radius: 12
                }
                contentItem: Text {
                    text: parent.text
                    color: "white"
                    font.bold: true
                    font.pixelSize: 15
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: {
                    if (!root.cartModel) return
                    var snapshot = root.cartModel.snapshotItems()
                    var subtotalSnap = root.checkoutSubtotal
                    var discountSnap = root.checkoutDiscountPercent
                    var finalSnap = root.checkoutFinalTotal
                    var cashSnap = root.checkoutCashEntered ? root.checkoutCashGiven : finalSnap
                    var changeSnap = Math.max(0, cashSnap - finalSnap)

                    var ok = root.cartModel.checkout(DBManager.currentUserId, root.selectedTable, discountSnap)
                    if (ok) {
                        root.receiptOrderId = root.cartModel.lastOrderId
                        root.receiptTable = root.selectedTable
                        root.receiptCashier = DBManager.currentUserName
                        root.receiptTime = new Date().toLocaleString()
                        root.receiptItems = snapshot
                        root.receiptSubtotal = subtotalSnap
                        root.receiptDiscountPercent = discountSnap
                        root.receiptFinalTotal = finalSnap
                        root.receiptCashGiven = cashSnap
                        root.receiptChange = changeSnap

                        checkoutDialog.close()
                        receiptDialog.open()
                        root.showToast("Thanh toán thành công hóa đơn #" + root.receiptOrderId + "!", false)
                    } else {
                        lblCheckoutErr.text = "❌ " + (root.cartModel.lastError !== "" ? root.cartModel.lastError : "Thanh toán thất bại!")
                        lblCheckoutErr.visible = true
                    }
                }
            }
        }
    }

    // =========================================================================
    // HỘP THOẠI HÓA ĐƠN TÓM TẮT SAU THANH TOÁN (RECEIPT PREVIEW)
    // =========================================================================
    Dialog {
        id: receiptDialog
        title: "Hóa Đơn Thanh Toán #" + root.receiptOrderId
        modal: true
        anchors.centerIn: parent
        width: 430

        ColumnLayout {
            width: parent.width
            spacing: 10

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text { text: "🌸 SAKURAPOS"; font.bold: true; font.pixelSize: 20; color: root.primary; Layout.alignment: Qt.AlignHCenter }
                Text { text: "Hóa đơn #" + root.receiptOrderId + " • " + root.receiptTable; font.bold: true; color: root.textMain; font.pixelSize: 13; Layout.alignment: Qt.AlignHCenter }
                Text { text: "Thu ngân: " + root.receiptCashier + " | " + root.receiptTime; color: root.textSub; font.pixelSize: 11; Layout.alignment: Qt.AlignHCenter }
            }

            Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: root.primarySoft }

            ListView {
                Layout.fillWidth: true
                Layout.preferredHeight: Math.min(200, Math.max(60, contentHeight))
                clip: true
                model: root.receiptItems
                spacing: 6

                delegate: ColumnLayout {
                    width: ListView.view.width
                    spacing: 2
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: modelData.name + " ×" + modelData.quantity; font.bold: true; font.pixelSize: 13; color: root.textMain; Layout.fillWidth: true; elide: Text.ElideRight }
                        Text { text: root.formatVnd(modelData.itemTotal); font.bold: true; font.pixelSize: 13; color: root.textMain }
                    }
                    Text {
                        visible: modelData.notes && modelData.notes !== ""
                        text: "  ↳ " + modelData.notes
                        font.pixelSize: 11
                        font.italic: true
                        color: root.textSub
                    }
                }
            }

            Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: root.primarySoft }

            RowLayout {
                Layout.fillWidth: true
                Text { text: "Tổng thanh toán:"; font.bold: true; font.pixelSize: 15; color: root.textMain; Layout.fillWidth: true }
                Text { text: root.formatVnd(root.receiptFinalTotal); font.bold: true; font.pixelSize: 18; color: root.primary }
            }
            RowLayout {
                Layout.fillWidth: true
                Text { text: "Khách đưa / Tiền thối:"; color: root.textSub; font.pixelSize: 12; Layout.fillWidth: true }
                Text { text: root.formatVnd(root.receiptCashGiven) + " / " + root.formatVnd(root.receiptChange); color: "#1E8449"; font.bold: true; font.pixelSize: 13 }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 8
                spacing: 10
                Button {
                    text: "💾 Lưu hóa đơn (.txt)"
                    Layout.fillWidth: true
                    Layout.preferredHeight: 42
                    background: Rectangle { color: root.inputBg; radius: 10; border.color: root.primarySoft; border.width: 1 }
                    contentItem: Text { text: parent.text; color: root.textMain; font.bold: true; font.pixelSize: 13; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    onClicked: saveReceiptDialog.open()
                }
                Button {
                    text: "Đóng & Đơn mới"
                    Layout.fillWidth: true
                    Layout.preferredHeight: 42
                    background: Rectangle { color: root.primary; radius: 10 }
                    contentItem: Text { text: parent.text; color: "white"; font.bold: true; font.pixelSize: 13; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    onClicked: receiptDialog.close()
                }
            }
        }
    }
}
