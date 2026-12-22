#include "cp100fx.h"

#include <cstring>

#include <QDir>

#include "core.h"
#include "eqband.h"
#include "irworker.h"
#include "systemsettingsfx.h"
#include "controllerfx.h"

Cp100fx::Cp100fx(Core *parent, Modification modification)
    : AbstractDevice{parent},
    m_modification{modification}
{
    using namespace std::placeholders;

    switch(m_modification)
    {
        case MONO_MOD: m_minimalFirmware = Firmware("2.01.05", DeviceType::CP100FX, FirmwareType::DeviceInternal, ""); break;
        case STEREO_MOD: m_minimalFirmware = Firmware("2.01.05", DeviceType::CP100FX_S, FirmwareType::DeviceInternal, ""); break;
    }

    m_parser.addCommandHandler("amtver", std::bind(&Cp100fx::amtVerCommHandler, this, _1, _2, _3));

    m_parser.addCommandHandler("sys_settings", std::bind(&Cp100fx::sysSettingsCommHandler, this, _1, _2, _3));
    m_parser.addCommandHandler("state", std::bind(&Cp100fx::stateCommHandler, this, _1, _2, _3));

    m_parser.addCommandHandler("ls", std::bind(&Cp100fx::lsCommHandler, this, _1, _2, _3));
    m_parser.addCommandHandler("cd", std::bind(&Cp100fx::cdCommHandler, this, _1, _2, _3));

    m_parser.addCommandHandler("ir", std::bind(&Cp100fx::irCommHandler, this, _1, _2, _3));
    m_parser.addCommandHandler("upload", std::bind(&Cp100fx::uploadCommHandler, this, _1, _2, _3));

    m_parser.addCommandHandler("psave", std::bind(&Cp100fx::ackPresetSavedCommHandler, this, _1, _2, _3));
    m_parser.addCommandHandler("pchange", std::bind(&Cp100fx::ackPresetChangeCommHandler, this, _1, _2, _3));
    m_parser.addCommandHandler("plist", std::bind(&Cp100fx::plistCommHandler, this, _1, _2, _3));
    m_parser.addCommandHandler("pbrief", std::bind(&Cp100fx::pbriefCommHandler, this, _1, _2, _3));
    m_parser.addCommandHandler("pnum", std::bind(&Cp100fx::pnumCommHandler, this, _1, _2, _3));
    m_parser.addCommandHandler("pname", std::bind(&Cp100fx::pnameCommHandler, this, _1, _2, _3));
    m_parser.addCommandHandler("pcomment", std::bind(&Cp100fx::pcommentCommHandler, this, _1, _2, _3));

    m_parser.addCommandHandler("cntrls", std::bind(&Cp100fx::cntrlsCommHandler, this, _1, _2, _3));
    m_parser.addCommandHandler("cntrl_pc", std::bind(&Cp100fx::cntrlPcOutCommHandler, this, _1, _2, _3));
    m_parser.addCommandHandler("cntrl_set", std::bind(&Cp100fx::cntrlSetCommHandler, this, _1, _2, _3));

    m_parser.addCommandHandler("tn", std::bind(&Cp100fx::tunerCommHandler, this, _1, _2, _3));

    m_fswList.append(&m_fswDown);
    m_fswList.append(&m_fswConfirm);
    m_fswList.append(&m_fswUp);

    m_maxBankCount = 0;
    m_maxPresetCount = 100;

    actualPreset = new PresetFx{this};
    actualPresetFx = dynamic_cast<PresetFx*>(actualPreset);

    savedPreset = new PresetFx{this};
    savedPresetFx = dynamic_cast<PresetFx*>(savedPreset);

    copiedPreset = new PresetFx{this};
    copiedPresetFx = dynamic_cast<PresetFx*>(copiedPreset);

    comparePresetFx = new PresetFx{this};

    for(quint8 i=0; i < ControllersCount; i++)
    {
        m_actualControllersList.append(new ControllerFx(this, i));
    }
}

Cp100fx::~Cp100fx()
{
    qDeleteAll(m_actualControllersList);
    qDeleteAll(m_presetsList);

    delete(actualPreset);
    delete(savedPreset);
    delete(copiedPreset);
    delete(comparePresetFx);
}

QStringList Cp100fx::strPresetNumbers()
{
    QStringList numbers;

    for(quint8 i=1; i < m_maxPresetCount; i++)
    {
        numbers.append(QString::number(i));
    }
    return numbers;
}

