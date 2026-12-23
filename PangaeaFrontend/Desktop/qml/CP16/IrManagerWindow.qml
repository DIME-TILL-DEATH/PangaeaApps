import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Controls.impl 2.15
import QtQuick.Layouts 1.15
import QtQuick.Window 2.15
import QtQuick.Dialogs
import QtCore

import StyleSettings 1.0

import Layouts
import Elements 1.0

import PangaeaFrontend
import PangaeaBackend

Window{
    id: _root

    width: 300
    height: 500

    property string dstIrPath: (_bar.currentIndex === 0) ? "ir_library/"
                                                         : "bank_" + UiCore.currentDevice.bank + "/preset_" + UiCore.currentDevice.preset+ "/"

    // signal uploadFileReq();

    property CPModern cpmodern: UiCore.currentDevice as CPModern


    title: qsTr("IR management")

    Rectangle{

        width: parent.width
        height: parent.height

        enabled: UiCore.currentDevice.presetManager.currentState === PresetState.Idle
        opacity: enabled ? 1 : 0.5

        color: Style.currentTheme.mainEnabledColor

        Column{
            width: parent.width*0.95
            height: parent.height// - _dialogButtonBox.height

            anchors.horizontalCenter: parent.horizontalCenter

            spacing: parent.height * 0.01

            Button{
                width: parent.width * 0.9
                height: parent.height * 0.07

                anchors.horizontalCenter: parent.horizontalCenter

                text: qsTr("UPLOAD IR")

                onClicked: {
                    // uploadFileReq();
                    irFileDialog.open();
                }
            }

            ListView{
                id: _irListView

                width: parent.width * 0.9
                height: parent.height * 0.7

                property var draggingItem

                anchors.horizontalCenter: parent.horizontalCenter

                model: (_bar.currentIndex === 0) ? UiCore.currentDevice.irsInLibrary
                                                 : UiCore.currentDevice.irsInFolder

                boundsBehavior: Flickable.StopAtBounds
                // clip: true

                ScrollBar.vertical: ScrollBar{
                    active: true
                    visible: true
                }

                spacing: 4

                snapMode: ListView.SnapToItem

                property int irCurrentIndex: -1

                delegate: Rectangle{
                    id: _item

                    width: ListView.view.width
                    height: ListView.view.height/25

                    property var irFile: modelData

                    color: Drag.active ? "#805B5B5B" : "transparent"
                    radius: 5
                    border.color: Style.currentTheme.textEnabled
                    border.width: Drag.active ? 1 : 0

                    MText{
                        text: modelData.irName

                        anchors.fill: parent

                        font.pixelSize: _item.height

                        color: isCurrentIr() ? Style.currentTheme.highlightColor : Style.currentTheme.textEnabled

                        elide: Text.ElideMiddle

                        horizontalAlignment: Qt.AlignHCenter
                        verticalAlignment: Qt.AlignVCenter
                    }

                    MouseArea{
                        id: _mouseAreaDrag

                        anchors.fill: parent

                        drag.target: _item
                        drag.axis: Drag.XAndYAxis
                        // drag.minimumY: 2
                        // drag.maximumY: _listConfig.y + _listConfig.height + _rectDelete.height

                        onClicked: {
                            UiCore.currentDevice.currentIrFile = modelData
                        }

                        onReleased: _item.Drag.drop()
                    }

                    Drag.active: _mouseAreaDrag.drag.active
                    Drag.source: _item
                    Drag.hotSpot.x: width / 2
                    Drag.hotSpot.y: height / 2

                    states: State {
                            when: _mouseAreaDrag.drag.active
                            ParentChange {
                                target: _item
                                parent: _irListView
                            }

                            AnchorChanges {
                                target: _item
                                anchors.horizontalCenter: undefined
                                anchors.verticalCenter: undefined
                            }
                        }

                    function isCurrentIr()
                    {
                        if((_bar.currentIndex === 1) & UiCore.currentDevice.currentIrFile.irLinkPath === "")
                        {
                            return (UiCore.currentDevice.currentIrFile.irName.indexOf(modelData.irName) !== -1)
                        }
                        else
                        {
                            return (UiCore.currentDevice.currentIrFile.irName === modelData.irName) & (UiCore.currentDevice.currentIrFile.irLinkPath === modelData.irLinkPath)
                        }
                    }

                    Drag.onActiveChanged: {
                        if(Drag.active) _irListView.draggingItem = _item
                        else _irListView.draggingItem = undefined
                    }
                }

                function updateIrIndexes(){
                    _irListView.irCurrentIndex = -1

                    for(let i=0; i<_irListView.count; i++){
                        let delegate = _irListView.itemAtIndex(i)
                        if(delegate)
                            if((delegate).isCurrentIr()) _irListView.irCurrentIndex = i
                    }
                }

                Shortcut {
                    sequence: "Up"
                    onActivated: {
                        if(_irListView.irCurrentIndex !== -1 && _irListView.irCurrentIndex > 0){
                            _irListView.irCurrentIndex--;
                            let irName = _irListView.model[_irListView.irCurrentIndex]
                            _irListView.positionViewAtIndex(_irListView.irCurrentIndex, ListView.Center)
                            _root.cpmodern.currentIrFile = irName
                        }

                    }
                }

                Shortcut {
                    sequence: "Down"
                    onActivated: {
                        if(_irListView.irCurrentIndex !== -1 && _irListView.irCurrentIndex < _irListView.count){
                            _irListView.irCurrentIndex++;
                            var irName = _irListView.model[_irListView.irCurrentIndex]
                            _irListView.positionViewAtIndex(_irListView.irCurrentIndex, ListView.Center)
                            _root.cpmodern.currentIrFile = irName
                        }

                    }
                }

                onModelChanged: {
                    updateIrIndexes()
                }

                Connections{
                    target: _root.cpmodern
                    function onIrsListChanged() {
                        _irListView.updateIrIndexes()
                    }

                    function onCurrentIrFileChanged(){
                        _irListView.updateIrIndexes()
                    }
                }
            }

            Rectangle{
                width: parent.width
                height: _root.height * 0.07

                border.width: 1
                border.color: Style.currentTheme.borderOn

                // color: _dropDelete.containsDrag ? "#60FFFFFF" : "transparent"

                color: _dropDelete.containsDrag ? "#90FFFFFF"
                                                : (_irListView.draggingItem ? "#90000fff" : "transparent")

                ColorImage
                {
                    id: _scanImg
                    source: "qrc:/Images/bin.svg"

                    anchors.centerIn: parent

                    height: parent.height * 0.5

                    fillMode: Image.PreserveAspectFit

                    color: Style.currentTheme.borderOn
                }

                DropArea{
                    id: _dropDelete

                    anchors.fill: parent

                    onDropped: function (drag){
                        UiCore.currentDevice.deleteIrFile((drag.source as Item).irFile);
                    }
                }
            }

            TabBar{
                id: _bar

                width: parent.width
                height: parent.height * 0.07

                currentIndex: 0

                TabButton {
                    height: parent.height
                    anchors.top: parent.top
                    text: qsTr("Library")
                 }
                 TabButton {
                     height: parent.height
                     anchors.top: parent.top
                     text: qsTr("Preset folder")
                 }
            }
        }
    }

    FileDialog
    {
        id: irFileDialog

        title: qsTr("Select IR")
        nameFilters: [ "Wav files (*.wav)" ]

        fileMode: FileDialog.OpenFiles

        onAccepted:
        {
            UiCore.currentDevice.escImpulse();
            UiCore.uploadIr(selectedFiles, _root.dstIrPath);
        }

        onRejected:
        {
            if(InterfaceManager.connectedInterface.connectionType === DeviceConnectionType.USB)
                UiCore.currentDevice.escImpulse()
        }

        onSelectedFileChanged:
        {
            if(InterfaceManager.connectedInterface.connectionType === DeviceConnectionType.USB){
                UiCore.currentDevice.previewIr(irFileDialog.currentFile);
            }
        }

        Settings
        {
            category: "Current_folder"
            property alias curFolder: irFileDialog.currentFolder
        }
    }
    DialogCheckBox{
        id: msgIncorretIR

        chkBoxText: qsTr("Always convert WAV")

        anchors.centerIn: Overlay.overlay

        width: _root.width * 0.9
        height: _root.height/1.5


        onAccepted: {
            UiCore.convertAndUploadIr();
            UiSettings.saveSetting("auto_convert_wav", msgIncorretIR.checked)
        }
    }

    DialogCheckBox{
        id: _msgTrimFileDialog

        chkBoxText: qsTr("Always trim")

        anchors.centerIn: Overlay.overlay

        width: _root.width * 0.9
        height: _root.height/1.5

        property string srcPath
        property string dstPath

        onAccepted: {
            UiCore.currentDevice.startIrUpload(srcPath, dstPath, true);
            UiSettings.saveSetting("auto_trim_wav", _msgTrimFileDialog.checked)
        }

        onRejected: {
            UiCore.currentDevice.startIrUpload(srcPath, dstPath, false);
        }
    }

    MessageDialog
    {
        id: _msgInfo

        title: qsTr("File already on device")

        onAccepted: {
            UiCore.impulseUploaded();
        }
    }

    MessageDialog
    {
        id: _msgIrConversionError
        title: qsTr("IR conversion failed")
        buttons: MessageDialog.Ok
    }

    Connections{
        target: UiCore.currentDevice

        function onSgDeviceError(type, description, params)
        {
            switch(type)
            {
                case DeviceErrorType.IrFormatNotSupported:
                {
                    msgIncorretIR.text = qsTr("Pangaea doesn't support this wav format:") + "\n" +
                                         description + "\n" +
                                         qsTr("Do you want to convert it before upload?")
                    msgIncorretIR.open();
                    break;
                }

                case DeviceErrorType.FileExists:
                {
                    _msgInfo.text = qsTr("File ") + params + qsTr(" already on device.")
                    _msgInfo.open();
                    break;
                }
            }
        }
    }

    Connections
    {
        target: UiCore

        function onSgIrConversionFailed(message)
        {
            _msgIrConversionError.text = message;
            _msgIrConversionError.open();
        }

        function onSgUiMessage(type, message, messageParams)
        {
            if(type === UiMessageType.PROPOSE_IR_TRIM)
            {
                _msgTrimFileDialog.text = qsTr("The length of the selected file is greater than what is used when processing the signal. Would you like to trim impulse to speed up uploading and save space in device memory?")
                _msgTrimFileDialog.srcPath = messageParams[1]
                _msgTrimFileDialog.dstPath = messageParams[2]
                _msgTrimFileDialog.open()
            }
        }

    }
}
