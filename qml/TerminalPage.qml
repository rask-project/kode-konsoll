pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl
import QtQuick.Layouts
import QtQuick.Templates as T

import Rask.Controls
import Rask.Platform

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

    // Shown with none: one starts, as a terminal's panel does.
    Component.onCompleted: {
        if (page.tabs.count === 0)
            page.tabs.add();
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
        anchors.topMargin: 6
        spacing: 4

        // The tabs, then a new one.
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 8
            Layout.rightMargin: 8
            spacing: 2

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

                delegate: T.AbstractButton {
                    id: tab

                    required property int index
                    required property string title

                    readonly property bool current: tab.index === page.tabs.current

                    width: Math.min(180, Math.max(72, tabRow.implicitWidth + 16))
                    height: 26
                    hoverEnabled: true
                    onClicked: page.tabs.current = tab.index

                    background: Rectangle {
                        radius: 7
                        color: tab.current ? Qt.alpha(SystemColors.label, 0.12) : tab.hovered ? Qt.alpha(SystemColors.label, 0.06) : "transparent"
                    }
                    contentItem: Item {
                        RowLayout {
                            id: tabRow

                            anchors.fill: parent
                            anchors.leftMargin: 8
                            anchors.rightMargin: 4
                            spacing: 5

                            IconImage {
                                name: "apple.terminal"
                                sourceSize.width: 12
                                sourceSize.height: 12
                                color: tab.current ? SystemColors.label : SystemColors.secondaryLabel
                            }
                            Label {
                                Layout.fillWidth: true
                                text: tab.title
                                elide: Text.ElideRight
                                font.pixelSize: 11
                                color: tab.current ? SystemColors.label : SystemColors.secondaryLabel
                            }
                            T.AbstractButton {
                                id: closeButton

                                implicitWidth: 16
                                implicitHeight: 16
                                opacity: tab.hovered || tab.current ? 1 : 0
                                hoverEnabled: true
                                onClicked: page.tabs.close(tab.index)

                                background: Rectangle {
                                    radius: 4
                                    color: closeButton.hovered ? Qt.alpha(SystemColors.label, 0.12) : "transparent"
                                }
                                contentItem: Item {
                                    IconImage {
                                        anchors.centerIn: parent
                                        name: "xmark"
                                        sourceSize.width: 8
                                        sourceSize.height: 8
                                        color: SystemColors.secondaryLabel
                                    }
                                }

                                HelpTag {
                                    text: qsTr("Close Terminal")
                                }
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

            // None left (their shells exited): a new one on request.
            ColumnLayout {
                anchors.centerIn: parent
                visible: page.tabs.count === 0
                spacing: 10

                Label {
                    Layout.alignment: Qt.AlignHCenter
                    text: qsTr("No Terminal")
                    color: SystemColors.secondaryLabel
                }
                Button {
                    Layout.alignment: Qt.AlignHCenter
                    text: qsTr("New Terminal")
                    onClicked: {
                        page.tabs.add();
                        page.tabs.askFocus();
                    }
                }
            }
        }
    }
}