void Cp100fx::initDevice(DeviceType deviceType)
{
    m_deviceType = deviceType;

    RF = new ResonanceFilter(this, &actualPresetFx->presetData);
    NG = new NoiseGate(this, &actualPresetFx->presetData);
    CM = new Compressor(this, &actualPresetFx->presetData);
    PR = new Preamp(this, &actualPresetFx->presetData);
    PA = new PowerAmp(this, &actualPresetFx->presetData);
    IR = new DualCabSim(this, &actualPresetFx->presetData);
    EQ = new EqParametric(this, &actualPresetFx->presetData);
    PH = new Phaser(this, &actualPresetFx->presetData);
    FL = new Flanger(this, &actualPresetFx->presetData);
    CH = new Chorus(this, &actualPresetFx->presetData);
    DL = new Delay(this, &actualPresetFx->presetData);
    ER = new EarlyReflections(this, &actualPresetFx->presetData);
    RV = new Reverb(this, &actualPresetFx->presetData);
    TR = new Tremolo(this, &actualPresetFx->presetData);

    connect(EQ, &AbstractModule::positionChanged, this, &Cp100fx::modulesChangedPosition);
    connect(PH, &AbstractModule::positionChanged, this, &Cp100fx::modulesChangedPosition);
    connect(FL, &AbstractModule::positionChanged, this, &Cp100fx::modulesChangedPosition);

    emit presetListModelChanged();
    emit sgDeviceInstanciated();
}

QList<QByteArray> Cp100fx::parseAnswers(QByteArray baAnswer)
{
    QList<QByteArray> recievedCommAnswers;
    recievedCommAnswers += m_parser.parseNewData(baAnswer);

    emit sgCommandsRecieved(recievedCommAnswers);

    return recievedCommAnswers;
}

void Cp100fx::readFullState()
{
    // m_presetManager.setCurrentState(PresetState::Changing);

    emit sgPushCommandToQueue("amtver");
    emit sgPushCommandToQueue("plist");

    emit sgPushCommandToQueue("sys_settings");

    pushReadPresetCommands();

    emit sgPushCommandToQueue("ls");
    emit sgPushCommandToQueue("cd");

    emit sgProcessCommands();
}

void Cp100fx::restartDevice()
{
    emit sgPushCommandToQueue("reset\r\n");
    emit sgProcessCommands();
}

void Cp100fx::pushReadPresetCommands()
{
    m_presetManager.setCurrentState(PresetState::Changing);

    emit sgPushCommandToQueue("ir info");
    emit sgPushCommandToQueue("pnum");
    emit sgPushCommandToQueue("pname");
    emit sgPushCommandToQueue("pcomment");

    emit sgPushCommandToQueue("ir 0");
    emit sgPushCommandToQueue("ir 1");

    emit sgPushCommandToQueue("cntrls");
    emit sgPushCommandToQueue("cntrl_pc");
    emit sgPushCommandToQueue("cntrl_set");

    emit sgPushCommandToQueue("state get");

    // m_symbolsToRecieve = 27 + 8 + sizeof(preset_data_cpmodern_t) * 2;
}

void Cp100fx::saveChanges()
{
    if(m_presetManager.currentState() == PresetState::Compare)
    {
        comparePreset();
    }

    emit sgPushCommandToQueue("psave");
    emit sgProcessCommands();

    *savedPresetFx = *actualPresetFx;
    m_presetListModel.updatePreset(savedPreset);

    m_deviceParamsModified = false;
    emit deviceParamsModifiedChanged();
    emit deviceUpdatingValues(); // clear modified marks on control values
}

void Cp100fx::changePreset(quint8 newBank, quint8 newPreset, bool ignoreChanges)
{
    if(newPreset == m_preset) return;

    m_preset = newPreset;

    if(m_presetManager.currentState() == PresetState::Compare)
    {
        comparePreset();
    }

    m_presetListModel.updatePreset(savedPreset); // Обновить актуальный пресет перед переключением

    emit sgPushCommandToQueue(QString("pchange %2").arg(m_preset, 2, 16, QChar('0')).toUtf8());
    emit sgProcessCommands();
}

