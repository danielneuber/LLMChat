import QtQuick
import QtQuick.Controls

TextField
{
    id: field

    property string suggestion: ""
    property var engine // LlmEngine

    Timer
    {
        id: debounce
        interval: 1000
        onTriggered:
        {
            if (field.text.length > 3)
            {
                field.engine.send(field.text)
            }
        }
    }

    onTextEdited: debounce.restart()

    // Vorschlag als Ghost-Text
    Text
    {
        x: field.leftPadding + field.contentItem.contentWidth - field.contentItem.contentX
        // anchors.left: parent.left
        // anchors.bottom: parent.top
        // anchors.bottomMargin: 12
        text: field.suggestion
        color: "#999999"
        font: field.font
        clip: true
    }

    Connections
    {
        target: engine
        function onGenerationFinished(response)
        {
            console.log("Response: " + response)
            field.suggestion = response.split("\n")[0]
        }
    }

    Keys.onTabPressed:
    {
        if (suggestion !== "")
        {
            field.text += suggestion
            suggestion = ""
        }
    }
}
