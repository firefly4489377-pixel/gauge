import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1000
    height: 720
    minimumWidth: 760
    minimumHeight: 540
    visible: true
    title: "Gauge"
    color: theme.background

    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    readonly property bool rightToLeft: Qt.application.layoutDirection === Qt.RightToLeft
    // Reading the language in the formatters makes a binding that shows a
    // number re-render when the Omarchy language changes.
    readonly property string language: translator.language
    // The desktop's text size, 12 being the default.
    readonly property real scale: textSize.size / 12
    // Secondary text: the theme's light foreground, which stays readable on a
    // light theme as well as a dark one, where `muted` does not.
    readonly property color secondary: theme.colors.light_foreground || theme.foreground

    function number(value, digits) {
        const language = win.language;
        return value.toLocaleString(Qt.locale(), 'f', digits);
    }

    function percent(value) {
        return win.number(value, 0) + "%";
    }

    function bytes(value) {
        const units = ["B", "KB", "MB", "GB", "TB"];
        let size = value;
        let unit = 0;
        while (size >= 1024 && unit < units.length - 1) {
            size /= 1024;
            ++unit;
        }
        return win.number(size, unit === 0 ? 0 : 1) + " " + units[unit];
    }

    // Load colors follow the theme's own palette: green is calm, yellow is
    // busy, red is full.
    function loadColor(value) {
        return value >= 80 ? theme.colors.red : value >= 50 ? theme.colors.yellow : theme.colors.green;
    }

    // The readings follow the window: the backend samples only while it is
    // active, so a window in the background costs nothing.
    onActiveChanged: backend.active = win.active
    Component.onCompleted: backend.active = win.active

    Shortcut { sequence: "?"; onActivated: help.opened ? help.close() : help.open() }
    Shortcut { sequence: "Q"; onActivated: Qt.quit() }
    Shortcut { sequence: "Space"; onActivated: backend.togglePause() }
    Shortcut { sequence: "R"; onActivated: backend.refresh() }

    // Right-to-left languages mirror the window; the Translator sets the
    // application's layout direction.
    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: win.rightToLeft
        LayoutMirroring.childrenInherit: true

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: Math.round(20 * win.scale)
            spacing: Math.round(14 * win.scale)

            RowLayout {
                Layout.fillWidth: true
                spacing: Math.round(12 * win.scale)

                Label {
                    text: "Gauge"
                    font.bold: true
                    font.pixelSize: Math.round(20 * win.scale)
                }
                Label {
                    Layout.fillWidth: true
                    text: backend.cpuModel
                    elide: Text.ElideRight
                    color: win.secondary
                    font.pixelSize: Math.round(12 * win.scale)
                }
                Label {
                    objectName: "state"
                    text: backend.paused ? qsTr("Paused") : qsTr("Live")
                    color: backend.paused ? theme.colors.yellow : theme.colors.green
                    font.bold: true
                    font.pixelSize: Math.round(12 * win.scale)
                }
            }

            Label {
                objectName: "error"
                visible: !backend.available
                Layout.fillWidth: true
                Layout.fillHeight: true
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                wrapMode: Text.Wrap
                text: qsTr("Gauge cannot read /proc on this machine.")
                color: theme.colors.red
            }

            Rectangle {
                objectName: "cpuCard"
                visible: backend.available
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredHeight: Math.round(320 * win.scale)
                radius: theme.radius
                color: theme.colors.dark_background
                border.width: 1
                border.color: theme.colors.selection

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: Math.round(16 * win.scale)
                    spacing: Math.round(10 * win.scale)

                    RowLayout {
                        Layout.fillWidth: true

                        Label {
                            text: qsTr("CPU")
                            font.bold: true
                            font.pixelSize: Math.round(13 * win.scale)
                        }
                        Label {
                            text: qsTr("%Ln cores", "", backend.coreCount)
                            color: win.secondary
                            font.pixelSize: Math.round(11 * win.scale)
                        }
                        Item { Layout.fillWidth: true }
                        Label {
                            objectName: "cpuValue"
                            text: win.percent(backend.cpu)
                            color: win.loadColor(backend.cpu)
                            font.bold: true
                            font.pixelSize: Math.round(34 * win.scale)
                        }
                    }

                    Rectangle {
                        objectName: "cpuBar"
                        Layout.fillWidth: true
                        Layout.preferredHeight: Math.max(6, Math.round(8 * win.scale))
                        radius: Math.min(4, theme.radius)
                        color: theme.colors.selection

                        Rectangle {
                            width: parent.width * backend.cpu / 100
                            height: parent.height
                            radius: Math.min(4, theme.radius)
                            color: win.loadColor(backend.cpu)
                        }
                    }

                    // One bar per core, four to a row.
                    GridLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        columns: 4
                        columnSpacing: Math.round(8 * win.scale)
                        rowSpacing: Math.round(6 * win.scale)

                        Repeater {
                            model: backend.cores

                            delegate: ColumnLayout {
                                id: core
                                required property var modelData
                                required property int index
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                spacing: 2

                                Label {
                                    text: core.index
                                    color: win.secondary
                                    font.pixelSize: Math.max(8, Math.round(9 * win.scale))
                                }
                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    radius: Math.min(3, theme.radius)
                                    color: theme.colors.selection

                                    Rectangle {
                                        width: parent.width * core.modelData / 100
                                        height: parent.height
                                        radius: Math.min(3, theme.radius)
                                        color: win.loadColor(core.modelData)
                                    }
                                }
                            }
                        }
                    }
                }
            }

            RowLayout {
                visible: backend.available
                Layout.fillWidth: true
                Layout.preferredHeight: Math.round(200 * win.scale)
                spacing: Math.round(14 * win.scale)

                Rectangle {
                    objectName: "memoryCard"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: theme.radius
                    color: theme.colors.dark_background
                    border.width: 1
                    border.color: theme.colors.selection

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: Math.round(16 * win.scale)
                        spacing: Math.round(8 * win.scale)

                        RowLayout {
                            Layout.fillWidth: true

                            Label {
                                text: qsTr("Memory")
                                font.bold: true
                                font.pixelSize: Math.round(13 * win.scale)
                            }
                            Item { Layout.fillWidth: true }
                            Label {
                                objectName: "memoryValue"
                                text: win.percent(backend.memory)
                                color: win.loadColor(backend.memory)
                                font.bold: true
                                font.pixelSize: Math.round(26 * win.scale)
                            }
                        }

                        Label {
                            objectName: "memoryDetail"
                            Layout.fillWidth: true
                            text: win.bytes(backend.memoryUsed) + " / " + win.bytes(backend.memoryTotal)
                            color: win.secondary
                            font.pixelSize: Math.round(11 * win.scale)
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: Math.max(6, Math.round(8 * win.scale))
                            radius: Math.min(4, theme.radius)
                            color: theme.colors.selection

                            Rectangle {
                                width: parent.width * backend.memory / 100
                                height: parent.height
                                radius: Math.min(4, theme.radius)
                                color: win.loadColor(backend.memory)
                            }
                        }

                        Item { Layout.fillHeight: true }

                        RowLayout {
                            Layout.fillWidth: true

                            Label {
                                text: qsTr("Swap")
                                font.pixelSize: Math.round(11 * win.scale)
                                color: win.secondary
                            }
                            Item { Layout.fillWidth: true }
                            Label {
                                objectName: "swapValue"
                                text: win.percent(backend.swap)
                                font.pixelSize: Math.round(11 * win.scale)
                                color: win.secondary
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: Math.max(4, Math.round(5 * win.scale))
                            radius: Math.min(4, theme.radius)
                            color: theme.colors.selection

                            Rectangle {
                                width: parent.width * backend.swap / 100
                                height: parent.height
                                radius: Math.min(4, theme.radius)
                                color: theme.colors.magenta
                            }
                        }
                    }
                }

                Rectangle {
                    objectName: "networkCard"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: theme.radius
                    color: theme.colors.dark_background
                    border.width: 1
                    border.color: theme.colors.selection

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: Math.round(16 * win.scale)
                        spacing: Math.round(8 * win.scale)

                        Label {
                            text: qsTr("Network")
                            font.bold: true
                            font.pixelSize: Math.round(13 * win.scale)
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Math.round(8 * win.scale)

                            Label {
                                text: "↓"
                                color: theme.colors.green
                                font.pixelSize: Math.round(20 * win.scale)
                            }
                            Label {
                                objectName: "rxValue"
                                text: win.bytes(backend.rx) + "/s"
                                color: theme.colors.green
                                font.bold: true
                                font.pixelSize: Math.round(22 * win.scale)
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Math.round(8 * win.scale)

                            Label {
                                text: "↑"
                                color: theme.colors.cyan
                                font.pixelSize: Math.round(20 * win.scale)
                            }
                            Label {
                                objectName: "txValue"
                                text: win.bytes(backend.tx) + "/s"
                                color: theme.colors.cyan
                                font.bold: true
                                font.pixelSize: Math.round(22 * win.scale)
                            }
                        }

                        Item { Layout.fillHeight: true }

                        Label {
                            objectName: "networkTotal"
                            Layout.fillWidth: true
                            text: qsTr("Total") + " ↓ " + win.bytes(backend.rxTotal) + " · ↑ " + win.bytes(backend.txTotal)
                            color: win.secondary
                            font.pixelSize: Math.round(11 * win.scale)
                            elide: Text.ElideRight
                        }
                    }
                }
            }

            Label {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: qsTr("Space pause · R refresh · ? shortcuts · Q quit")
                color: win.secondary
                font.pixelSize: Math.round(11 * win.scale)
            }
        }
    }

    Popup {
        id: help
        objectName: "help"
        anchors.centerIn: Overlay.overlay
        modal: true
        focus: true
        padding: 24
        background: Rectangle {
            color: theme.background
            border.color: theme.colors.selection
            radius: theme.radius
        }

        ColumnLayout {
            spacing: 8
            // A popup is not an Item and doesn't inherit the window's
            // mirroring, so its content opts in.
            LayoutMirroring.enabled: win.rightToLeft
            LayoutMirroring.childrenInherit: true

            Repeater {
                model: [
                    { keys: "Space", action: qsTr("Pause or resume the readings") },
                    { keys: "R", action: qsTr("Read again now") },
                    { keys: "?", action: qsTr("Show or hide the shortcuts") },
                    { keys: "Q", action: qsTr("Quit") }
                ]
                delegate: RowLayout {
                    required property var modelData
                    spacing: 24

                    Label {
                        Layout.preferredWidth: 64
                        text: modelData.keys
                        color: theme.accent
                        font.bold: true
                    }
                    Label { text: modelData.action }
                }
            }
        }
    }
}