void Cp100fx::copyPresetTo(quint8 presetNumber, QVariantList selectionMask)
{
    QByteArray command;
    command.append("copy_to ");
    command.append(QByteArray::number(presetNumber, 16));
    command.append("\r");
    foreach(auto selElement, selectionMask)
    {
        command.append(selElement.toByteArray());
    }
    command.append("\n");
    emit sgPushCommandToQueue(command, false);

    command.clear();
    command.append("pbrief ");
    command.append(QByteArray::number(presetNumber, 16));
    emit sgPushCommandToQueue(command);
    emit sgProcessCommands();
}

void Cp100fx::importPreset(QString filePath, QString fileName)
{

}

void Cp100fx::exportPreset(QString filePath, QString fileName)
{

}

void Cp100fx::erasePreset()
{
    emit sgPushCommandToQueue("erase_preset");
    emit sgProcessCommands();

    pushReadPresetCommands();
    emit sgProcessCommands();
}

void Cp100fx::restoreValue(QString name)
{

}

void Cp100fx::previewIr(QUrl srcFilePath, quint8 cabNum)
{
    QString filePath = srcFilePath.toLocalFile();
    if (filePath.isEmpty())
        filePath = srcFilePath.path();
#ifdef Q_OS_WINDOWS
    if (filePath.startsWith('/') && filePath.size() > 2 && filePath.at(2) == ':')
        filePath.remove(0, 1);
#endif

    if (!QFileInfo(filePath).isFile())
        return;

    const stWavHeader header = IRWorker::getFormatWav(filePath);
    if (std::memcmp(header.chunkId, "RIFF", 4) != 0)
        return;

    if (header.audioFormat != 1 || header.sampleRate != 48000
        || header.bitsPerSample != 24 || header.numChannels != 1
        || header.blockAlign != 3 || header.subchunk2Size == 0 || header.subchunk2Size % 3 != 0) {
        QString conversionError;
        filePath = IRWorker::convertWav(filePath, &conversionError);
        if (filePath.isEmpty()) {
            qWarning() << Q_FUNC_INFO << conversionError;
            return;
        }
    }

    QString decodeError;
    if (!irWorker.decodeWav(filePath, &decodeError)) {
        qWarning() << Q_FUNC_INFO << decodeError;
        return;
    }

    const QByteArray fileData = irWorker.formFileData();
    if (fileData.isEmpty())
        return;
    m_previewIrData = fileData.mid(44, 4096 * 3);
    const QByteArray command = QByteArray("ir ") + QByteArray::number(cabNum)
        + " preview_start\r\n";

    const qint64 symbolsToSend = command.size() + m_previewIrData.size()
        + 20 * (m_previewIrData.size() / uploadBlockSize + 1);
    emit sgSendWithoutConfirmation(command, symbolsToSend, 0);
    emit sgProcessCommands();
}

void Cp100fx::restoreIr(quint8 cabNum)
{
    emit sgPushCommandToQueue("ir " + QByteArray::number(cabNum) + " restore\r\n");
    emit sgProcessCommands();
}

void Cp100fx::setFirmware(QString fullFilePath)
{

}

void Cp100fx::selectFsObject(QString name, FileBrowserModel::FsObjectType type, quint8 cabNum)
{
    switch(type)
    {
        case FileBrowserModel::FsObjectType::Dir:
        {
            QByteArray command;
            command.append("cd\r");
            command.append(name.toUtf8() + "\n");
            emit sgPushCommandToQueue(command, false);
            emit sgPushCommandToQueue("ls");
            emit sgProcessCommands();
            break;
        }

        case FileBrowserModel::FsObjectType::File:
        {
            userModifiedModules();

            QByteArray command;
            command.append("ir ");
            command.append(QByteArray::number(cabNum));
            command.append(" set\r");
            command.append(name.toUtf8());
            command.append("\n");
            emit sgPushCommandToQueue(command, false);
            emit sgProcessCommands();
            break;
        }

        default: break;
    }
}

void Cp100fx::createDir(QString dirName)
{
    QByteArray command;
    command.append("mkdir\r");
    command.append(dirName.toUtf8());
    command.append("\n");
    emit sgPushCommandToQueue(command, false);
    emit sgPushCommandToQueue("ls");
    emit sgProcessCommands();
}

void Cp100fx::renameFsObject(QString srcName, QString dstName)
{
    QByteArray command;
    command.append("rename\r");
    command.append(srcName.toUtf8());
    command.append("\r");
    command.append(dstName.toUtf8());
    command.append("\n");
    emit sgPushCommandToQueue(command, false);
    emit sgPushCommandToQueue("ls");
    emit sgProcessCommands();
}

