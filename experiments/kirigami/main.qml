import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import com.kdab.cxx_qt.demo 1.0

Kirigami.ApplicationWindow {
    id: root
    visible: true
    width: 360
    height: 360
    title: "Options d’alimentation · Prototype"

    readonly property MyObject rustModel: MyObject { number: -1 }

    ColumnLayout {
        anchors.fill: parent

        Label {
            text: "Choisissez une action pour cette session."
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            Accessible.name: "Actions d’alimentation"
            currentIndex: -1
            activeFocusOnTab: true
            model: ["Éteindre", "Redémarrer", "Mettre en veille", "Mettre en veille prolongée",
                    "Verrouiller", "Fermer la session"]

            delegate: ItemDelegate {
                required property int index
                required property string modelData
                width: list.width
                text: modelData
                highlighted: list.currentIndex === index
                onClicked: list.currentIndex = index
            }

            onCurrentIndexChanged: root.rustModel.number = currentIndex
            Keys.onReturnPressed: if (root.rustModel.number >= 0) Qt.quit()
        }

        RowLayout {
            Button {
                text: "Valider"
                enabled: root.rustModel.number >= 0
                onClicked: Qt.quit()
            }
            Button {
                id: cancel
                text: "Annuler"
                onClicked: Qt.quit()
            }
        }
    }

    Shortcut {
        sequence: "Escape"
        onActivated: Qt.quit()
    }
    Component.onCompleted: Qt.callLater(() => cancel.forceActiveFocus())
}
