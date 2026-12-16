import QtQuick

Item {
    id: cardRoot

    property real radius: 18
    property color cardColor: "#FFFFFF"
    property color shadowColor: "#1CD47C98"
    property color softBorderColor: "transparent"
    property int softBorderWidth: 0
    property bool elevated: true

    default property alias contentData: cardBody.data

    // Lớp đổ bóng chìm mềm mại tông Sakura (không dùng viền xám thô cứng)
    Rectangle {
        visible: cardRoot.elevated
        anchors.fill: cardBody
        anchors.topMargin: 5
        anchors.bottomMargin: -5
        anchors.leftMargin: 2
        anchors.rightMargin: -2
        radius: cardRoot.radius
        color: cardRoot.shadowColor
    }

    Rectangle {
        visible: cardRoot.elevated
        anchors.fill: cardBody
        anchors.topMargin: 2
        anchors.bottomMargin: -2
        anchors.leftMargin: 1
        anchors.rightMargin: -1
        radius: cardRoot.radius
        color: "#12D47C98"
    }

    Rectangle {
        id: cardBody
        anchors.fill: parent
        radius: cardRoot.radius
        color: cardRoot.cardColor
        border.color: cardRoot.softBorderColor
        border.width: cardRoot.softBorderWidth
    }
}