void Cp100fx::deleteFsObject(QString name)
{
    QByteArray command;
    command.append("remove\r");
    command.append(name.toUtf8());
    command.append("\n");
    emit sgPushCommandToQueue(command, false);
    emit sgPushCommandToQueue("ls");
    emit sgProcessCommands();
}

void Cp100fx::startIrUpload(QString srcFilePath, QString dstFilePath, bool trimFile)
{
    Q_UNUSED(dstFilePath)

    const QFileInfo fileInfo(srcFilePath);
    const QString fileName = fileInfo.fileName();
    if (!fileInfo.isFile()) {
        emit sgDeviceError(DeviceErrorType::FileNotFound, QString(), {fileName});
        return;
    }

    const stWavHeader header = IRWorker::getFormatWav(srcFilePath);
    if (header.audioFormat != 1 || header.sampleRate != 48000
        || header.bitsPerSample != 24 || header.numChannels != 1
        || header.blockAlign != 3 || header.subchunk2Size == 0 || header.subchunk2Size % 3 != 0) {
        emit sgDeviceError(DeviceErrorType::IrFormatNotSupported,
                           QString::number(header.sampleRate) + " Hz/"
                           + QString::number(header.bitsPerSample) + " bits/"
                           + QString::number(header.numChannels) + " channel");
        return;
    }

    QString decodeError;
    if (!irWorker.decodeWav(srcFilePath, &decodeError)) {
        emit sgDeviceError(DeviceErrorType::NotIrFile, decodeError);
        return;
    }

    QByteArray fileData = irWorker.formFileData();
    if (fileData.isEmpty()) {
        emit sgDeviceError(DeviceErrorType::NotIrFile, QStringLiteral("WAV sample data is empty or too large"));
        return;
    }
    if (trimFile && fileData.size() > static_cast<qsizetype>(maxIrSize())) {
        fileData = IRWorker::trimWav(fileData, maxIrSize());
        if (fileData.isEmpty()) {
            emit sgDeviceError(DeviceErrorType::NotIrFile, QStringLiteral("Device IR capacity is too small"));
            return;
        }
    }

    uploadIrData(fileName, fileData);
    m_presetManager.setCurrentState(PresetState::UploadingIr);
}

void Cp100fx::uploadIrData(const QString& irName, const QByteArray& irData)
{
    emit m_presetManager.currentStateChanged();

    m_rawIrData = irData;
    QByteArray command = QString("upload start\r").toUtf8() + irName.toUtf8() + "\n";

    qint64 symbolsToSend = command.size() + m_rawIrData.size() + 20 * (m_rawIrData.size() / uploadBlockSize + 1); // header: ir part_upload\r*\n = 16
    qint32 symbolsToRecieve = 0;

    emit sgSendWithoutConfirmation(command, symbolsToSend, symbolsToRecieve);
    emit sgProcessCommands();
}

QString Cp100fx::currentPresetName() const
{
    if(m_presetManager.currentState() == PresetState::Compare) return savedPreset->presetName();
    else return actualPreset->presetName();
}

void Cp100fx::setCurrentPresetName(const QString &newCurrentPresetName)
{
    if (actualPreset->presetName() == newCurrentPresetName)
        return;
    if(newCurrentPresetName.size()>15) actualPreset->setPresetName(newCurrentPresetName.left(15));
    else actualPreset->setPresetName(newCurrentPresetName);
    m_presetListModel.updatePreset(actualPreset);

    emit currentPresetNameChanged();
    m_deviceParamsModified = true;
    emit deviceParamsModifiedChanged();

    emit sgPushCommandToQueue("pname set\r" + actualPreset->presetName().toUtf8() + "\n", false);
    emit sgProcessCommands();
}

QString Cp100fx::currentPresetComment() const
{
    if(m_presetManager.currentState() == PresetState::Compare) return savedPresetFx->presetComment();
    else return actualPresetFx->presetComment();
}

