import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import QtQuick.Window
import QtCore
import PangaeaFrontend

ApplicationWindow {
    id: root

    width: 760
    height: 560
    minimumWidth: 640
    minimumHeight: 480
    visible: false
    title: qsTr("IR converter")

    property var converter: UiCore.irBatchConverter
    property int fileCount: 0
    property int fileOkCount: 0
    property int fileFailedCount: 0
    property string failureDetails: ""

    Settings {
        category: "IrBatchConverter"
        property alias sourceFolder: fileDialog.currentFolder
        property alias destinationFolder: folderDialog.currentFolder
        property alias filePrefix: prefixField.text
        property alias fileSuffix: suffixField.text
    }

    // QML's url values are JavaScript strings, not QUrl instances. Convert the
    // file URL explicitly instead of calling the C++ QUrl::toLocalFile() method.
    function localFilePath(url) {
        let value = String(url);
        if (!value.startsWith("file://"))
            return "";

        value = decodeURIComponent(value.substring("file://".length));
        if (Qt.platform.os === "windows" && /^\/[A-Za-z]:\//.test(value))
            value = value.substring(1);
        return value;
    }

    function addSelectedFiles(urls) {
        for (let i = 0; i < urls.length; ++i) {
            const path = localFilePath(urls[i]);
            if (!path.length)
                continue;

            let exists = false;
            for (let j = 0; j < sourceModel.count; ++j) {
                if (sourceModel.get(j).filePath === path) {
                    exists = true;
                    break;
                }
            }

            if (!exists) {
                const parts = path.split(/[\\\\/]/);
                sourceModel.append({
                    filePath: path,
                    fileName: parts[parts.length - 1]
                });
            }
        }
        fileCount = sourceModel.count;
    }

    Component.onCompleted: {
        converter.prepareDefaultDestination();
        const savedDestination = localFilePath(folderDialog.currentFolder);
        destinationField.text = savedDestination.length
            ? savedDestination : converter.defaultDestinationPath;
    }

    onClosing: function(close) {
        if (converter.busy) {
            converter.cancel();
            close.accepted = false;
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        RowLayout {
            Layout.fillWidth: true

            Label {
                text: qsTr("Input WAV files")
                font.bold: true
            }

            Item { Layout.fillWidth: true }

            Button {
                text: qsTr("Add files…")
                enabled: !converter.busy
                onClicked: fileDialog.open()
            }

            Button {
                text: qsTr("Clear")
                enabled: !converter.busy && sourceModel.count > 0
                onClicked: {
                    sourceModel.clear();
                    fileCount = 0;
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 180
            color: palette.base
            border.color: palette.mid
            radius: 4

            ListView {
                anchors.fill: parent
                anchors.margins: 6
                clip: true
                model: ListModel { id: sourceModel }

                delegate: ItemDelegate {
                    width: ListView.view.width
                    height: 32
                    text: fileName
                    ToolTip.visible: hovered
                    ToolTip.text: filePath
                }

                ScrollBar.vertical: ScrollBar {}
            }

            Label {
                anchors.centerIn: parent
                visible: sourceModel.count === 0
                text: qsTr("No WAV files selected")
                color: palette.placeholderText
            }
        }

        RowLayout {
            Layout.fillWidth: true

            Label { text: qsTr("Destination"); Layout.preferredWidth: 90 }

            TextField {
                id: destinationField
                Layout.fillWidth: true
                placeholderText: qsTr("Output folder")
                selectByMouse: true
            }

            Button {
                text: qsTr("Browse…")
                enabled: !converter.busy
                onClicked: folderDialog.open()
            }
        }

        RowLayout {
            Layout.fillWidth: true

            Label { text: qsTr("Prefix") }
            TextField {
                id: prefixField
                Layout.preferredWidth: 90
                text: "_"
                enabled: !converter.busy
            }

            Label { text: qsTr("Suffix") }
            TextField {
                id: suffixField
                Layout.preferredWidth: 90
                text: "_"
                enabled: !converter.busy
            }

            Item { Layout.fillWidth: true }

            Label {
                text: qsTr("Mono · 48 kHz · signed 24-bit PCM")
                color: palette.placeholderText
            }
        }

        RowLayout {
            Layout.fillWidth: true

            Button {
                text: qsTr("Start conversion")
                enabled: sourceModel.count > 0 && !converter.busy
                onClicked: {
                    const files = [];
                    for (let i = 0; i < sourceModel.count; ++i)
                        files.push(sourceModel.get(i).filePath);

                    fileCount = files.length;
                    fileOkCount = 0;
                    fileFailedCount = 0;
                    failureDetails = "";
                    progress.value = 0;
                    converter.startConvert(files, destinationField.text,
                                           prefixField.text, suffixField.text);
                }
            }

            Button {
                text: qsTr("Cancel")
                visible: converter.busy
                onClicked: converter.cancel()
            }
        }

        ProgressBar {
            id: progress
            Layout.fillWidth: true
            from: 0
            to: Math.max(1, fileCount)
            value: 0
        }

        Label {
            Layout.fillWidth: true
            text: converter.busy
                ? qsTr("Processed %1 of %2…").arg(progress.value).arg(fileCount)
                : qsTr("Converted: %1 · Failed: %2 · Not processed: %3")
                    .arg(fileOkCount).arg(fileFailedCount)
                    .arg(fileCount - fileOkCount - fileFailedCount)
            color: palette.placeholderText
            wrapMode: Text.Wrap
        }
    }

    FileDialog {
        id: fileDialog
        currentFolder: converter.defaultDestinationUrl
        fileMode: FileDialog.OpenFiles
        nameFilters: [qsTr("WAV files (*.wav *.WAV)")]
        onAccepted: root.addSelectedFiles(selectedFiles)
    }

    FolderDialog {
        id: folderDialog
        currentFolder: converter.defaultDestinationUrl
        onAccepted: destinationField.text = root.localFilePath(currentFolder)
    }

    MessageDialog {
        id: resultDialog
        title: qsTr("Conversion finished")
        buttons: MessageDialog.Ok
        text: qsTr("Converted: %1\\nFailed: %2\\nNot processed: %3")
            .arg(fileOkCount).arg(fileFailedCount)
            .arg(fileCount - fileOkCount - fileFailedCount)
            + (failureDetails.length ? "\\n\\n" + failureDetails : "")
    }

    MessageDialog {
        id: errorDialog
        title: qsTr("IR converter")
        buttons: MessageDialog.Ok
    }

    Connections {
        target: converter

        function onSgFileConverted(sourcePath, outputPath) {
            ++fileOkCount;
            progress.value = fileOkCount + fileFailedCount;
        }

        function onSgFileFailed(sourcePath, reason) {
            ++fileFailedCount;
            progress.value = fileOkCount + fileFailedCount;
            failureDetails += sourcePath.split(/[\\\\/]/).pop() + ": " + reason + "\\n";
        }

        function onSgOperationFinished() {
            resultDialog.open();
        }

        function onSgError(message) {
            errorDialog.text = message;
            errorDialog.open();
        }
    }
}
