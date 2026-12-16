import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import SakuraPOS.Backend 1.0
import SakuraPOS.Models 1.0

Item {
    id: root
    signal backToHome()

    property var categoryModel
    property var productModel

    // Bảng màu Sakura Pastel chuẩn Kawaii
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

    // Model danh mục riêng cho Admin (KHÔNG chứa mục ảo "Tất cả" -1)
    CategoryModel {
        id: adminCategoryModel
        includeAllOption: false
    }

    // Dữ liệu danh sách nhân viên & báo cáo thống kê
    property var staffList: []
    property string reportPeriod: "today"
    property var revenueSummary: ({
        "totalRevenue": 0,
        "paidOrderCount": 0,
        "cancelledOrderCount": 0,
        "avgOrderValue": 0,
        "totalItemsSold": 0
    })
    property var orderHistoryList: []
    property var bestSellersList: []
    property int maxBestSellerQty: 1

    // Chi tiết hóa đơn đang xem trong Dialog
    property var selectedOrder: ({})
    property var selectedOrderDetails: []

    // Biến tạm cho các hộp thoại Sửa / Xóa
    property int pendingCategoryId: -1
    property string pendingCategoryName: ""
    property int pendingCategoryProductCount: 0

    property int pendingProductId: -1
    property int pendingProductCatId: -1
    property string pendingProductName: ""
    property double pendingProductPrice: 0
    property string pendingProductImage: ""
    property bool pendingProductAvailable: true

    property int pendingUserId: -1
    property string pendingUserName: ""
    property string pendingUserFullName: ""

    // Đích nhận đường dẫn ảnh từ FileDialog ("add" hoặc "edit")
    property string imagePickerTarget: "add"

    // Thông báo Toast trực quan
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

    function refreshCategoriesAndProducts() {
        adminCategoryModel.loadCategories()
        if (root.categoryModel) {
            root.categoryModel.loadCategories()
        }
        if (root.productModel) {
            var filterId = cbFilter.currentValue !== undefined ? cbFilter.currentValue : -1
            if (root.categoryModel && root.categoryModel.indexOfCategoryId(filterId) < 0) {
                cbFilter.currentIndex = 0
                filterId = -1
            }
            root.productModel.loadProducts(filterId)
        }
    }

    function refreshStaffList() {
        staffList = DBManager.getAllUsers()
    }

    function refreshReports() {
        revenueSummary = DBManager.getRevenueSummary(reportPeriod)
        orderHistoryList = DBManager.getOrdersByPeriod(reportPeriod)
        bestSellersList = DBManager.getBestSellers(reportPeriod, 10)
        var maxQ = 1
        for (var i = 0; i < bestSellersList.length; ++i) {
            if (bestSellersList[i].totalQuantity > maxQ) {
                maxQ = bestSellersList[i].totalQuantity
            }
        }
        maxBestSellerQty = maxQ
    }

    function periodLabel(p) {
        if (p === "today") return "Hôm nay"
        if (p === "week") return "7 ngày qua"
        if (p === "month") return "Tháng này"
        return "Tất cả"
    }

    Component.onCompleted: {
        adminCategoryModel.loadCategories()
        refreshStaffList()
        refreshReports()
    }

    Timer {
        id: toastTimer
        interval: 3500
        onTriggered: toastBanner.visible = false
    }

    // Hộp thoại chọn file ảnh từ máy tính
    FileDialog {
        id: imageFileDialog
        title: "Chọn hình ảnh món ăn"
        nameFilters: ["Tệp hình ảnh (*.png *.jpg *.jpeg *.webp *.bmp)", "Tất cả tệp (*)"]
        onAccepted: {
            var localPath = DBManager.urlToLocalPath(selectedFile.toString())
            if (root.imagePickerTarget === "edit") {
                txtEditProdImage.text = localPath
            } else {
                txtNewImage.text = localPath
            }
        }
    }

    // Hộp thoại xuất báo cáo doanh thu ra CSV (Excel)
    FileDialog {
        id: exportCsvDialog
        title: "Xuất báo cáo doanh thu Excel (.csv)"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "csv"
        nameFilters: ["Tệp CSV Excel (*.csv)", "Tất cả tệp (*)"]
        onAccepted: {
            if (DBManager.exportRevenueCsv(selectedFile.toString(), root.reportPeriod)) {
                root.showToast("Đã xuất báo cáo doanh thu (.csv) thành công!", false)
            } else {
                root.showToast(DBManager.lastError !== "" ? DBManager.lastError : "Lỗi xuất tệp CSV!", true)
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: root.bgMain

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 24
            spacing: 16

            // === THANH TIÊU ĐỀ ===
            SakuraCard {
                Layout.fillWidth: true
                Layout.preferredHeight: 68
                radius: 18

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 18
                    anchors.rightMargin: 18
                    spacing: 12

                    Button {
                        text: "⬅ Đăng xuất"
                        font.bold: true
                        font.pixelSize: 14
                        Layout.preferredHeight: 40
                        Layout.preferredWidth: 125
                        background: Rectangle {
                            color: parent.hovered ? root.primarySoft : root.inputBg
                            radius: 12
                        }
                        contentItem: Text {
                            text: parent.text
                            color: root.primary
                            font: parent.font
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: root.backToHome()
                    }

                    RowLayout {
                        spacing: 8
                        Text { text: "🌸"; font.pixelSize: 24 }
                        ColumnLayout {
                            spacing: 1
                            Text {
                                text: "QUẢN TRỊ HỆ THỐNG SAKURAPOS"
                                font.pixelSize: 20
                                font.bold: true
                                color: root.primary
                            }
                            Text {
                                text: "Xin chào, " + DBManager.currentUserName + " • " + DBManager.databaseMode
                                font.pixelSize: 12
                                color: root.textSub
                            }
                        }
                    }

                    Item { Layout.fillWidth: true }

                    Button {
                        text: "🔒 Đổi mật khẩu"
                        font.bold: true
                        font.pixelSize: 13
                        Layout.preferredHeight: 38
                        Layout.preferredWidth: 135
                        background: Rectangle {
                            color: parent.hovered ? root.primarySoft : root.inputBg
                            radius: 12
                        }
                        contentItem: Text {
                            text: parent.text
                            color: root.textMain
                            font: parent.font
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: {
                            txtOldPass.text = ""
                            txtNewOwnPass.text = ""
                            txtConfirmOwnPass.text = ""
                            lblOwnPassError.visible = false
                            changeOwnPassDialog.open()
                        }
                    }
                }
            }

            // === THANH TAB ===
            TabBar {
                id: adminTabs
                Layout.fillWidth: true
                background: Rectangle { color: "transparent" }
                onCurrentIndexChanged: {
                    if (currentIndex === 1) {
                        root.refreshStaffList()
                    } else if (currentIndex === 2) {
                        root.refreshReports()
                    }
                }

                TabButton {
                    id: tabMenu
                    text: "🍰 QUẢN LÝ THỰC ĐƠN"
                    font.bold: true
                    font.pixelSize: 15
                    contentItem: Text {
                        text: tabMenu.text
                        font: tabMenu.font
                        color: tabMenu.checked ? root.primary : root.textSub
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        color: "transparent"
                        Rectangle {
                            width: parent.width
                            height: 3
                            radius: 2
                            color: root.primary
                            anchors.bottom: parent.bottom
                            visible: tabMenu.checked
                        }
                    }
                }

                TabButton {
                    id: tabStaff
                    text: "👥 QUẢN LÝ NHÂN SỰ"
                    font.bold: true
                    font.pixelSize: 15
                    contentItem: Text {
                        text: tabStaff.text
                        font: tabStaff.font
                        color: tabStaff.checked ? root.primary : root.textSub
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        color: "transparent"
                        Rectangle {
                            width: parent.width
                            height: 3
                            radius: 2
                            color: root.primary
                            anchors.bottom: parent.bottom
                            visible: tabStaff.checked
                        }
                    }
                }

                TabButton {
                    id: tabReports
                    text: "📊 HÓA ĐƠN & THỐNG KÊ"
                    font.bold: true
                    font.pixelSize: 15
                    contentItem: Text {
                        text: tabReports.text
                        font: tabReports.font
                        color: tabReports.checked ? root.primary : root.textSub
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        color: "transparent"
                        Rectangle {
                            width: parent.width
                            height: 3
                            radius: 2
                            color: root.primary
                            anchors.bottom: parent.bottom
                            visible: tabReports.checked
                        }
                    }
                }
            }

            // === TOAST THÔNG BÁO TRỰC QUAN ===
            Rectangle {
                id: toastBanner
                Layout.fillWidth: true
                Layout.preferredHeight: visible ? 42 : 0
                visible: false
                radius: 12
                color: root.toastIsError ? root.dangerSoft : root.successSoft
                border.color: root.toastIsError ? "#FFCCC7" : "#B7EB8F"
                border.width: 1

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 16
                    anchors.rightMargin: 12
                    Text {
                        text: (root.toastIsError ? "❌ " : "✅ ") + root.toastMessage
                        color: root.toastIsError ? root.dangerColor : "#1E8449"
                        font.bold: true
                        font.pixelSize: 13
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                    Button {
                        text: "✕"
                        Layout.preferredWidth: 28
                        Layout.preferredHeight: 28
                        background: Rectangle { color: "transparent" }
                        contentItem: Text {
                            text: parent.text
                            color: root.textSub
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: toastBanner.visible = false
                    }
                }
            }

            // === NỘI DUNG CHÍNH ===
            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: adminTabs.currentIndex

                // ----------------------------------------------------
                // TAB 1: QUẢN LÝ DANH MỤC & THỰC ĐƠN
                // ----------------------------------------------------
                RowLayout {
                    spacing: 20

                    // CỘT TRÁI: QUẢN LÝ DANH MỤC
                    SakuraCard {
                        Layout.preferredWidth: 340
                        Layout.fillHeight: true
                        radius: 18

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 20
                            spacing: 12

                            Text {
                                text: "Danh Mục Thực Đơn"
                                font.bold: true
                                font.pixelSize: 18
                                color: root.textMain
                            }

                            TextField {
                                id: txtNewCat
                                Layout.fillWidth: true
                                Layout.preferredHeight: 44
                                placeholderText: "VD: Trà sữa, Cà phê, Bánh ngọt..."
                                font.pixelSize: 14
                                color: root.textMain
                                leftPadding: 14
                                background: Rectangle {
                                    radius: 12
                                    color: root.inputBg
                                    border.color: txtNewCat.activeFocus ? root.primary : root.primarySoft
                                    border.width: txtNewCat.activeFocus ? 2 : 1
                                }
                                onAccepted: btnAddCategory.clicked()
                            }

                            Button {
                                id: btnAddCategory
                                Layout.fillWidth: true
                                Layout.preferredHeight: 44
                                text: "+ LƯU DANH MỤC"
                                background: Rectangle {
                                    color: parent.hovered ? root.primaryHover : root.primary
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
                                onClicked: {
                                    var name = txtNewCat.text.trim()
                                    if (name === "") {
                                        root.showToast("Vui lòng nhập tên danh mục!", true)
                                        return
                                    }
                                    if (DBManager.addCategory(name)) {
                                        txtNewCat.text = ""
                                        root.refreshCategoriesAndProducts()
                                        root.showToast("Đã thêm danh mục \"" + name + "\"!", false)
                                    } else {
                                        root.showToast(DBManager.lastError !== "" ? DBManager.lastError : "Không thể thêm danh mục!", true)
                                    }
                                }
                            }

                            Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: root.primarySoft }

                            RowLayout {
                                Layout.fillWidth: true
                                Text {
                                    text: "Danh sách (" + adminCategoryModel.count + "):"
                                    font.bold: true
                                    color: root.textSub
                                    font.pixelSize: 13
                                }
                            }

                            ListView {
                                id: catListView
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                model: adminCategoryModel
                                spacing: 8
                                delegate: Rectangle {
                                    width: ListView.view.width
                                    height: 48
                                    radius: 12
                                    color: root.inputBg

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 12
                                        anchors.rightMargin: 8
                                        spacing: 6

                                        Text {
                                            text: categoryName
                                            font.pixelSize: 14
                                            font.bold: true
                                            color: root.textMain
                                            elide: Text.ElideRight
                                            Layout.fillWidth: true
                                        }

                                        Button {
                                            text: "Sửa"
                                            Layout.preferredHeight: 30
                                            Layout.preferredWidth: 48
                                            background: Rectangle {
                                                color: parent.hovered ? root.primarySoft : root.surface
                                                radius: 8
                                            }
                                            contentItem: Text {
                                                text: parent.text
                                                color: root.primary
                                                font.bold: true
                                                font.pixelSize: 12
                                                horizontalAlignment: Text.AlignHCenter
                                                verticalAlignment: Text.AlignVCenter
                                            }
                                            onClicked: {
                                                root.pendingCategoryId = categoryId
                                                root.pendingCategoryName = categoryName
                                                txtEditCatName.text = categoryName
                                                editCategoryDialog.open()
                                            }
                                        }

                                        Button {
                                            text: "Xóa"
                                            Layout.preferredHeight: 30
                                            Layout.preferredWidth: 48
                                            background: Rectangle {
                                                color: parent.hovered ? "#FFD6D6" : root.dangerSoft
                                                radius: 8
                                            }
                                            contentItem: Text {
                                                text: parent.text
                                                color: root.dangerColor
                                                font.bold: true
                                                font.pixelSize: 12
                                                horizontalAlignment: Text.AlignHCenter
                                                verticalAlignment: Text.AlignVCenter
                                            }
                                            onClicked: {
                                                root.pendingCategoryId = categoryId
                                                root.pendingCategoryName = categoryName
                                                root.pendingCategoryProductCount = DBManager.getProductCountInCategory(categoryId)
                                                confirmDeleteCategoryDialog.open()
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // CỘT PHẢI: QUẢN LÝ MÓN ĂN
                    SakuraCard {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: 18

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 20
                            spacing: 12

                            Text {
                                text: "Quản Lý Món Ăn"
                                font.bold: true
                                font.pixelSize: 18
                                color: root.textMain
                            }

                            // Hàng 1 form thêm món: Danh mục + Tên món + Giá bán (số thực)
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10

                                ComboBox {
                                    id: cbCategory
                                    Layout.preferredWidth: 170
                                    Layout.preferredHeight: 44
                                    model: adminCategoryModel
                                    textRole: "categoryName"
                                    valueRole: "categoryId"
                                    displayText: count > 0 ? currentText : "Chưa có danh mục"
                                    font.pixelSize: 14
                                    background: Rectangle {
                                        radius: 12
                                        color: root.inputBg
                                        border.color: root.primarySoft
                                        border.width: 1
                                    }
                                }

                                TextField {
                                    id: txtNewProd
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 44
                                    placeholderText: "Tên món (VD: Trà sữa trân châu)..."
                                    font.pixelSize: 14
                                    color: root.textMain
                                    leftPadding: 14
                                    background: Rectangle {
                                        radius: 12
                                        color: root.inputBg
                                        border.color: txtNewProd.activeFocus ? root.primary : root.primarySoft
                                        border.width: txtNewProd.activeFocus ? 2 : 1
                                    }
                                }

                                TextField {
                                    id: txtNewPrice
                                    Layout.preferredWidth: 140
                                    Layout.preferredHeight: 44
                                    placeholderText: "Giá bán (VND)..."
                                    font.pixelSize: 14
                                    color: root.textMain
                                    leftPadding: 14
                                    validator: DoubleValidator {
                                        bottom: 0.01
                                        decimals: 2
                                        notation: DoubleValidator.StandardNotation
                                    }
                                    background: Rectangle {
                                        radius: 12
                                        color: root.inputBg
                                        border.color: txtNewPrice.activeFocus ? root.primary : root.primarySoft
                                        border.width: txtNewPrice.activeFocus ? 2 : 1
                                    }
                                }
                            }

                            // Hàng 2 form thêm món: Ảnh + Chọn file + Preview + Lưu món
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10

                                Rectangle {
                                    Layout.preferredWidth: 44
                                    Layout.preferredHeight: 44
                                    radius: 10
                                    color: root.inputBg
                                    clip: true

                                    Image {
                                        id: addPreviewImg
                                        anchors.fill: parent
                                        source: txtNewImage.text.trim() !== "" ? DBManager.toImageUrl(txtNewImage.text.trim()) : ""
                                        fillMode: Image.PreserveAspectCrop
                                        asynchronous: true
                                        visible: status === Image.Ready
                                    }
                                    Text {
                                        anchors.centerIn: parent
                                        text: "🍵"
                                        font.pixelSize: 20
                                        visible: addPreviewImg.status !== Image.Ready
                                    }
                                }

                                TextField {
                                    id: txtNewImage
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 44
                                    placeholderText: "Đường dẫn ảnh hoặc URL (tùy chọn)..."
                                    font.pixelSize: 13
                                    color: root.textMain
                                    leftPadding: 14
                                    background: Rectangle {
                                        radius: 12
                                        color: root.inputBg
                                        border.color: txtNewImage.activeFocus ? root.primary : root.primarySoft
                                        border.width: txtNewImage.activeFocus ? 2 : 1
                                    }
                                }

                                Button {
                                    Layout.preferredWidth: 110
                                    Layout.preferredHeight: 44
                                    text: "📁 Chọn ảnh"
                                    background: Rectangle {
                                        color: parent.hovered ? root.primarySoft : root.inputBg
                                        radius: 12
                                    }
                                    contentItem: Text {
                                        text: parent.text
                                        color: root.textMain
                                        font.bold: true
                                        font.pixelSize: 13
                                        horizontalAlignment: Text.AlignHCenter
                                        verticalAlignment: Text.AlignVCenter
                                    }
                                    onClicked: {
                                        root.imagePickerTarget = "add"
                                        imageFileDialog.open()
                                    }
                                }

                                Button {
                                    Layout.preferredWidth: 120
                                    Layout.preferredHeight: 44
                                    text: "+ LƯU MÓN"
                                    background: Rectangle {
                                        color: parent.hovered ? root.primaryHover : root.primary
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
                                    onClicked: {
                                        if (adminCategoryModel.count === 0 || cbCategory.currentValue === undefined || cbCategory.currentValue <= 0) {
                                            root.showToast("Vui lòng tạo và chọn danh mục hợp lệ trước khi thêm món!", true)
                                            return
                                        }
                                        var prodName = txtNewProd.text.trim()
                                        if (prodName === "") {
                                            root.showToast("Vui lòng nhập tên món ăn!", true)
                                            return
                                        }
                                        var priceVal = parseFloat(txtNewPrice.text.trim().replace(",", "."))
                                        if (isNaN(priceVal) || priceVal <= 0) {
                                            root.showToast("Giá bán phải là số lớn hơn 0!", true)
                                            return
                                        }

                                        var imgPath = txtNewImage.text.trim()
                                        if (DBManager.addProduct(cbCategory.currentValue, prodName, priceVal, imgPath)) {
                                            root.productModel.refresh()
                                            txtNewProd.text = ""
                                            txtNewPrice.text = ""
                                            txtNewImage.text = ""
                                            root.showToast("Đã thêm món \"" + prodName + "\"!", false)
                                        } else {
                                            root.showToast(DBManager.lastError !== "" ? DBManager.lastError : "Không thể thêm món ăn!", true)
                                        }
                                    }
                                }
                            }

                            Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: root.primarySoft }

                            // Thanh tìm kiếm & lọc danh mục
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10

                                Text {
                                    text: "Thực đơn (" + (root.productModel ? root.productModel.count : 0) + "):"
                                    font.bold: true
                                    color: root.textSub
                                    font.pixelSize: 14
                                }

                                TextField {
                                    id: txtAdminSearch
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 36
                                    placeholderText: "🔍 Tìm kiếm tên món..."
                                    font.pixelSize: 13
                                    color: root.textMain
                                    leftPadding: 12
                                    background: Rectangle {
                                        radius: 10
                                        color: root.inputBg
                                        border.color: txtAdminSearch.activeFocus ? root.primary : root.primarySoft
                                        border.width: 1
                                    }
                                    onTextChanged: {
                                        if (root.productModel) {
                                            root.productModel.setSearchQuery(text)
                                        }
                                    }
                                }

                                Text { text: "Lọc:"; color: root.textSub; font.pixelSize: 13 }

                                ComboBox {
                                    id: cbFilter
                                    Layout.preferredWidth: 160
                                    Layout.preferredHeight: 36
                                    model: root.categoryModel
                                    textRole: "categoryName"
                                    valueRole: "categoryId"
                                    font.pixelSize: 13
                                    background: Rectangle {
                                        radius: 10
                                        color: root.inputBg
                                        border.color: root.primarySoft
                                        border.width: 1
                                    }
                                    onActivated: {
                                        if (root.productModel && currentValue !== undefined) {
                                            root.productModel.loadProducts(currentValue)
                                        }
                                    }
                                }
                            }

                            // Danh sách món ăn
                            ListView {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                model: root.productModel
                                spacing: 8

                                delegate: Rectangle {
                                    width: ListView.view.width
                                    height: 68
                                    radius: 12
                                    color: isAvailable ? root.inputBg : "#F7F3F5"
                                    opacity: isAvailable ? 1.0 : 0.78

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 12
                                        anchors.rightMargin: 12
                                        spacing: 12

                                        // Ảnh thumbnail món ăn (hỗ trợ ảnh thật + fallback)
                                        Rectangle {
                                            Layout.preferredWidth: 48
                                            Layout.preferredHeight: 48
                                            radius: 10
                                            color: root.surface
                                            clip: true

                                            Image {
                                                id: rowThumb
                                                anchors.fill: parent
                                                source: imageUrl
                                                fillMode: Image.PreserveAspectCrop
                                                asynchronous: true
                                                visible: status === Image.Ready
                                            }
                                            Text {
                                                anchors.centerIn: parent
                                                text: "🍵"
                                                font.pixelSize: 22
                                                visible: rowThumb.status !== Image.Ready
                                            }
                                        }

                                        ColumnLayout {
                                            Layout.fillWidth: true
                                            spacing: 3

                                            RowLayout {
                                                spacing: 8
                                                Text {
                                                    text: productName
                                                    font.pixelSize: 15
                                                    font.bold: true
                                                    color: root.textMain
                                                    elide: Text.ElideRight
                                                    Layout.maximumWidth: 320
                                                }
                                                Rectangle {
                                                    Layout.preferredHeight: 20
                                                    Layout.preferredWidth: statusLbl.implicitWidth + 14
                                                    radius: 10
                                                    color: isAvailable ? root.successSoft : root.dangerSoft
                                                    Text {
                                                        id: statusLbl
                                                        anchors.centerIn: parent
                                                        text: isAvailable ? "Còn hàng" : "Hết hàng"
                                                        font.pixelSize: 11
                                                        font.bold: true
                                                        color: isAvailable ? "#1E8449" : root.dangerColor
                                                    }
                                                }
                                            }

                                            Text {
                                                text: root.formatVnd(price)
                                                color: root.primary
                                                font.bold: true
                                                font.pixelSize: 14
                                            }
                                        }

                                        // Nút bật/tắt nhanh Còn hàng / Hết hàng
                                        Button {
                                            text: isAvailable ? "Tạm hết" : "Mở bán"
                                            Layout.preferredHeight: 34
                                            Layout.preferredWidth: 74
                                            background: Rectangle {
                                                color: isAvailable ? "#FFF7E6" : root.successSoft
                                                radius: 8
                                            }
                                            contentItem: Text {
                                                text: parent.text
                                                color: isAvailable ? "#D46B08" : "#1E8449"
                                                font.bold: true
                                                font.pixelSize: 12
                                                horizontalAlignment: Text.AlignHCenter
                                                verticalAlignment: Text.AlignVCenter
                                            }
                                            onClicked: {
                                                var nextAvail = !isAvailable
                                                if (DBManager.setProductAvailability(productId, nextAvail)) {
                                                    root.productModel.refresh()
                                                    root.showToast(nextAvail ? "Đã mở bán \"" + productName + "\"." : "Đã đánh dấu hết hàng \"" + productName + "\".", false)
                                                } else {
                                                    root.showToast(DBManager.lastError, true)
                                                }
                                            }
                                        }

                                        Button {
                                            text: "Sửa"
                                            Layout.preferredHeight: 34
                                            Layout.preferredWidth: 54
                                            background: Rectangle {
                                                color: parent.hovered ? root.primarySoft : root.surface
                                                radius: 8
                                            }
                                            contentItem: Text {
                                                text: parent.text
                                                color: root.primary
                                                font.bold: true
                                                font.pixelSize: 12
                                                horizontalAlignment: Text.AlignHCenter
                                                verticalAlignment: Text.AlignVCenter
                                            }
                                            onClicked: {
                                                root.pendingProductId = productId
                                                root.pendingProductCatId = categoryId
                                                root.pendingProductName = productName
                                                root.pendingProductPrice = price
                                                root.pendingProductImage = imagePath
                                                root.pendingProductAvailable = isAvailable

                                                var catIdx = adminCategoryModel.indexOfCategoryId(categoryId)
                                                cbEditProdCategory.currentIndex = catIdx >= 0 ? catIdx : 0
                                                txtEditProdName.text = productName
                                                txtEditProdPrice.text = price.toString()
                                                txtEditProdImage.text = imagePath
                                                chkEditProdAvail.checked = isAvailable
                                                editProductDialog.open()
                                            }
                                        }

                                        Button {
                                            text: "Xóa"
                                            Layout.preferredHeight: 34
                                            Layout.preferredWidth: 54
                                            background: Rectangle {
                                                color: parent.hovered ? "#FFD6D6" : root.dangerSoft
                                                radius: 8
                                            }
                                            contentItem: Text {
                                                text: parent.text
                                                color: root.dangerColor
                                                font.bold: true
                                                font.pixelSize: 12
                                                horizontalAlignment: Text.AlignHCenter
                                                verticalAlignment: Text.AlignVCenter
                                            }
                                            onClicked: {
                                                root.pendingProductId = productId
                                                root.pendingProductName = productName
                                                confirmDeleteProductDialog.open()
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                // ----------------------------------------------------
                // TAB 2: QUẢN LÝ NHÂN SỰ
                // ----------------------------------------------------
                RowLayout {
                    spacing: 20

                    // CỘT TRÁI: TẠO TÀI KHOẢN THU NGÂN
                    SakuraCard {
                        Layout.preferredWidth: 420
                        Layout.fillHeight: true
                        radius: 18

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 24
                            spacing: 14

                            Text {
                                text: "Cấp Tài Khoản Thu Ngân 🌸"
                                font.bold: true
                                font.pixelSize: 19
                                color: root.textMain
                            }

                            Text {
                                text: "Mật khẩu được mã hóa PBKDF2-HMAC-SHA256 kèm salt ngẫu nhiên trước khi lưu."
                                font.pixelSize: 12
                                color: root.textSub
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }

                            TextField {
                                id: txtStaffName
                                Layout.fillWidth: true
                                Layout.preferredHeight: 46
                                placeholderText: "Họ và tên (VD: Nguyễn Văn A)"
                                font.pixelSize: 14
                                color: root.textMain
                                leftPadding: 14
                                background: Rectangle {
                                    radius: 12
                                    color: root.inputBg
                                    border.color: txtStaffName.activeFocus ? root.primary : root.primarySoft
                                    border.width: txtStaffName.activeFocus ? 2 : 1
                                }
                            }

                            TextField {
                                id: txtStaffUser
                                Layout.fillWidth: true
                                Layout.preferredHeight: 46
                                placeholderText: "Tên đăng nhập (3-32 ký tự, VD: thungan01)"
                                font.pixelSize: 14
                                color: root.textMain
                                leftPadding: 14
                                background: Rectangle {
                                    radius: 12
                                    color: root.inputBg
                                    border.color: txtStaffUser.activeFocus ? root.primary : root.primarySoft
                                    border.width: txtStaffUser.activeFocus ? 2 : 1
                                }
                            }

                            TextField {
                                id: txtStaffPass
                                Layout.fillWidth: true
                                Layout.preferredHeight: 46
                                placeholderText: "Mật khẩu (tối thiểu 6 ký tự)"
                                echoMode: TextInput.Password
                                font.pixelSize: 14
                                color: root.textMain
                                leftPadding: 14
                                background: Rectangle {
                                    radius: 12
                                    color: root.inputBg
                                    border.color: txtStaffPass.activeFocus ? root.primary : root.primarySoft
                                    border.width: txtStaffPass.activeFocus ? 2 : 1
                                }
                            }

                            Text {
                                id: lblStaffStatus
                                text: ""
                                color: root.successColor
                                visible: false
                                font.pixelSize: 13
                                font.bold: true
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }

                            Button {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 48
                                Layout.topMargin: 4
                                text: "+ TẠO TÀI KHOẢN THU NGÂN"
                                background: Rectangle {
                                    color: parent.hovered ? root.primaryHover : root.primary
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
                                onClicked: {
                                    var fullName = txtStaffName.text.trim()
                                    var username = txtStaffUser.text.trim()
                                    var password = txtStaffPass.text

                                    if (fullName === "" || username === "" || password === "") {
                                        lblStaffStatus.text = "⚠ Vui lòng nhập đầy đủ họ tên, tên đăng nhập và mật khẩu!"
                                        lblStaffStatus.color = root.dangerColor
                                        lblStaffStatus.visible = true
                                        return
                                    }

                                    if (DBManager.addUser(username, password, fullName)) {
                                        lblStaffStatus.text = "✅ Tạo tài khoản \"" + username + "\" thành công!"
                                        lblStaffStatus.color = "#1E8449"
                                        lblStaffStatus.visible = true
                                        txtStaffName.text = ""
                                        txtStaffUser.text = ""
                                        txtStaffPass.text = ""
                                        root.refreshStaffList()
                                        root.showToast("Đã cấp tài khoản thu ngân \"" + username + "\"!", false)
                                    } else {
                                        var err = DBManager.lastError !== "" ? DBManager.lastError : "Không thể tạo tài khoản!"
                                        lblStaffStatus.text = "❌ " + err
                                        lblStaffStatus.color = root.dangerColor
                                        lblStaffStatus.visible = true
                                        root.showToast(err, true)
                                    }
                                }
                            }

                            Item { Layout.fillHeight: true }
                        }
                    }

                    // CỘT PHẢI: DANH SÁCH NHÂN SỰ HIỆN CÓ
                    SakuraCard {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: 18

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 24
                            spacing: 14

                            RowLayout {
                                Layout.fillWidth: true
                                Text {
                                    text: "Danh Sách Tài Khoản Nhân Sự (" + root.staffList.length + ")"
                                    font.bold: true
                                    font.pixelSize: 19
                                    color: root.textMain
                                    Layout.fillWidth: true
                                }
                                Button {
                                    text: "↻ Làm mới"
                                    Layout.preferredHeight: 34
                                    Layout.preferredWidth: 96
                                    background: Rectangle {
                                        color: parent.hovered ? root.primarySoft : root.inputBg
                                        radius: 10
                                    }
                                    contentItem: Text {
                                        text: parent.text
                                        color: root.primary
                                        font.bold: true
                                        font.pixelSize: 13
                                        horizontalAlignment: Text.AlignHCenter
                                        verticalAlignment: Text.AlignVCenter
                                    }
                                    onClicked: root.refreshStaffList()
                                }
                            }

                            Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: root.primarySoft }

                            ListView {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                model: root.staffList
                                spacing: 10

                                delegate: Rectangle {
                                    width: ListView.view.width
                                    height: 68
                                    radius: 12
                                    color: root.inputBg

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 14
                                        anchors.rightMargin: 12
                                        spacing: 12

                                        Rectangle {
                                            Layout.preferredWidth: 42
                                            Layout.preferredHeight: 42
                                            radius: 21
                                            color: modelData.role === "Admin" ? root.primarySoft : "#E6F7FF"
                                            Text {
                                                anchors.centerIn: parent
                                                text: modelData.role === "Admin" ? "👑" : "👤"
                                                font.pixelSize: 20
                                            }
                                        }

                                        ColumnLayout {
                                            Layout.fillWidth: true
                                            spacing: 3
                                            RowLayout {
                                                spacing: 8
                                                Text {
                                                    text: modelData.fullName
                                                    font.bold: true
                                                    font.pixelSize: 15
                                                    color: root.textMain
                                                }
                                                Rectangle {
                                                    Layout.preferredHeight: 20
                                                    Layout.preferredWidth: roleBadgeTxt.implicitWidth + 14
                                                    radius: 10
                                                    color: modelData.role === "Admin" ? root.primary : "#52C41A"
                                                    Text {
                                                        id: roleBadgeTxt
                                                        anchors.centerIn: parent
                                                        text: modelData.role === "Admin" ? "Admin" : "Thu ngân"
                                                        color: "white"
                                                        font.pixelSize: 11
                                                        font.bold: true
                                                    }
                                                }
                                            }
                                            Text {
                                                text: "@" + modelData.username + (modelData.createdAt ? (" • Tạo: " + modelData.createdAt) : "")
                                                font.pixelSize: 12
                                                color: root.textSub
                                            }
                                        }

                                        Button {
                                            text: "Đặt lại MK"
                                            Layout.preferredHeight: 34
                                            Layout.preferredWidth: 88
                                            background: Rectangle {
                                                color: parent.hovered ? root.primarySoft : root.surface
                                                radius: 8
                                            }
                                            contentItem: Text {
                                                text: parent.text
                                                color: root.primary
                                                font.bold: true
                                                font.pixelSize: 12
                                                horizontalAlignment: Text.AlignHCenter
                                                verticalAlignment: Text.AlignVCenter
                                            }
                                            onClicked: {
                                                root.pendingUserId = modelData.userId
                                                root.pendingUserName = modelData.username
                                                root.pendingUserFullName = modelData.fullName
                                                txtResetPass.text = ""
                                                lblResetPassErr.visible = false
                                                resetStaffPassDialog.open()
                                            }
                                        }

                                        Button {
                                            text: "Xóa"
                                            visible: modelData.role !== "Admin" && modelData.userId !== DBManager.currentUserId
                                            Layout.preferredHeight: 34
                                            Layout.preferredWidth: 54
                                            background: Rectangle {
                                                color: parent.hovered ? "#FFD6D6" : root.dangerSoft
                                                radius: 8
                                            }
                                            contentItem: Text {
                                                text: parent.text
                                                color: root.dangerColor
                                                font.bold: true
                                                font.pixelSize: 12
                                                horizontalAlignment: Text.AlignHCenter
                                                verticalAlignment: Text.AlignVCenter
                                            }
                                            onClicked: {
                                                root.pendingUserId = modelData.userId
                                                root.pendingUserName = modelData.username
                                                root.pendingUserFullName = modelData.fullName
                                                confirmDeleteUserDialog.open()
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                // ----------------------------------------------------
                // TAB 3: LỊCH SỬ HÓA ĐƠN, BÁO CÁO DOANH THU & BEST-SELLERS
                // ----------------------------------------------------
                ColumnLayout {
                    spacing: 16

                    // Thanh chọn kỳ báo cáo + Xuất CSV Excel
                    SakuraCard {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 62
                        radius: 16

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 16
                            anchors.rightMargin: 16
                            spacing: 8

                            Text {
                                text: "Kỳ thống kê:"
                                font.bold: true
                                font.pixelSize: 14
                                color: root.textMain
                            }

                            Repeater {
                                model: [
                                    { key: "today", label: "Hôm nay" },
                                    { key: "week", label: "7 ngày qua" },
                                    { key: "month", label: "Tháng này" },
                                    { key: "all", label: "Tất cả" }
                                ]
                                delegate: Button {
                                    text: modelData.label
                                    Layout.preferredHeight: 36
                                    Layout.preferredWidth: 96
                                    background: Rectangle {
                                        color: root.reportPeriod === modelData.key ? root.primary : (parent.hovered ? root.primarySoft : root.inputBg)
                                        radius: 12
                                    }
                                    contentItem: Text {
                                        text: parent.text
                                        color: root.reportPeriod === modelData.key ? "white" : root.textMain
                                        font.bold: true
                                        font.pixelSize: 13
                                        horizontalAlignment: Text.AlignHCenter
                                        verticalAlignment: Text.AlignVCenter
                                    }
                                    onClicked: {
                                        root.reportPeriod = modelData.key
                                        root.refreshReports()
                                    }
                                }
                            }

                            Item { Layout.fillWidth: true }

                            SakuraButton {
                                text: "↻ Làm mới"
                                variant: "soft"
                                Layout.preferredHeight: 36
                                Layout.preferredWidth: 100
                                textSize: 13
                                onClicked: root.refreshReports()
                            }

                            SakuraButton {
                                text: "📥 Xuất Excel (.csv)"
                                variant: "success"
                                Layout.preferredHeight: 36
                                Layout.preferredWidth: 155
                                textSize: 13
                                onClicked: exportCsvDialog.open()
                            }
                        }
                    }

                    // 4 Thẻ KPI Doanh thu
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 16

                        SakuraCard {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 96
                            radius: 16
                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 16
                                spacing: 4
                                Text { text: "💰 Doanh thu (" + root.periodLabel(root.reportPeriod) + ")"; color: root.textSub; font.bold: true; font.pixelSize: 12 }
                                Text { text: root.formatVnd(root.revenueSummary.totalRevenue); color: root.primary; font.bold: true; font.pixelSize: 22 }
                            }
                        }

                        SakuraCard {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 96
                            radius: 16
                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 16
                                spacing: 4
                                Text { text: "🧾 Hóa đơn đã thanh toán"; color: root.textSub; font.bold: true; font.pixelSize: 12 }
                                RowLayout {
                                    spacing: 8
                                    Text { text: (root.revenueSummary.paidOrderCount || 0) + " đơn"; color: root.textMain; font.bold: true; font.pixelSize: 22 }
                                    Text {
                                        visible: (root.revenueSummary.cancelledOrderCount || 0) > 0
                                        text: "(" + root.revenueSummary.cancelledOrderCount + " hủy)"
                                        color: root.dangerColor
                                        font.pixelSize: 12
                                        font.bold: true
                                    }
                                }
                            }
                        }

                        SakuraCard {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 96
                            radius: 16
                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 16
                                spacing: 4
                                Text { text: "🧋 Tổng món bán ra"; color: root.textSub; font.bold: true; font.pixelSize: 12 }
                                Text { text: (root.revenueSummary.totalItemsSold || 0) + " món"; color: "#1E8449"; font.bold: true; font.pixelSize: 22 }
                            }
                        }

                        SakuraCard {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 96
                            radius: 16
                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 16
                                spacing: 4
                                Text { text: "📈 Giá trị TB / hóa đơn"; color: root.textSub; font.bold: true; font.pixelSize: 12 }
                                Text { text: root.formatVnd(root.revenueSummary.avgOrderValue); color: root.textMain; font.bold: true; font.pixelSize: 22 }
                            }
                        }
                    }

                    // Phần chi tiết: Lịch sử Hóa đơn (trái) & Top Món bán chạy (phải)
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: 16

                        // LỊCH SỬ HÓA ĐƠN
                        SakuraCard {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 6
                            Layout.fillHeight: true
                            radius: 18

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 20
                                spacing: 12

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text {
                                        text: "Lịch Sử Hóa Đơn (" + root.orderHistoryList.length + ")"
                                        font.bold: true
                                        font.pixelSize: 17
                                        color: root.textMain
                                        Layout.fillWidth: true
                                    }
                                    Text {
                                        text: "Nhấn vào hóa đơn để xem chi tiết"
                                        font.pixelSize: 12
                                        color: root.textSub
                                    }
                                }

                                Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: root.primarySoft }

                                Item {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true

                                    ListView {
                                        anchors.fill: parent
                                        clip: true
                                        model: root.orderHistoryList
                                        spacing: 8

                                        delegate: Rectangle {
                                            width: ListView.view.width
                                            height: 64
                                            radius: 12
                                            color: orderRowMouse.containsMouse ? root.primarySoft : root.inputBg

                                            RowLayout {
                                                anchors.fill: parent
                                                anchors.leftMargin: 14
                                                anchors.rightMargin: 14
                                                spacing: 12

                                                Rectangle {
                                                    Layout.preferredWidth: 46
                                                    Layout.preferredHeight: 36
                                                    radius: 10
                                                    color: root.surface
                                                    Text {
                                                        anchors.centerIn: parent
                                                        text: "#" + modelData.orderId
                                                        font.bold: true
                                                        font.pixelSize: 13
                                                        color: root.primary
                                                    }
                                                }

                                                ColumnLayout {
                                                    Layout.fillWidth: true
                                                    spacing: 2
                                                    RowLayout {
                                                        spacing: 8
                                                        Text {
                                                            text: (modelData.tableNumber || "Tại quầy") + " • " + (modelData.cashierName || "Không rõ")
                                                            font.bold: true
                                                            font.pixelSize: 14
                                                            color: root.textMain
                                                            elide: Text.ElideRight
                                                        }
                                                        Rectangle {
                                                            Layout.preferredHeight: 20
                                                            Layout.preferredWidth: ordStLbl.implicitWidth + 14
                                                            radius: 10
                                                            color: modelData.status === "Paid" ? root.successSoft : root.dangerSoft
                                                            Text {
                                                                id: ordStLbl
                                                                anchors.centerIn: parent
                                                                text: modelData.status === "Paid" ? "Đã thanh toán" : (modelData.status === "Cancelled" ? "Đã hủy" : modelData.status)
                                                                color: modelData.status === "Paid" ? "#1E8449" : root.dangerColor
                                                                font.bold: true
                                                                font.pixelSize: 11
                                                            }
                                                        }
                                                    }
                                                    Text {
                                                        text: modelData.createdAt || ""
                                                        font.pixelSize: 12
                                                        color: root.textSub
                                                    }
                                                }

                                                Text {
                                                    text: root.formatVnd(modelData.totalAmount)
                                                    font.bold: true
                                                    font.pixelSize: 15
                                                    color: modelData.status === "Cancelled" ? root.textSub : root.primary
                                                    font.strikeout: modelData.status === "Cancelled"
                                                }
                                            }

                                            MouseArea {
                                                id: orderRowMouse
                                                anchors.fill: parent
                                                hoverEnabled: true
                                                cursorShape: Qt.PointingHandCursor
                                                onClicked: {
                                                    root.selectedOrder = modelData
                                                    root.selectedOrderDetails = DBManager.getOrderDetails(modelData.orderId)
                                                    orderDetailDialog.open()
                                                }
                                            }
                                        }
                                    }

                                    Text {
                                        anchors.centerIn: parent
                                        visible: root.orderHistoryList.length === 0
                                        text: "Chưa có hóa đơn nào trong kỳ này."
                                        color: root.textSub
                                        font.pixelSize: 14
                                    }
                                }
                            }
                        }

                        // TOP MÓN BÁN CHẠY (BEST-SELLERS)
                        SakuraCard {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 4
                            Layout.fillHeight: true
                            radius: 18

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 20
                                spacing: 12

                                Text {
                                    text: "🏆 Top Món Bán Chạy"
                                    font.bold: true
                                    font.pixelSize: 17
                                    color: root.textMain
                                }

                                Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: root.primarySoft }

                                Item {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true

                                    ListView {
                                        anchors.fill: parent
                                        clip: true
                                        model: root.bestSellersList
                                        spacing: 10

                                        delegate: Rectangle {
                                            width: ListView.view.width
                                            height: 62
                                            radius: 12
                                            color: root.inputBg

                                            ColumnLayout {
                                                anchors.fill: parent
                                                anchors.margins: 10
                                                spacing: 6

                                                RowLayout {
                                                    Layout.fillWidth: true
                                                    spacing: 8
                                                    Text {
                                                        text: index === 0 ? "🥇" : (index === 1 ? "🥈" : (index === 2 ? "🥉" : "#" + (index + 1)))
                                                        font.bold: true
                                                        font.pixelSize: 15
                                                        color: root.primary
                                                    }
                                                    Text {
                                                        text: modelData.productName
                                                        font.bold: true
                                                        font.pixelSize: 14
                                                        color: root.textMain
                                                        elide: Text.ElideRight
                                                        Layout.fillWidth: true
                                                    }
                                                    Text {
                                                        text: modelData.totalQuantity + " ly • " + root.formatVnd(modelData.totalRevenue)
                                                        font.bold: true
                                                        font.pixelSize: 12
                                                        color: root.primaryHover
                                                    }
                                                }

                                                // Thanh tiến độ tỉ lệ bán chạy
                                                Rectangle {
                                                    Layout.fillWidth: true
                                                    Layout.preferredHeight: 6
                                                    radius: 3
                                                    color: root.primarySoft
                                                    Rectangle {
                                                        width: parent.width * Math.min(1.0, modelData.totalQuantity / Math.max(1, root.maxBestSellerQty))
                                                        height: parent.height
                                                        radius: 3
                                                        color: root.primary
                                                    }
                                                }
                                            }
                                        }
                                    }

                                    Text {
                                        anchors.centerIn: parent
                                        visible: root.bestSellersList.length === 0
                                        text: "Chưa có dữ liệu bán hàng."
                                        color: root.textSub
                                        font.pixelSize: 14
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // =========================================================================
    // CÁC HỘP THOẠI (DIALOGS) XÁC NHẬN & CHỈNH SỬA
    // =========================================================================

    // 1. Sửa tên danh mục
    Dialog {
        id: editCategoryDialog
        title: "Sửa tên danh mục"
        modal: true
        anchors.centerIn: parent
        width: 380
        standardButtons: Dialog.Save | Dialog.Cancel

        ColumnLayout {
            width: parent.width
            spacing: 10
            Text { text: "Nhập tên mới cho danh mục:"; color: root.textMain; font.pixelSize: 14 }
            TextField {
                id: txtEditCatName
                Layout.fillWidth: true
                Layout.preferredHeight: 42
                placeholderText: "Tên danh mục..."
                font.pixelSize: 14
                background: Rectangle { radius: 10; color: root.inputBg; border.color: root.primarySoft; border.width: 1 }
            }
        }

        onAccepted: {
            var newName = txtEditCatName.text.trim()
            if (DBManager.updateCategory(root.pendingCategoryId, newName)) {
                root.refreshCategoriesAndProducts()
                root.showToast("Đã đổi tên danh mục thành \"" + newName + "\"!", false)
            } else {
                root.showToast(DBManager.lastError !== "" ? DBManager.lastError : "Không thể sửa danh mục!", true)
            }
        }
    }

    // 2. Xác nhận xóa danh mục
    Dialog {
        id: confirmDeleteCategoryDialog
        title: "Xác nhận xóa danh mục"
        modal: true
        anchors.centerIn: parent
        width: 420
        standardButtons: Dialog.Yes | Dialog.Cancel

        Text {
            width: parent.width
            wrapMode: Text.WordWrap
            color: root.textMain
            font.pixelSize: 14
            text: "Bạn có chắc chắn muốn xóa danh mục \"" + root.pendingCategoryName + "\"?\n\n"
                  + (root.pendingCategoryProductCount > 0
                     ? ("⚠ Có " + root.pendingCategoryProductCount + " món ăn thuộc danh mục này cũng sẽ bị xóa khỏi thực đơn (lịch sử hóa đơn cũ vẫn được giữ nguyên).")
                     : "Danh mục này hiện chưa có món ăn nào.")
        }

        onAccepted: {
            if (DBManager.deleteCategory(root.pendingCategoryId)) {
                root.refreshCategoriesAndProducts()
                root.showToast("Đã xóa danh mục \"" + root.pendingCategoryName + "\"!", false)
            } else {
                root.showToast(DBManager.lastError !== "" ? DBManager.lastError : "Không thể xóa danh mục!", true)
            }
        }
    }

    // 3. Sửa thông tin món ăn
    Dialog {
        id: editProductDialog
        title: "Chỉnh sửa món ăn"
        modal: true
        anchors.centerIn: parent
        width: 460
        standardButtons: Dialog.Save | Dialog.Cancel

        ColumnLayout {
            width: parent.width
            spacing: 12

            Text { text: "Danh mục:"; color: root.textSub; font.pixelSize: 12; font.bold: true }
            ComboBox {
                id: cbEditProdCategory
                Layout.fillWidth: true
                Layout.preferredHeight: 42
                model: adminCategoryModel
                textRole: "categoryName"
                valueRole: "categoryId"
                background: Rectangle { radius: 10; color: root.inputBg; border.color: root.primarySoft; border.width: 1 }
            }

            Text { text: "Tên món:"; color: root.textSub; font.pixelSize: 12; font.bold: true }
            TextField {
                id: txtEditProdName
                Layout.fillWidth: true
                Layout.preferredHeight: 42
                font.pixelSize: 14
                background: Rectangle { radius: 10; color: root.inputBg; border.color: root.primarySoft; border.width: 1 }
            }

            Text { text: "Giá bán (VND):"; color: root.textSub; font.pixelSize: 12; font.bold: true }
            TextField {
                id: txtEditProdPrice
                Layout.fillWidth: true
                Layout.preferredHeight: 42
                font.pixelSize: 14
                validator: DoubleValidator { bottom: 0.01; decimals: 2; notation: DoubleValidator.StandardNotation }
                background: Rectangle { radius: 10; color: root.inputBg; border.color: root.primarySoft; border.width: 1 }
            }

            Text { text: "Hình ảnh (đường dẫn hoặc URL):"; color: root.textSub; font.pixelSize: 12; font.bold: true }
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Rectangle {
                    Layout.preferredWidth: 42
                    Layout.preferredHeight: 42
                    radius: 8
                    color: root.inputBg
                    clip: true
                    Image {
                        id: editPreviewImg
                        anchors.fill: parent
                        source: txtEditProdImage.text.trim() !== "" ? DBManager.toImageUrl(txtEditProdImage.text.trim()) : ""
                        fillMode: Image.PreserveAspectCrop
                        asynchronous: true
                        visible: status === Image.Ready
                    }
                    Text {
                        anchors.centerIn: parent
                        text: "🍵"
                        font.pixelSize: 18
                        visible: editPreviewImg.status !== Image.Ready
                    }
                }
                TextField {
                    id: txtEditProdImage
                    Layout.fillWidth: true
                    Layout.preferredHeight: 42
                    font.pixelSize: 13
                    background: Rectangle { radius: 10; color: root.inputBg; border.color: root.primarySoft; border.width: 1 }
                }
                Button {
                    text: "📁 Chọn"
                    Layout.preferredWidth: 80
                    Layout.preferredHeight: 42
                    onClicked: {
                        root.imagePickerTarget = "edit"
                        imageFileDialog.open()
                    }
                }
            }

            CheckBox {
                id: chkEditProdAvail
                text: "Đang còn hàng (hiển thị mở bán trên POS)"
                checked: true
            }
        }

        onAccepted: {
            var catId = cbEditProdCategory.currentValue
            var name = txtEditProdName.text.trim()
            var price = parseFloat(txtEditProdPrice.text.trim().replace(",", "."))
            if (catId === undefined || catId <= 0 || name === "" || isNaN(price) || price <= 0) {
                root.showToast("Thông tin món ăn chưa hợp lệ (kiểm tra danh mục, tên và giá > 0)!", true)
                return
            }
            if (DBManager.updateProduct(root.pendingProductId, catId, name, price, txtEditProdImage.text.trim(), chkEditProdAvail.checked)) {
                root.productModel.refresh()
                root.showToast("Đã cập nhật món \"" + name + "\"!", false)
            } else {
                root.showToast(DBManager.lastError !== "" ? DBManager.lastError : "Không thể cập nhật món ăn!", true)
            }
        }
    }

    // 4. Xác nhận xóa món ăn
    Dialog {
        id: confirmDeleteProductDialog
        title: "Xác nhận xóa món ăn"
        modal: true
        anchors.centerIn: parent
        width: 400
        standardButtons: Dialog.Yes | Dialog.Cancel

        Text {
            width: parent.width
            wrapMode: Text.WordWrap
            color: root.textMain
            font.pixelSize: 14
            text: "Bạn có chắc chắn muốn xóa món \"" + root.pendingProductName + "\" khỏi thực đơn?\n(Các hóa đơn lịch sử đã bán món này vẫn được bảo toàn.)"
        }

        onAccepted: {
            if (DBManager.deleteProduct(root.pendingProductId)) {
                root.productModel.refresh()
                root.showToast("Đã xóa món \"" + root.pendingProductName + "\"!", false)
            } else {
                root.showToast(DBManager.lastError !== "" ? DBManager.lastError : "Không thể xóa món ăn!", true)
            }
        }
    }

    // 5. Đặt lại mật khẩu nhân viên
    Dialog {
        id: resetStaffPassDialog
        title: "Đặt lại mật khẩu nhân viên"
        modal: true
        anchors.centerIn: parent
        width: 400
        standardButtons: Dialog.Cancel

        ColumnLayout {
            width: parent.width
            spacing: 10
            Text {
                text: "Đặt mật khẩu mới cho " + root.pendingUserFullName + " (@" + root.pendingUserName + "):"
                wrapMode: Text.WordWrap
                color: root.textMain
                font.pixelSize: 14
                Layout.fillWidth: true
            }
            TextField {
                id: txtResetPass
                Layout.fillWidth: true
                Layout.preferredHeight: 42
                placeholderText: "Mật khẩu mới (tối thiểu 6 ký tự)"
                echoMode: TextInput.Password
                background: Rectangle { radius: 10; color: root.inputBg; border.color: root.primarySoft; border.width: 1 }
            }
            Text {
                id: lblResetPassErr
                visible: false
                color: root.dangerColor
                font.pixelSize: 12
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Button {
                Layout.fillWidth: true
                Layout.preferredHeight: 42
                text: "LƯU MẬT KHẨU MỚI"
                background: Rectangle { color: root.primary; radius: 10 }
                contentItem: Text { text: parent.text; color: "white"; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                onClicked: {
                    if (DBManager.resetUserPassword(root.pendingUserId, txtResetPass.text)) {
                        resetStaffPassDialog.close()
                        root.showToast("Đã đặt lại mật khẩu cho @" + root.pendingUserName + "!", false)
                    } else {
                        lblResetPassErr.text = DBManager.lastError
                        lblResetPassErr.visible = true
                    }
                }
            }
        }
    }

    // 6. Xác nhận xóa nhân viên
    Dialog {
        id: confirmDeleteUserDialog
        title: "Xác nhận xóa tài khoản"
        modal: true
        anchors.centerIn: parent
        width: 400
        standardButtons: Dialog.Yes | Dialog.Cancel

        Text {
            width: parent.width
            wrapMode: Text.WordWrap
            color: root.textMain
            font.pixelSize: 14
            text: "Bạn có chắc muốn xóa tài khoản thu ngân \"" + root.pendingUserFullName + "\" (@" + root.pendingUserName + ")?\nLịch sử các hóa đơn do nhân viên này lập vẫn được giữ nguyên."
        }

        onAccepted: {
            if (DBManager.deleteUser(root.pendingUserId)) {
                root.refreshStaffList()
                root.showToast("Đã xóa tài khoản @" + root.pendingUserName + "!", false)
            } else {
                root.showToast(DBManager.lastError !== "" ? DBManager.lastError : "Không thể xóa tài khoản!", true)
            }
        }
    }

    // 7. Đổi mật khẩu Admin đang đăng nhập
    Dialog {
        id: changeOwnPassDialog
        title: "Đổi mật khẩu tài khoản hiện tại"
        modal: true
        anchors.centerIn: parent
        width: 400
        standardButtons: Dialog.Cancel

        ColumnLayout {
            width: parent.width
            spacing: 10
            TextField {
                id: txtOldPass
                Layout.fillWidth: true
                Layout.preferredHeight: 42
                placeholderText: "Mật khẩu hiện tại"
                echoMode: TextInput.Password
                background: Rectangle { radius: 10; color: root.inputBg; border.color: root.primarySoft; border.width: 1 }
            }
            TextField {
                id: txtNewOwnPass
                Layout.fillWidth: true
                Layout.preferredHeight: 42
                placeholderText: "Mật khẩu mới (tối thiểu 6 ký tự)"
                echoMode: TextInput.Password
                background: Rectangle { radius: 10; color: root.inputBg; border.color: root.primarySoft; border.width: 1 }
            }
            TextField {
                id: txtConfirmOwnPass
                Layout.fillWidth: true
                Layout.preferredHeight: 42
                placeholderText: "Nhập lại mật khẩu mới"
                echoMode: TextInput.Password
                background: Rectangle { radius: 10; color: root.inputBg; border.color: root.primarySoft; border.width: 1 }
            }
            Text {
                id: lblOwnPassError
                visible: false
                color: root.dangerColor
                font.pixelSize: 12
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Button {
                Layout.fillWidth: true
                Layout.preferredHeight: 42
                text: "CẬP NHẬT MẬT KHẨU"
                background: Rectangle { color: root.primary; radius: 10 }
                contentItem: Text { text: parent.text; color: "white"; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                onClicked: {
                    if (txtNewOwnPass.text !== txtConfirmOwnPass.text) {
                        lblOwnPassError.text = "Mật khẩu xác nhận không khớp!"
                        lblOwnPassError.visible = true
                        return
                    }
                    if (DBManager.changePassword(txtOldPass.text, txtNewOwnPass.text)) {
                        changeOwnPassDialog.close()
                        root.showToast("Đã cập nhật mật khẩu thành công!", false)
                    } else {
                        lblOwnPassError.text = DBManager.lastError
                        lblOwnPassError.visible = true
                    }
                }
            }
        }
    }

    // 8. Chi tiết hóa đơn & Hủy hóa đơn lỗi
    Dialog {
        id: orderDetailDialog
        title: "Chi Tiết Hóa Đơn #" + (root.selectedOrder.orderId || "")
        modal: true
        anchors.centerIn: parent
        width: 480

        ColumnLayout {
            width: parent.width
            spacing: 10

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 62
                radius: 12
                color: root.inputBg
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 2
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "🪑 " + (root.selectedOrder.tableNumber || "Tại quầy"); font.bold: true; color: root.textMain; font.pixelSize: 14; Layout.fillWidth: true }
                        Text { text: "👤 " + (root.selectedOrder.cashierName || "Không rõ"); color: root.textSub; font.pixelSize: 13 }
                    }
                    Text { text: "🕒 " + (root.selectedOrder.createdAt || ""); color: root.textSub; font.pixelSize: 12 }
                }
            }

            ListView {
                Layout.fillWidth: true
                Layout.preferredHeight: Math.min(240, Math.max(80, contentHeight))
                clip: true
                model: root.selectedOrderDetails
                spacing: 8

                delegate: Rectangle {
                    width: ListView.view.width
                    height: detailCol.implicitHeight + 14
                    radius: 10
                    color: root.inputBg

                    ColumnLayout {
                        id: detailCol
                        anchors.fill: parent
                        anchors.margins: 8
                        spacing: 2
                        RowLayout {
                            Layout.fillWidth: true
                            Text { text: modelData.productName + " ×" + modelData.quantity; font.bold: true; font.pixelSize: 13; color: root.textMain; Layout.fillWidth: true; elide: Text.ElideRight }
                            Text { text: root.formatVnd(modelData.lineTotal); font.bold: true; font.pixelSize: 13; color: root.primary }
                        }
                        Text {
                            visible: modelData.notes && modelData.notes !== ""
                            text: "📝 " + modelData.notes
                            font.pixelSize: 11
                            font.italic: true
                            color: root.textSub
                        }
                    }
                }
            }

            Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: root.primarySoft }

            RowLayout {
                Layout.fillWidth: true
                Text { text: "Tổng tiền hóa đơn:"; font.bold: true; font.pixelSize: 15; color: root.textMain; Layout.fillWidth: true }
                Text { text: root.formatVnd(root.selectedOrder.totalAmount); font.bold: true; font.pixelSize: 18; color: root.primary }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 6
                spacing: 10

                SakuraButton {
                    text: "✕ Hủy hóa đơn lỗi"
                    variant: "danger"
                    visible: root.selectedOrder.status !== "Cancelled"
                    Layout.fillWidth: true
                    Layout.preferredHeight: 42
                    onClicked: confirmCancelOrderDialog.open()
                }

                SakuraButton {
                    text: "Đóng"
                    variant: "primary"
                    Layout.fillWidth: true
                    Layout.preferredHeight: 42
                    onClicked: orderDetailDialog.close()
                }
            }
        }
    }

    // 9. Xác nhận hủy hóa đơn lỗi
    Dialog {
        id: confirmCancelOrderDialog
        title: "Xác nhận hủy hóa đơn"
        modal: true
        anchors.centerIn: parent
        width: 400
        standardButtons: Dialog.Yes | Dialog.Cancel

        Text {
            width: parent.width
            wrapMode: Text.WordWrap
            color: root.textMain
            font.pixelSize: 14
            text: "Bạn có chắc chắn muốn đánh dấu HỦY hóa đơn #" + (root.selectedOrder.orderId || "") + "?\nHóa đơn bị hủy sẽ được loại khỏi báo cáo doanh thu nhưng vẫn lưu vết lịch sử."
        }

        onAccepted: {
            if (DBManager.cancelOrder(root.selectedOrder.orderId)) {
                orderDetailDialog.close()
                root.refreshReports()
                root.showToast("Đã hủy hóa đơn #" + root.selectedOrder.orderId + "!", false)
            } else {
                root.showToast(DBManager.lastError !== "" ? DBManager.lastError : "Không thể hủy hóa đơn!", true)
            }
        }
    }
}