void Cp100fx::setCurrentPresetComment(const QString &newCurrentPresetComment)
{
    if (actualPresetFx->presetComment() == newCurrentPresetComment)
        return;
    if(newCurrentPresetComment.size()>15) actualPresetFx->setPresetComment(newCurrentPresetComment.left(15));
    else actualPresetFx->setPresetComment(newCurrentPresetComment);
    m_presetListModel.updatePreset(actualPreset);

    emit currentPresetCommentChanged();
    m_deviceParamsModified = true;
    emit deviceParamsModifiedChanged();

    emit sgPushCommandToQueue("pcomment set\r" + actualPresetFx->presetComment().toUtf8() + "\n", false);
    emit sgProcessCommands();
}

void Cp100fx::setModulePositions()
{
    m_moduleList.clear();

    m_moduleList.append(RF);
    m_moduleList.append(NG);
    m_moduleList.append(CM);
    m_moduleList.append(PR);
    m_moduleList.append(PA);
    if(actualPresetFx->presetData.eq_pre_post) m_moduleList.append(EQ);
    if(actualPresetFx->presetData.phaser_pre_post) m_moduleList.append(PH);
    if(actualPresetFx->presetData.flanger_pre_post) m_moduleList.append(FL);
    m_moduleList.append(IR);
    if(!actualPresetFx->presetData.eq_pre_post) m_moduleList.append(EQ);
    if(!actualPresetFx->presetData.phaser_pre_post) m_moduleList.append(PH);
    if(!actualPresetFx->presetData.flanger_pre_post) m_moduleList.append(FL);
    m_moduleList.append(CH);
    m_moduleList.append(DL);
    m_moduleList.append(ER);
    m_moduleList.append(RV);
    m_moduleList.append(TR);

    m_modulesListModel.refreshModel(&m_moduleList);

    emit modulesListModelChanged();
}

void Cp100fx::modulesChangedPosition()
{

    quint8 from, to;

    QObject* senderObj = QObject::sender();
    AbstractModule* moduleSender;
    if(senderObj)
    {
        moduleSender = qobject_cast<AbstractModule*>(senderObj);
    }
    else return;

    switch(moduleSender->moduleType())
    {
    case ModuleTypeEnum::EQ1:
    {
        from = getModulePosition(ModuleType::EQ1);
        if(actualPresetFx->presetData.eq_pre_post)
        {
            to = getModulePosition(ModuleType::IR_STEREO);

            if(actualPresetFx->presetData.flanger_pre_post)
                to = getModulePosition(ModuleType::FL);

            if(actualPresetFx->presetData.phaser_pre_post)
                to = getModulePosition(ModuleType::PH);
        }
        else
        {
            to = getModulePosition(ModuleType::IR_STEREO);
        }
        break;
    }
    case ModuleTypeEnum::PH:
    {
        from = getModulePosition(ModuleType::PH);
        if(actualPresetFx->presetData.phaser_pre_post)
        {
            to = getModulePosition(ModuleType::IR_STEREO);
            if(actualPresetFx->presetData.flanger_pre_post) to = getModulePosition(ModuleType::FL);
        }
        else
        {
            to = getModulePosition(ModuleType::IR_STEREO);
            if(!actualPresetFx->presetData.eq_pre_post) to = getModulePosition(ModuleType::EQ1);
        }
        break;
    }

    case ModuleTypeEnum::FL:
    {
        from = getModulePosition(ModuleType::FL);
        if(actualPresetFx->presetData.flanger_pre_post)
        {
            to = getModulePosition(ModuleType::IR_STEREO);
        }
        else
        {
            to = getModulePosition(ModuleType::IR_STEREO);
            if(!actualPresetFx->presetData.eq_pre_post) to = getModulePosition(ModuleType::EQ1);
            if(!actualPresetFx->presetData.phaser_pre_post) to = getModulePosition(ModuleType::PH);
        }
        break;
    }

    default: return;
    }

    m_modulesListModel.moveModule(from, to);
}

qint8 Cp100fx::getModulePosition(ModuleType moduleType)
{
    for(int i=0; i< m_moduleList.size(); i++)
    {
        if(m_moduleList.at(i)->moduleType() == moduleType)
        {
            return i;
        }
    }
    return -1;
}
//=======================================================================================
//                  ***************Comm handlers************
//=======================================================================================
void Cp100fx::ackPresetChangeCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    pushReadPresetCommands();
    emit sgProcessCommands();
}

void Cp100fx::ackPresetSavedCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    emit presetSaved();
}

