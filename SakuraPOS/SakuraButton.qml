import QtQuick
import QtQuick.Controls

Button {
    id: btn

    // Các biến thể: "primary" | "soft" | "danger" | "success"
    property string variant: "primary"
    property real buttonRadius: 12
    property int textSize: 14

    readonly property color bgNormal: variant === "danger" ? "#FF4D4F"
                                    : variant === "success" ? "#2ECC71"
                                    : variant === "soft" ? "#FFF7FA"
                                    : "#FF8EAF"
    readonly property color bgHover: variant === "danger" ? "#E03B3E"
                                   : variant === "success" ? "#27AE60"
                                   : variant === "soft" ? "#FFE4EC"
                                   : "#F5749B"
    readonly property color fgColor: variant === "soft" ? "#FF8EAF" : "#FFFFFF"

    scale: pressed && enabled ? 0.98 : 1.0
    Behavior on scale { NumberAnimation { duration: 90 } }

    background: Rectangle {
        radius: btn.buttonRadius
        color: !btn.enabled ? "#E6DCE0" : (btn.hovered ? btn.bgHover : btn.bgNormal)
        Behavior on color { ColorAnimation { duration: 120 } }
    }

    contentItem: Text {
        text: btn.text
        color: !btn.enabled ? "#9E9398" : btn.fgColor
        font.bold: true
        font.pixelSize: btn.textSize
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    HoverHandler {
        cursorShape: btn.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
    }
}
