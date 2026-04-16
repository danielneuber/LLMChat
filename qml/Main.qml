import QtQuick
import QtQuick.Controls
import QtQuick.Window

import LlmHMIChat 1.0

ApplicationWindow
{
    id: root

    visible: true
    width: 600
    height: 480

    ChatView
    {
        id: chatView

        anchors.fill: parent
        anchors.margins: 16

        engine: LlmEngine
        autocompleteEngine: LlmAutocompleteEngine
    }
}