void Cp100fx::lsCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    QList<QByteArray> objList = data.split('|');

    QList<FileBrowserModel::FsObject> fsList;
    foreach(QByteArray fsRecord, objList)
    {
        QList<QByteArray> splitedRecord = fsRecord.split(':');
        if(splitedRecord.size() == 2)
        {
            FileBrowserModel::FsObject fsObject;

            fsObject.type = static_cast<FileBrowserModel::FsObjectType>(splitedRecord.at(0).toInt());
            fsObject.name = splitedRecord.at(1);

            fsList.append(fsObject);
        }
    }

    m_fileBrowser.updateFsObjectsList(fsList);
}

void Cp100fx::cdCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    m_fileBrowser.setCurrentFolder(data);
}

void Cp100fx::irCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    QList<QByteArray> argList = arguments.split(' ');

    if(argList.size() == 2)
    {
        if(argList.at(1) == "set")
        {
            quint8 cabNum = argList.at(0).toInt();
            if(cabNum == 0) m_ir1Name = data;
            else m_ir2Name = data;
            emit irNamesChanged();
            return;
        }

        if(argList.at(1) == "error")
        {
            emit sgDeviceError(DeviceErrorType::NotIrFile, data);
            return;
        }

        if(argList.at(1) == "request_part")
        {
            QByteArray answer;
            quint8 cabNum = argList.at(0).toInt();

            if(m_previewIrData.length() > 0)
            {
                QByteArray baTmp = m_previewIrData.left(uploadBlockSize);
                m_previewIrData.remove(0, baTmp.length());

                answer = "ir " + QByteArray::number(cabNum) + " preview_part " + QByteArray::number(baTmp.length()) + "\r";
                answer += baTmp;
                answer += "\n";
                emit sgSendWithoutConfirmation(answer);
            }
            else
            {
                emit sgPushCommandToQueue("ir " + QByteArray::number(cabNum) + " preview_end" + "\r\n", false);
            }
            emit sgProcessCommands();
            return;
        }
    }

    if(argList.size() == 1)
    {
        quint8 cabNum = argList.at(0).toInt();
        if(cabNum == 0) m_ir1Name = data;
        else m_ir2Name = data;
        emit irNamesChanged();
    }
}

void Cp100fx::uploadCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    if(arguments == "request_part")
    {
        QByteArray answer;
        if(m_rawIrData.length() > 0)
        {
            QByteArray baTmp = m_rawIrData.left(uploadBlockSize);
            m_rawIrData.remove(0, baTmp.length());

            answer = "upload part " + QString().setNum(baTmp.length()).toUtf8() + "\r";
            answer += baTmp;
            answer += "\n";
            emit sgSendWithoutConfirmation(answer);
        }
        else
        {
            switch(m_presetManager.currentState())
            {
            default:
            {
                m_presetManager.returnToPreviousState();
            }
            }

            emit sgPushCommandToQueue("ls\r\n", false);

            emit impulseUploaded();
        }
        emit sgProcessCommands();
    }

    if(arguments == "error")
    {
        emit sgEnableTimeoutTimer();
        emit sgDeviceError(DeviceErrorType::IrSaveError, data);
        m_presetManager.returnToPreviousState();
    }
}

void Cp100fx::amtVerCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    QString firmwareVersion = data;

    QString deviceName;
    switch(m_modification)
    {
        case MONO_MOD: deviceName = "CP100FX"; break;
        case STEREO_MOD: deviceName = "CP100FX-S"; break;
    }

    m_firmwareName = deviceName + " v." + firmwareVersion;
    emit firmwareNameChanged();

    m_actualFirmware = Firmware(firmwareVersion, m_deviceType, FirmwareType::DeviceInternal, "device:/internal");

    if(m_actualFirmware >= m_minimalFirmware)
    {
        bool isCheckUpdatesEnabled = appSettings->value("check_updates_enable").toBool();

        if(isCheckUpdatesEnabled)
        {
            emit sgRequestNewestFirmware(&m_actualFirmware);
        }
    }
    else
    {
        qWarning() << "firmware insufficient!";
        emit sgDeviceError(DeviceErrorType::FimrmwareVersionInsufficient, "", {m_actualFirmware.firmwareVersion(), m_minimalFirmware.firmwareVersion()});
    }
    qInfo() << __FUNCTION__ << firmwareVersion;
}

