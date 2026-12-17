pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Templates as T

import Rask.Controls
import Rask.Platform
import Rask.Window

import Kode.Sdk
import Konsoll.Terminal
import KodePlugins.Konsoll

// The Terminal page, a panel page (at the bottom unless moved): the window's
// folder's terminals as tabs, + for a new one; the one shown in Konsoll's
// view, in the editor's font. Made while shown: the terminals run on.
Item {
    id: page

    // The window's, from Kode.
    property url folder

    readonly property TerminalTabs tabs: Terminals.at(page.folder)
    property string cursorSetting: String(page.Plugin.setting("cursorShape"))
    property bool cursorBlink: page.Plugin.setting("cursorBlink") === true

    function startIfNone() {
        if (page.tabs.count === 0)
            page.tabs.add();
    }

    function showUp() {
        page.startIfNone();
        page.tabs.askFocus();
    }

    // Shown: the focus in its terminal, one started when there is none, as a
    // terminal's panel does — once Kode has given the page its folder (a
    // binding set after the page is made).
    Component.onCompleted: Qt.callLater(page.showUp)
    onTabsChanged: Qt.callLater(page.startIfNone)

    // The last one closed (or its shell exited): the panel hides, as VS Code's.
    Connections {
        function onCountChanged() {
            if (page.tabs.count === 0)
                page.Plugin.hidePage("TerminalPage", page.folder);
        }

        target: page.tabs
    }

    Connections {
        function onSettingChanged(key: string) {
            if (key === "cursorShape")
                page.cursorSetting = String(page.Plugin.setting("cursorShape"));
            else if (key === "cursorBlink")
                page.cursorBlink = page.Plugin.setting("cursorBlink") === true;
        }

        target: page.Plugin
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.topMargin: 5
        spacing: 2

        // The tabs, then a new one.
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 6
            Layout.rightMargin: 6
            spacing: 6

            ListView {
                id: tabBar

                Layout.fillWidth: true
                Layout.preferredHeight: 26
                orientation: ListView.Horizontal
                spacing: 2
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                model: page.tabs
                currentIndex: page.tabs.current
                highlightMoveDuration: 0

                // Kode's tabs (as the Agent page's): the title edge to edge; × at the left (the current one's, else on hover), as
                // macOS's, the title cut short beside it.
                delegate: T.AbstractButton {
                    id: tab

                    required property int index
                    required property string title

                    readonly property bool current: tab.index === page.tabs.current

                    width: Math.min(180, Math.max(80, titleLabel.implicitWidth + 18))
                    height: tabBar.height
                    hoverEnabled: true
                    // The focus to its terminal, ready for typing: the tab never keeps it.
                    focusPolicy: Qt.NoFocus
                    onClicked: {
                        page.tabs.current = tab.index;
                        page.tabs.askFocus();
                    }

                    background: GlassSurface {
                        radius: 7
                        // The current tab denser, washed with the accent, as Rask's TabStripButton.
                        density: tab.current ? 1.3 : 1
                        tint: SystemColors.controlAccent
                        tintStrength: tab.current ? 0.15 : 0
                        borderColor: tab.current ? Qt.alpha(SystemColors.controlAccent, 0.5) : Qt.alpha(SystemColors.label, tabHover.hovered ? 0.18 : 0.10)
                    }

                    // Over the × too: a handler is not blocked by the button.
                    HoverHandler {
                        id: tabHover
                    }
                    contentItem: Item {
                        RowLayout {
                            id: tabRow

                            anchors.fill: parent
                            anchors.leftMargin: closeButton.visible ? 3 : 9
                            anchors.rightMargin: 9
                            spacing: 4

                            T.AbstractButton {
                                id: closeButton

                                implicitWidth: 20
                                implicitHeight: 20
                                visible: tab.current || tabHover.hovered
                                hoverEnabled: true
                                focusPolicy: Qt.NoFocus
                                onClicked: {
                                    page.tabs.close(tab.index);
                                    page.tabs.askFocus();
                                }

                                background: Rectangle {
                                    radius: 5
                                    color: closeButton.hovered ? Qt.alpha(SystemColors.label, closeButton.down ? 0.18 : 0.12) : "transparent"
                                }
                                // The ×, two strokes: crisp at any scale (an SF Symbol is not square).
                                contentItem: Item {
                                    Repeater {
                                        model: [45, -45]

                                        Rectangle {
                                            required property int modelData

                                            anchors.centerIn: parent
                                            width: 9
                                            height: 1.5
                                            radius: 0.75
                                            rotation: modelData
                                            color: SystemColors.secondaryLabel
                                        }
                                    }
                                }

                                HelpTag {
                                    text: qsTr("Close Terminal")
                                }
                            }
                            Label {
                                id: titleLabel

                                Layout.fillWidth: true
                                text: tab.title
                                elide: Text.ElideRight
                                horizontalAlignment: Text.AlignHCenter
                                font.pixelSize: 11
                                color: tab.current ? SystemColors.label : SystemColors.secondaryLabel
                            }
                        }
                    }

                    HelpTag {
                        text: tab.title
                    }
                }
            }
            BarButton {
                icon.name: "plus"
                toolTip: qsTr("New Terminal")
                onClicked: {
                    page.tabs.add();
                    page.tabs.askFocus();
                }
            }
        }

        Label {
            Layout.fillWidth: true
            Layout.leftMargin: 12
            Layout.rightMargin: 12
            visible: page.tabs.error !== ""
            text: page.tabs.error
            wrapMode: Text.Wrap
            font.pixelSize: 11
            color: Appearance.dark ? "#ff453a" : "#ff3b30"
        }

        // The terminal shown; only its view is made.
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            Repeater {
                model: page.tabs

                delegate: Loader {
                    id: slot

                    required property int index
                    required property QtObject backend

                    anchors.fill: parent
                    active: slot.index === page.tabs.current

                    sourceComponent: FocusScope {
                        id: scope

                        function takeFocusIfAsked() {
                            if (page.tabs.takeFocus())
                                scope.forceActiveFocus();
                        }

                        Component.onCompleted: Qt.callLater(scope.takeFocusIfAsked)

                        Connections {
                            function onFocusAskedChanged() {
                                scope.takeFocusIfAsked();
                            }

                            target: page.tabs
                        }

                        TerminalView {
                            id: view

                            anchors.fill: parent
                            session: slot.backend as TerminalBackend
                            active: scope.activeFocus
                            terminalFont: Qt.font({
                                family: Workspace.editorFontFamily,
                                pointSize: Workspace.editorFontSize
                            })
                            cursorShape: page.cursorSetting === "underline" ? 1 : page.cursorSetting === "bar" ? 2 : 0
                            cursorBlink: page.cursorBlink

                            onActivateRequested: scope.forceActiveFocus()
                            onContextMenuRequested: (x, y) => contextMenu.popup(x, y)
                        }

                        // ⌃D, ⌃I, ⌥ and the F-keys to the shell before Kode's menus.
                        TerminalKeys {
                            target: view.inputItem
                        }

                        Menu {
                            id: contextMenu

                            popupType: Popup.Native

                            MenuItem {
                                text: qsTr("Copy")
                                enabled: view.session?.selectionActive ?? false
                                onTriggered: view.session.copySelection()
                            }
                            MenuItem {
                                text: qsTr("Paste")
                                onTriggered: view.session.paste()
                            }
                            MenuItem {
                                text: qsTr("Select All")
                                onTriggered: view.session.selectAll()
                            }
                            MenuSeparator {}
                            MenuItem {
                                text: qsTr("Find…")
                                onTriggered: {
                                    scope.forceActiveFocus();
                                    view.openSearch();
                                }
                            }
                            MenuItem {
                                text: qsTr("Clear Buffer")
                                onTriggered: view.session.clearBuffer()
                            }
                            MenuSeparator {}
                            MenuItem {
                                text: qsTr("Close Terminal")
                                onTriggered: page.tabs.close(slot.index)
                            }
                        }
                    }
                }
            }
        }
    }
}
