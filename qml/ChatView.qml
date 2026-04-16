import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item
{
    id: root

    required property var engine
    required property var autocompleteEngine

    ColumnLayout
    {
        anchors.fill: parent
        anchors.margins: 16

        // Chat-Verlauf
        ListView
        {
            id: chatList

            Layout.fillWidth: true
            Layout.fillHeight: true

            model: ListModel { id: chatModel }
            spacing: 12
            clip: true

            ScrollBar.vertical: ScrollBar
            {
                id: chatScrollBar
                policy: ScrollBar.AsNeeded
            }

            delegate: Rectangle
            {
                width: chatList.width * 0.75 - chatScrollBar.width
                anchors.right: model.isUser ? parent?.right : undefined
                anchors.left: model.isUser ? undefined : parent?.left
                color: model.isUser ? "#DCF8C6" : "#FFFFFF"
                radius: 12
                border.color: "#E0E0E0"
                implicitHeight: msgText.implicitHeight + 24

                Text
                {
                    id: msgText
                    anchors.fill: parent
                    anchors.margins: 12
                    text: model.content
                    wrapMode: Text.Wrap
                    font.pixelSize: 14
                }
            }

            onCountChanged: positionViewAtEnd()
        }

        // Eingabezeile
        RowLayout
        {
            Layout.fillWidth: true
            spacing: 8

            AutocompleteField
            {
                id: inputField

                engine: root.autocompleteEngine

                Layout.fillWidth: true
                placeholderText: "Nachricht eingeben..."
                enabled: !root.engine.busy
                onAccepted: sendButton.clicked()
            }

            Button
            {
                id: sendButton

                text: root.engine.busy ? "Stopp" : "Senden"
                onClicked:
                {
                    if (root.engine.busy)
                    {
                        root.engine.abort()
                    }
                    else if (inputField.text.trim() !== "")
                    {
                        let msg = inputField.text.trim()
                        chatModel.append({
                            content: msg,
                            isUser: true
                        })
                        chatModel.append({
                            content: "",
                            isUser: false
                        })
                        root.engine.send(msg)
                        inputField.clear()
                    }
                }
            }
        }

        // Ladeanzeige
        BusyIndicator
        {
            Layout.alignment: Qt.AlignHCenter
            running: root.engine.busy
            visible: running
        }
    }

    Connections
    {
        target: root.engine
        function onTokenGenerated(token)
        {
            let idx = chatModel.count - 1
            let current = chatModel.get(idx).content
            chatModel.setProperty(idx, "content", current + token)
            chatList.positionViewAtEnd()
        }
    }
}