void Cp100fx::plistCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    QString fullList = data;

    QStringList separatedList = fullList.split("\r");

    qDeleteAll(m_presetsList);
    m_presetsList.clear();

    QStringList::const_iterator it = separatedList.constBegin();
    while (it != separatedList.constEnd())
    {
        PresetFx* currentListPreset = new PresetFx(this);

        QStringList separatedArgs = (*it).split("|");

        QString presetName, presetComment, ir1Name, ir2Name;
        quint8 strPnum;

        if(separatedArgs.size()<6)
        {
            qWarning() << "incorrect list record format: " << *it;
            delete(currentListPreset);
            goto ending;
        }

        strPnum = separatedArgs.at(0).toInt();
        presetName = separatedArgs.at(1);
        presetComment = separatedArgs.at(2);
        ir1Name = separatedArgs.at(3);
        ir2Name = separatedArgs.at(4);

        currentListPreset->setBankPreset(0, strPnum);
        currentListPreset->setPresetName(presetName);
        currentListPreset->setPresetComment(presetComment);
        currentListPreset->setIr1Name(ir1Name);
        currentListPreset->setIr2Name(ir2Name);

        currentListPreset->setActiveModules(separatedArgs.at(5).toUtf8());

        m_presetsList.append(currentListPreset);
    ending:
        it++;
    }

    m_presetListModel.refreshModel(&m_presetsList);
}

void Cp100fx::pbriefCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    QList<QByteArray> separatedArgs = data.split('|');

    if(separatedArgs.size()<6)
    {
        qWarning() << "incorrect record format: " << data;
        return;
    }

    copiedPresetFx->setBankPreset(0, separatedArgs.at(0).toInt());
    copiedPresetFx->setPresetName(separatedArgs.at(1));
    copiedPresetFx->setPresetComment(separatedArgs.at(2));
    copiedPresetFx->setIr1Name(separatedArgs.at(3));
    copiedPresetFx->setIr2Name(separatedArgs.at(4));
    copiedPresetFx->setActiveModules(separatedArgs.at(5));

    m_presetListModel.updatePreset(copiedPresetFx);
}

void Cp100fx::pnumCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    bool ok;
    m_preset = data.toInt(&ok, 16);
    actualPreset->setBankPreset(0, m_preset);
    m_presetListModel.updatePreset(actualPreset);

    emit bankPresetChanged();
}

void Cp100fx::pnameCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    switch(m_presetManager.currentState())
    {
    case PresetState::Compare:
    {
        break;
    }
    default:
    {
        actualPreset->setPresetName(data);
        emit currentPresetNameChanged();
    }
    }
}

void Cp100fx::pcommentCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    switch(m_presetManager.currentState())
    {
    case PresetState::Compare:
    {
        break;
    }
    default:
    {
        actualPresetFx->setPresetComment(data);
        emit currentPresetCommentChanged();
    }
    }
}

void Cp100fx::sysSettingsCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    constexpr qsizetype expectedHexSize = sizeof(TSystemSettingsFx) * 2;
    if (data.size() != expectedHexSize) {
        qWarning() << Q_FUNC_INFO << "Invalid system settings payload size:" << data.size()
                   << "expected:" << expectedHexSize;
        return;
    }

    const QByteArray rawData = QByteArray::fromHex(data);
    if (rawData.size() != static_cast<qsizetype>(sizeof(TSystemSettingsFx))) {
        qWarning() << Q_FUNC_INFO << "Invalid decoded system settings size:" << rawData.size();
        return;
    }

    TSystemSettingsFx sysSettings{};
    memcpy(&sysSettings, rawData.constData(), sizeof(sysSettings));

    m_systemSettings.setSettings(sysSettings);

    m_fswDown.setData(sysSettings);
    m_fswConfirm.setData(sysSettings);
    m_fswUp.setData(sysSettings);

    m_attenuator.setSource(sysSettings.attenuatorMode);
    m_attenuator.setGlobalValue(sysSettings.attenuator);
    m_controlsPresetfx.setMasterValues(sysSettings.masterVolume, sysSettings.phonesVolume);

    m_masterEq.setValues(sysSettings);
    emit systemSettingsChanged();
}

void Cp100fx::getPresetCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{

}

void Cp100fx::stateCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    constexpr qsizetype expectedHexSize = sizeof(modules_data_fx_t) * 2;
    if (data.size() != expectedHexSize) {
        qWarning() << Q_FUNC_INFO << "Invalid preset state payload size:" << data.size()
                   << "expected:" << expectedHexSize;
        return;
    }

    const QByteArray rawData = QByteArray::fromHex(data);
    if (rawData.size() != static_cast<qsizetype>(sizeof(modules_data_fx_t))) {
        qWarning() << Q_FUNC_INFO << "Invalid decoded preset state size:" << rawData.size();
        return;
    }

    const QByteArray baPresetData = data;
    modules_data_fx_t presetData{};
    memcpy(&presetData, rawData.constData(), sizeof(presetData));

    emit deviceUpdatingValues();

    switch(m_presetManager.currentState())
    {

    case PresetState::Changing:
    {
        m_symbolsToRecieve = 0;
        m_deviceParamsModified = false;
        emit deviceParamsModifiedChanged();

        m_attenuator.setPresetValue(presetData.attenuator);
        m_controlsPresetfx.presetVolume()->setControlValue(presetData.preset_volume);
        m_stereoInputFx.setValues(presetData);
        emit presetVolumeControlChanged();
        emit deviceUpdatingValues(); // for correct update Att. ComboBoxes

        actualPresetFx->setPresetData(PresetFx::charsToPresetData(baPresetData));
        *savedPresetFx = *actualPresetFx;
        m_presetListModel.updatePreset(savedPreset);

        setModulePositions();
        foreach(AbstractModule* module, m_moduleList)
        {
            module->setValues(presetData);
        }

        m_presetManager.returnToPreviousState();
        emit presetSwitched();
        break;
    }

    case PresetState::SetCompare:
    {
        *comparePresetFx = *actualPresetFx;
        comparePresetFx->setPresetData(PresetFx::charsToPresetData(baPresetData));

        m_presetManager.returnToPreviousState();
        m_presetManager.setCurrentState(PresetState::Compare);
        // setPresetData(*savedPresetFX);
        break;
    }

    case PresetState::Importing:
    {
        m_presetManager.returnToPreviousState();
        break;
    }

    case PresetState::Compare:
    {
        m_presetListModel.updatePreset(savedPreset);
        break;
    }

    default:
    {
        m_attenuator.setPresetValue(presetData.attenuator);
        m_stereoInputFx.setValues(presetData);
        m_controlsPresetfx.presetVolume()->setControlValue(presetData.preset_volume);
        emit presetVolumeControlChanged();
        emit deviceUpdatingValues();
        actualPresetFx->setPresetData(PresetFx::charsToPresetData(baPresetData));

        setModulePositions();
        foreach(AbstractModule* module, m_moduleList)
        {
            module->setValues(presetData);
        }
        break;
    }
    }

    m_presetListModel.updatePreset(actualPreset);
}

void Cp100fx::cntrlsCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    constexpr qsizetype expectedHexSize = sizeof(controller_fx_t) * ControllersCount * 2;
    if (data.size() != expectedHexSize) {
        qWarning() << Q_FUNC_INFO << "Invalid controller payload size:" << data.size()
                   << "expected:" << expectedHexSize;
        return;
    }

    const QByteArray rawData = QByteArray::fromHex(data);
    if (rawData.size() != static_cast<qsizetype>(sizeof(controller_fx_t) * ControllersCount)) {
        qWarning() << Q_FUNC_INFO << "Invalid decoded controller payload size:" << rawData.size();
        return;
    }

    controller_fx_t cntrlsData[ControllersCount]{};
    memcpy(cntrlsData, rawData.constData(), sizeof(cntrlsData));

    for(int i=0; i < ControllersCount; i++)
    {
        actualPresetFx->controller[i] = cntrlsData[i];
        m_actualControllersList.at(i)->setData(cntrlsData[i]);
    }

    emit controllersChanged();
}

void Cp100fx::cntrlPcOutCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    quint8 value = data.toInt(nullptr, 16);
    m_controlsPresetfx.cntrlPcOut()->setControlValue(value);
}

void Cp100fx::cntrlSetCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    quint8 value = data.toInt(nullptr, 16);
    m_controlsPresetfx.cntrlSet()->setControlValue(value);
}

void Cp100fx::tunerCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    if(arguments == "get")
    {
        QList<QByteArray> separatedData = data.split('\r');

        if(separatedData.count() == 2)
            m_tuner.setTune(separatedData.at(0), separatedData.at(1).toInt());
    }

    if(arguments == "ref")
    {
        m_tuner.setRefFrequency(data.toInt());
    }
}
