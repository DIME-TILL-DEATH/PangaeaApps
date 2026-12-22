#include "cpmodern.h"

#include <cstring>

#include <QDir>
#include <QUrl>
#include <QStandardPaths>

#include "core.h"

#include "eqband.h"

CPModern::CPModern(Core *owner)
    :AbstractDevice{owner}
{
    CPModern::updateOutputModeNames();

    m_processingBudget = 280;

    using namespace std::placeholders;
    m_parser.addCommandHandler("amtver", std::bind(&CPModern::amtVerCommHandler, this, _1, _2, _3));

    m_parser.addCommandHandler("plist", std::bind(&CPModern::getPresetListCommHandler, this, _1, _2, _3));
    m_parser.addCommandHandler("state", std::bind(&CPModern::stateCommHandler, this, _1, _2, _3));
    m_parser.addCommandHandler("ir", std::bind(&CPModern::irCommHandler, this, _1, _2, _3));
    m_parser.addCommandHandler("pname", std::bind(&CPModern::pnameCommHandler, this, _1, _2, _3));

    m_parser.addCommandHandler("ls", std::bind(&CPModern::listCommHandler, this, _1, _2, _3));
    m_parser.addCommandHandler("list", std::bind(&CPModern::listCommHandler, this, _1, _2, _3));

    m_parser.addCommandHandler("gb", std::bind(&CPModern::getBankPresetCommHandler, this, _1, _2, _3));
    m_parser.addCommandHandler("gm", std::bind(&CPModern::getOutputModeCommHandler, this, _1, _2, _3));

    m_parser.addCommandHandler("pc", std::bind(&CPModern::ackPresetChangeCommHandler, this, _1, _2, _3));
    m_parser.addCommandHandler("sp", std::bind(&CPModern::ackPresetSavedCommHandler, this, _1, _2, _3));

    m_parser.addCommandHandler("REQUEST_CHUNK_SIZE", std::bind(&CPModern::requestNextChunkCommHandler, this, _1, _2, _3));
    m_parser.addCommandHandler("FR_OK", std::bind(&CPModern::fwuFinishedCommHandler, this, _1, _2, _3));
    m_parser.addCommandHandler("fsf", std::bind(&CPModern::formatFinishedCommHandler, this, _1, _2, _3));
    m_parser.addCommandHandler("copy", std::bind(&CPModern::copyCommHandler, this, _1, _2, _3));
    m_parser.addCommandHandler("clip", std::bind(&CPModern::clipCommHandler, this, _1, _2, _3));

    actualPreset = new PresetModern{this};
    actualPresetModern = dynamic_cast<PresetModern*>(actualPreset);

    savedPreset = new PresetModern{this};
    savedPresetModern = dynamic_cast<PresetModern*>(savedPreset);

    copiedPreset = new PresetModern{this};
    copiedPresetModern = dynamic_cast<PresetModern*>(copiedPreset);

    comparePresetModern = new PresetModern{this};

    connect(&m_modulesListModel, &ModulesListModel::sgModulesReconfigured, this, &CPModern::setModules);
    connect(&m_modulesListModel, &ModulesListModel::sgModulesReconfigured, this, &AbstractDevice::processingUsedChanged);
}

CPModern::~CPModern()
{
    qDeleteAll(m_presetsList);

    delete(actualPreset);
    delete(savedPreset);
    delete(copiedPreset);
    delete(comparePresetModern);
}

void CPModern::updateOutputModeNames()
{
    m_avaliableOutputModes.clear();
    m_avaliableOutputModes.append(AbstractDevice::tr("Phones"));
    m_avaliableOutputModes.append(AbstractDevice::tr("Line"));
    m_avaliableOutputModes.append(AbstractDevice::tr("Balanced"));
    m_avaliableOutputModes.append(AbstractDevice::tr("L: Processed/R: Monitor"));

    emit avaliableOutputModesChanged();
    emit outputModeChanged();
}

quint16 CPModern::processingUsed()
{
    quint16 result = 0;

    foreach (AbstractModule* module, m_moduleList)
        result += module->processingTime();

    result += ER->processingTime();
    result += DL->used() ? DL->processingTime() : 0;
    return result;
}

void CPModern::initDevice(DeviceType deviceType)
{
    m_deviceType = deviceType;
    setDeviceType(m_deviceType);

    MV = new Volume(this, Volume::PresetClassic, &actualPresetModern->presetData.volume);

    NG = new NoiseGate(this, &actualPresetModern->presetData);
    CM = new Compressor(this, &actualPresetModern->presetData);
    PR = new Preamp(this, &actualPresetModern->presetData);
    PA = new PowerAmp(this, &actualPresetModern->presetData);
    IR = new CabSim(this, &actualPresetModern->presetData);
    connect(IR, &CabSim::dataChanged, this, &CPModern::slIrEnabledChanged);
    EQ1 = new EqParametric(this, &actualPresetModern->presetData, 0);
    EQ2 = new EqParametric(this, &actualPresetModern->presetData, 1);

    TR = new Tremolo(this, &actualPresetModern->presetData);
    CH = new Chorus(this, &actualPresetModern->presetData);
    PH = new Phaser(this, &actualPresetModern->presetData);

    ER = new EarlyReflections(this, &actualPresetModern->presetData);
    DL = new Delay(this, &actualPresetModern->presetData);

    typeToModuleMap.insert(ModuleType::NG, NG);
    typeToModuleMap.insert(ModuleType::CM, CM);
    typeToModuleMap.insert(ModuleType::PR, PR);
    typeToModuleMap.insert(ModuleType::PA, PA);
    typeToModuleMap.insert(ModuleType::IR, IR);
    typeToModuleMap.insert(ModuleType::EQ1, EQ1);
    typeToModuleMap.insert(ModuleType::EQ2, EQ2);
    typeToModuleMap.insert(ModuleType::TR, TR);
    typeToModuleMap.insert(ModuleType::CH, CH);
    typeToModuleMap.insert(ModuleType::PH, PH);
    typeToModuleMap.insert(ModuleType::ER_MONO, ER);
    typeToModuleMap.insert(ModuleType::ER_STEREO, ER);
    typeToModuleMap.insert(ModuleType::DELAY, DL);

    m_avaliableModulesList.append(NG);
    m_avaliableModulesList.append(CM);
    m_avaliableModulesList.append(PR);
    m_avaliableModulesList.append(PA);
    m_avaliableModulesList.append(IR);
    m_avaliableModulesList.append(EQ1);
    m_avaliableModulesList.append(EQ2);
    m_avaliableModulesList.append(TR);
    m_avaliableModulesList.append(CH);
    m_avaliableModulesList.append(PH);

    if(deviceType == DeviceType::LEGACY_CP16 || deviceType == DeviceType::LEGACY_CP16PA ||
        deviceType == DeviceType::MODERN_CP || deviceType == DeviceType::LA3)
    {
        m_parser.clearSetterHandlers(); // устройства не имеют графического интерфейса, обрабатывать нечего
    }

    emit modulesListModelChanged();
    emit presetListModelChanged();
    emit sgDeviceInstanciated();
}

void CPModern::setDeviceType(DeviceType newDeviceType)
{
    m_deviceType = newDeviceType;

    switch(m_deviceType)
    {
    case DeviceType::MODERN_CP:
        m_minimalFirmware = Firmware("2.00.00", newDeviceType, FirmwareType::ApplicationPackage, ":/firmwares/firmware_CP16_2.00.18.ble");
        m_maxBankCount = 4;
        m_maxPresetCount = 4;
        m_firmwareName = "CP16 Modern";
        break;
    default:
        qWarning() << __FUNCTION__ << "Unknown device type";

        m_minimalFirmware = Firmware("2.00.01", newDeviceType, FirmwareType::DeviceInternal, "");
        m_maxBankCount = 4;
        m_maxPresetCount = 4;
        m_firmwareName = "Unknown CP device";
        break;
        break;
    }
}

void CPModern::readFullState()
{
    emit sgPushCommandToQueue("amtver");
    emit sgPushCommandToQueue("plist");
    emit sgPushCommandToQueue("ls ir_library");
    emit sgPushCommandToQueue("gm");

    pushReadPresetCommands();

    emit sgProcessCommands();
}

void CPModern::pushReadPresetCommands()
{
    m_presetManager.setCurrentState(PresetState::Changing);

    emit sgPushCommandToQueue("gb");
    emit sgPushCommandToQueue("ir info");
    emit sgPushCommandToQueue("pname get");
    // emit sgPushCommandToQueue("mconfig get");
    emit sgPushCommandToQueue("state get");

    m_symbolsToRecieve = 27 + 8 + sizeof(preset_data_cpmodern_t) * 2;
}

QList<QByteArray> CPModern::parseAnswers(QByteArray baAnswer)
{
    QList<QByteArray> recievedCommAnswers;

    recievedCommAnswers += m_parser.parseNewData(baAnswer);

    QList<QByteArray> args;
    if(undefCommParser.getParse(baAnswer, &args))
    {
        QByteArray data;
        if(!args.isEmpty()) data = args.first();
        undefinedCommandCommHandler("", data);
    }

    emit sgCommandsRecieved(recievedCommAnswers);
    return recievedCommAnswers;
}

void CPModern::saveChanges()
{
    qInfo()<<__FUNCTION__;

    if(m_presetManager.currentState() == PresetState::Compare)
    {
        comparePreset();
    }

    emit sgPushCommandToQueue("sp");
    emit sgProcessCommands();

    *savedPreset = *actualPreset;
    m_presetListModel.updatePreset(savedPreset);

    m_deviceParamsModified = false;
    emit deviceParamsModifiedChanged();
    emit deviceUpdatingValues(); // clear modified marks on control values
}

void CPModern::changePreset(quint8 newBank, quint8 newPreset, bool ignoreChanges)
{
    if((newPreset == m_preset) && (newBank == m_bank)) return;

    quint8 val = PresetLegacy::calcPresetFlatIndex(m_deviceType, newBank, newPreset);


    if(m_presetManager.currentState() == PresetState::Compare)
    {
        comparePreset();
    }

    m_presetListModel.updatePreset(savedPreset); // Обновить актуальный пресет перед переключением

    emit sgPushCommandToQueue(QString("pc %2").arg(val, 2, 16, QChar('0')).toUtf8());
    emit sgProcessCommands();
}

void CPModern::comparePreset()
{
    if(m_presetManager.currentState() != PresetState::Compare)
    {
        m_presetManager.setCurrentState(PresetState::SetCompare);
        emit sgPushCommandToQueue("state get");
    }
    else
    {
        setPresetData(*comparePresetModern);
        m_presetManager.returnToPreviousState();
    }
    emit sgProcessCommands();
}

void CPModern::copyPreset()
{
    m_presetManager.setCurrentState(PresetState::Copying);

    if(actualPresetModern->irFile.irLinkPath().indexOf("ir_library") == -1)
    {
        qDebug() << "IR file not linked to library";

        if(!isFileInLibrary(actualPresetModern->irFile.irName()))
        {
            QString pathToIr;
            if(actualPresetModern->irFile.irLinkPath().isEmpty())
                pathToIr = "bank_" + QString().setNum(m_bank) + "/preset_" + QString().setNum(m_preset) + "/" + actualPresetModern->irFile.irName();
            else
                pathToIr = actualPresetModern->irFile.irLinkPath() + "/" + actualPresetModern->irFile.irName();

            QString destPath = "ir_library/" + actualPresetModern->irFile.irName();
            emit sgPushCommandToQueue("copy\r" + pathToIr.toUtf8() + "\r" + destPath.toUtf8() + "\n", false);
        }
    }
    emit sgPushCommandToQueue("state get");
    emit sgProcessCommands();
}

void CPModern::pastePreset()
{
    quint8 currentBankNumber = actualPreset->bankNumber();
    quint8 currentPresetNumber = actualPreset->presetNumber();

    // *actualPresetModern = *copiedPresetModern;
    copiedPresetModern->setBankPreset(currentBankNumber, currentPresetNumber);
    setPresetData(*copiedPresetModern);
    m_presetListModel.updatePreset(copiedPresetModern);

    m_deviceParamsModified = true;
    emit deviceParamsModifiedChanged();
    emit currentIrFileChanged();
}

void CPModern::importPreset(QString filePath, QString fileName)
{
    Q_UNUSED(fileName)

    QByteArray importedWavData;
    if(!actualPresetModern->importData(filePath, importedWavData))
    {
        emit sgDeviceError(DeviceErrorType::PresetImportUnsuccesfull);
        return;
    }

    m_presetManager.setCurrentState(PresetState::Importing);
    if(!importedWavData.isEmpty())
    {
        uploadIrData(actualPreset->irName(), "ir_library/", importedWavData);
    }
    else
    {
        setPresetData(*actualPresetModern);
        // emit sgPushCommandToQueue("state get\r\n");
    }

    m_deviceParamsModified = true;
    emit deviceParamsModifiedChanged();
}

void CPModern::exportPreset(QString filePath, QString fileName)
{
    if(m_presetManager.currentState() != PresetState::Exporting)
    {
        qInfo() << __FUNCTION__ << "Preset path: " << filePath;
        qInfo() << __FUNCTION__ << "Preset name: " << fileName;

        m_presetManager.setCurrentState(PresetState::Exporting);

        m_pathToExport = filePath;

        emit sgPushCommandToQueue("state");

        emit sgPushCommandToQueue("ir info");
        QString pathToIr = actualPresetModern->irFile.irLinkPath() + "/" + actualPresetModern->irFile.irName();
        emit sgPushCommandToQueue("ir download\r" + pathToIr.toUtf8() + "\n", false);
        emit sgProcessCommands();
    }
}

void CPModern::restoreValue(QString name)
{
    //  TODO пока костыль для отмены сохранения пресета!!!!!
    if(name == "bank-preset")
    {
        m_bank = actualPreset->bankNumber();
        m_preset = actualPreset->presetNumber();
        emit bankPresetChanged();
    }
}

void CPModern::previewIr(QUrl filePath)
{
    QString sourcePath = filePath.toLocalFile();
    if (sourcePath.isEmpty())
        sourcePath = filePath.path();
#ifdef Q_OS_WINDOWS
    if (sourcePath.startsWith('/') && sourcePath.size() > 2 && sourcePath.at(2) == ':')
        sourcePath.remove(0, 1);
#endif

    const stWavHeader header = IRWorker::getFormatWav(sourcePath);
    if (std::memcmp(header.chunkId, "RIFF", 4) != 0)
        return;

    if (header.audioFormat != 1 || header.sampleRate != 48000
        || header.bitsPerSample != 24 || header.numChannels != 1
        || header.blockAlign != 3 || header.subchunk2Size == 0 || header.subchunk2Size % 3 != 0) {
        QString conversionError;
        sourcePath = IRWorker::convertWav(sourcePath, &conversionError);
        if (sourcePath.isEmpty()) {
            qWarning() << Q_FUNC_INFO << conversionError;
            return;
        }
    }

    QString decodeError;
    if (!irWorker.decodeWav(sourcePath, &decodeError)) {
        qWarning() << Q_FUNC_INFO << decodeError;
        return;
    }

    QByteArray impulseData = irWorker.formFileData();
    impulseData = IRWorker::trimWav(impulseData, maxIrSize());
    if (impulseData.isEmpty())
        return;

    const QByteArray command = QByteArray("ir preview\\r");
    const QByteArray irData = impulseData.mid(44);
    m_presetManager.setCurrentState(PresetState::UploadingIr);
    emit sgPushCommandToQueue(command + irData);
    emit sgProcessCommands();
}

void CPModern::startIrUpload(QString srcFilePath, QString dstFilePath, bool trimFile)
{
    const QFileInfo fileInfo(srcFilePath);
    const QString fileName = fileInfo.fileName();
    if (!fileInfo.isFile()) {
        emit sgDeviceError(DeviceErrorType::FileNotFound, QString(), {fileName});
        return;
    }

    if (dstFilePath.contains("ir_library") ? isFileInLibrary(fileName) : isFileInFolder(fileName)) {
        emit sgDeviceError(DeviceErrorType::FileExists, QString(), {fileName});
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

    uploadIrData(fileName, dstFilePath, fileData);
    m_presetManager.setCurrentState(PresetState::UploadingIr);
}

void CPModern::deleteIrFile(const IrFile &irFile)
{
    emit sgPushCommandToQueue("ir delete\r" + irFile.irLinkPath().toUtf8() + "/" + irFile.irName().toUtf8() + "\n", false);
    emit sgPushCommandToQueue("ls " + irFile.irLinkPath().toUtf8() );
    // emit sgPushCommandToQueue("ir info");
    emit sgProcessCommands();
}

void CPModern::uploadIrData(const QString& irName, const QString& dstPath, const QByteArray& irData)
{
    emit m_presetManager.currentStateChanged();

    m_rawIrData = irData;
    QByteArray command = QString("ir start_upload\r").toUtf8() + irName.toUtf8() + "\r" + dstPath.toUtf8() + "\n";

    qint64 symbolsToSend = command.size() + m_rawIrData.size() + 20 * (m_rawIrData.size() / uploadBlockSize + 1); // header: ir part_upload\r*\n = 16
    qint32 symbolsToRecieve = 0;

    emit sgSendWithoutConfirmation(command, symbolsToSend, symbolsToRecieve);
    emit sgProcessCommands();
}

void CPModern::escImpulse()
{
    emit sgPushCommandToQueue("lcc");
    emit sgPushCommandToQueue("ir info");
    emit sgProcessCommands();
}

bool CPModern::isFileInLibrary(const QString &fileName)
{
    foreach (IrFile irLibFile, m_irsInLibrary)
    {
        if(irLibFile.irName() == fileName) return true;
    }
    return false;
}

bool CPModern::isFileInFolder(const QString &fileName)
{
    foreach (IrFile irFolderFile, m_irsInFolder)
    {
        if(irFolderFile.irName() == fileName) return true;
    }
    return false;
}

QString CPModern::currentPresetName() const
{
    if(m_presetManager.currentState() == PresetState::Compare) return savedPreset->presetName();
    else return actualPreset->presetName();
}

void CPModern::setPresetData(const PresetModern &preset)
{
    QByteArray ba;
    ba.append("state set\r");
    ba.append(PresetModern::presetDataToChars(preset.presetData));
    emit sgPushCommandToQueue(ba + "\n", false);

    emit sgPushCommandToQueue("state get");

    configModules(preset);
    setModules();

    IR->setImpulseName(preset.irFile.irName());
    emit sgPushCommandToQueue("ir link\r" + preset.irFile.irName().toUtf8() + "\r" +
                                  preset.irFile.irLinkPath().toUtf8() + "\n", false);
    emit sgPushCommandToQueue("pname set\r" + preset.presetName().toUtf8() + "\n");

    emit sgProcessCommands();
    emit currentPresetNameChanged();
}

void CPModern::setFirmware(QString fullFilePath)
{
    QUrl url = QUrl::fromLocalFile(fullFilePath);
    emit sgDeviceMessage(DeviceMessageType::FirmwareFilePath, url.path());

    qInfo()<< __FUNCTION__ << "fullFilePath" << fullFilePath;

    if(!Firmware::isFirmwareFile(fullFilePath))
    {
        qWarning() << __FUNCTION__ << "Not firmware file";
        emit sgDeviceError(DeviceErrorType::FirmwareFileError, "Not firmware file.");
        return;
    }

    QFile file(fullFilePath.toUtf8());

    if(file.open(QIODevice::ReadOnly))
    {
        QByteArray baFW = file.read(file.size());
        uploadFirmware(baFW);

        file.close();
    }
    else
    {
        qWarning() << __FUNCTION__ << __LINE__ << "Can not open file " << fullFilePath;
        emit sgDeviceError(DeviceErrorType::FirmwareFileError, "Can't open file.");
    }
}

void CPModern::uploadFirmware(const QByteArray &firmware)
{
    if(firmware.length()>0)
    {
        m_rawFirmwareData = firmware;

        qint64 symbolsToSend = m_rawFirmwareData.size() + 4 * m_rawFirmwareData.size() / uploadBlockSize + 2; // 128\n = 4 * (parts num and 0\n = 2
        qint32 symbolsToRecieve = m_symbolsToRecieve = 0; //QString("REQUEST_NEXT_CHUNK\n").size() * m_rawFirmwareData.size() / fwUploadBlockSize; // REQUEST_CHUNK_SIZE\n = 18

        qDebug() << Q_FUNC_INFO << symbolsToSend;

        emit sgDeviceMessage(DeviceMessageType::FirmwareUpdateStarted);
        emit sgDisableTimeoutTimer();

        m_presetManager.setCurrentState(PresetState::FirmwareUpdate);

        QByteArray baTmp, baSend;
        baSend.append("fwu\r");

        baTmp = m_rawFirmwareData.left(uploadBlockSize);
        m_rawFirmwareData.remove(0, baTmp.length());

        baSend.append(QString("%1\n").arg(baTmp.length()).toUtf8());
        baSend.append(baTmp);

        emit sgSendWithoutConfirmation(baSend, symbolsToSend, symbolsToRecieve);
        emit sgProcessCommands();
    }
}

void CPModern::formatMemory()
{
    emit sgDeviceMessage(DeviceMessageType::FormatMemoryStarted);

    m_presetManager.setCurrentState(PresetState::MemoryFormatting);
    emit sgDisableTimeoutTimer();
    emit sgSendWithoutConfirmation(QString("fsf\r\n").toUtf8());
    emit sgProcessCommands();
}

void CPModern::slIrEnabledChanged()
{
    actualPreset->setIsIrEnabled(IR->moduleEnabled());
    m_presetListModel.updatePreset(actualPreset);
}

void CPModern::setCurrentIrFile(const IrFile &newCurrentIrFile)
{
    actualPresetModern->irFile = newCurrentIrFile;
    emit currentIrFileChanged();
    m_deviceParamsModified = true;
    emit deviceParamsModifiedChanged();

    IR->setImpulseName(actualPresetModern->irFile.irName());

    emit sgPushCommandToQueue("ir link\r" + actualPresetModern->irFile.irName().toUtf8() + "\r" +
                                            actualPresetModern->irFile.irLinkPath().toUtf8() + "\n", false);
    m_presetListModel.updatePreset(actualPreset);
    emit sgProcessCommands();
}

void CPModern::setCurrentPresetName(const QString &newCurrentPresetName)
{
    if (actualPreset->presetName() == newCurrentPresetName)
        return;
    if(newCurrentPresetName.size()>64) actualPreset->setPresetName(newCurrentPresetName.left(64));
    else actualPreset->setPresetName(newCurrentPresetName);
    m_presetListModel.updatePreset(actualPreset);

    emit currentPresetNameChanged();
    m_deviceParamsModified = true;
    emit deviceParamsModifiedChanged();

    emit sgPushCommandToQueue("pname set\r" + actualPreset->presetName().toUtf8() + "\n", false);
    emit sgProcessCommands();
}

//=======================================================================================
//                  ***************Comm handlers************
//=======================================================================================

void CPModern::amtVerCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    QString firmwareVersion = data;

    m_firmwareName += " v." + firmwareVersion;
    emit firmwareNameChanged();

    qInfo() << __FUNCTION__ << firmwareVersion;

    m_actualFirmware = Firmware(firmwareVersion, m_deviceType, FirmwareType::DeviceInternal, "device:/internal");

    qInfo() << "Firmware name: " << m_firmwareName
            << ", version control, minimal: " << m_minimalFirmware.firmwareVersion()
            << " actual: " << m_actualFirmware.firmwareVersion();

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
        emit sgDeviceError(DeviceErrorType::FimrmwareVersionInsufficient, "", {m_actualFirmware.firmwareVersion(), m_minimalFirmware.firmwareVersion(), m_minimalFirmware.path()});
    }
}

void CPModern::getBankPresetCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    m_bank = data.left(2).toUInt();
    m_preset  = data.right(2).toUInt();

    actualPreset->setBankPreset(m_bank, m_preset);

    qInfo() << "bank:" << m_bank << "preset:" << m_preset;
    emit bankPresetChanged();

    // TODO when opens IR manager
    QString presetPath = "bank_" + QString().setNum(m_bank) + "/preset_" + QString().setNum(m_preset);
    emit sgPushCommandToQueue("ls " + presetPath.toUtf8() + "\r\n", false);
    emit sgProcessCommands();
}

void CPModern::getOutputModeCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    quint8 mode = data.toUInt();
    m_outputMode = mode;
    emit outputModeChanged();
}

void CPModern::configModules(const PresetModern &preset)
{
    foreach(AbstractModule* module, m_moduleList)
    {
        module->setUsed(false);
    }
    m_moduleList.clear();

    for(int i=0; i<MAX_PROCESSING_STAGES; i++)
    {
        ModuleType moduleType = static_cast<ModuleType>(preset.presetData.modules_order[i]);

        AbstractModule* modulePtr = typeToModuleMap.value(moduleType);
        if(modulePtr)
        {
            modulePtr->setUsed(true);
            m_moduleList.append(modulePtr);
        }
    }

    DL->setUsed(preset.presetData.reverb_config[0] == ModuleType::DELAY);
    ER->setReverbType(static_cast<ModuleType>(preset.presetData.reverb_config[1]));

    m_modulesListModel.refreshModel(&m_moduleList);
    emit modulesListModelChanged();
    emit processingUsedChanged();
}

void CPModern::setModules()
{
    QByteArray baOrder;

    m_deviceParamsModified = true;
    emit deviceParamsModifiedChanged();

    foreach (AbstractModule* module, m_moduleList)
    {
        QByteArray tempBa = QString().setNum(module->moduleType(), 16).toUtf8();
        if(tempBa.size() == 1) tempBa.push_front("0");
        baOrder.append(tempBa);
    }
    while(baOrder.size() < 20) baOrder.append("0");

    emit sgPushCommandToQueue("mconfig set\r" + baOrder + "\n", false);

    baOrder.clear();
    QByteArray tempBa =  QString().setNum(DL->used() ? ModuleType::DELAY : ModuleType::BYPASS, 16).toUtf8();
    if(tempBa.size() == 1) tempBa.push_front("0");
    baOrder.append(tempBa);

    tempBa =  QString().setNum(ER->reverbType(), 16).toUtf8();
    if(tempBa.size() == 1) tempBa.push_front("0");
    baOrder.append(tempBa);

    emit sgPushCommandToQueue("rvconfig set\r" + baOrder + "\n", false);

    emit sgProcessCommands();
}

void CPModern::pnameCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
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


void CPModern::stateCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    constexpr qsizetype expectedHexSize = sizeof(preset_data_cpmodern_t) * 2;
    if (data.size() != expectedHexSize) {
        qWarning() << Q_FUNC_INFO << "Invalid preset state payload size:" << data.size()
                   << "expected:" << expectedHexSize;
        return;
    }

    const QByteArray rawData = QByteArray::fromHex(data);
    if (rawData.size() != static_cast<qsizetype>(sizeof(preset_data_cpmodern_t))) {
        qWarning() << Q_FUNC_INFO << "Invalid decoded preset state size:" << rawData.size();
        return;
    }

    const QByteArray baPresetData = data;
    preset_data_cpmodern_t presetData{};
    memcpy(&presetData, rawData.constData(), sizeof(presetData));

    MV->setValue(presetData.volume);
    ER->setValues(presetData);
    DL->setValues(presetData);

    foreach (QObject* obj, m_avaliableModulesList)
    {
        AbstractModule* module = dynamic_cast<AbstractModule*>(obj);
        if(module) module->setValues(presetData);
        else qWarning() << Q_FUNC_INFO << "Object is not module!";
    }
    emit deviceUpdatingValues();

    switch(m_presetManager.currentState())
    {
    case PresetState::Copying:
    {
        *copiedPresetModern = *actualPresetModern;
        copiedPresetModern->presetData = PresetModern::charsToPresetData(baPresetData);
        copiedPresetModern->irFile.setIrLinkPath("ir_library"); // Скопированные пресеты могут ссылаться только на библиотеку
        m_presetManager.returnToPreviousState();
        emit presetCopied();
        break;
    }

    case PresetState::Changing:
    {
        m_symbolsToRecieve = 0;
        m_deviceParamsModified = false;
        emit deviceParamsModifiedChanged();

        actualPresetModern->presetData = PresetModern::charsToPresetData(baPresetData);
        *savedPresetModern = *actualPresetModern;
        m_presetListModel.updatePreset(savedPreset);
        m_presetManager.returnToPreviousState();
        configModules(*actualPresetModern);
        emit presetSwitched();
        break;
    }

    case PresetState::SetCompare:
    {
        *comparePresetModern = *actualPresetModern; // name, ir, bank-preset
        comparePresetModern->presetData = PresetModern::charsToPresetData(baPresetData);

        m_presetManager.returnToPreviousState();
        m_presetManager.setCurrentState(PresetState::Compare);
        setPresetData(*savedPresetModern);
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
        actualPresetModern->presetData = PresetModern::charsToPresetData(baPresetData);
        break;
    }
    }
    m_presetListModel.updatePreset(actualPreset);
}


void CPModern::irCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    if(arguments == "info")
    {
        recieveIrInfo(data);
    }

    if(arguments == "download")
    {
        if(data.size()>0)
        {
            QList<QByteArray> dataList = data.split('\r');
            if(dataList.length()==2)
            {
                irDownloaded(dataList.at(0), QByteArray::fromHex(dataList.at(1)));
            }
        }
        m_symbolsToRecieve=0;
        emit sgEnableTimeoutTimer();
    }

    if(arguments == "link")
    {
        QList<QByteArray> dataList = data.split('\r');
        if(dataList.length()==2)
        {
            actualPresetModern->irFile.setIrName(dataList.at(0));
            actualPresetModern->irFile.setIrLinkPath(dataList.at(1));
        }
        else
        {
            actualPresetModern->irFile.clear();
            IR->setImpulseName("INVALID LINK");
            // qWarning() << __FUNCTION__ << "IR File invalid link";
        }
        emit currentIrFileChanged();
    }

    if(arguments == "request_part")
    {
        QByteArray answer;
        if(m_rawIrData.length() > 0)
        {
            QByteArray baTmp = m_rawIrData.left(uploadBlockSize);
            m_rawIrData.remove(0, baTmp.length());

            answer = "ir part_upload " + QString().setNum(baTmp.length()).toUtf8() + "\r";
            answer += baTmp;
            answer += "\n";
            emit sgSendWithoutConfirmation(answer);
        }
        else
        {
            switch(m_presetManager.currentState())
            {
            case PresetState::Importing:
            {
                setPresetData(*actualPresetModern);
                // emit sgPushCommandToQueue("state get\r\n");
                break;
            }
            default:
            {
                m_presetManager.returnToPreviousState();
            }
            }

            emit sgPushCommandToQueue("ls ir_library\r\n", false);
            QString presetPath = "bank_" + QString().setNum(m_bank) + "/preset_" + QString().setNum(m_preset);
            emit sgPushCommandToQueue("ls " + presetPath.toUtf8() + "\r\n", false);

            emit impulseUploaded();
        }
        emit sgProcessCommands();
    }

    if(arguments == "preview")
    {
        if(data == "APPLIED")
            m_presetManager.returnToPreviousState();
    }

    if(arguments == "error")
    {
        emit sgEnableTimeoutTimer();
        m_presetManager.returnToPreviousState();
    }
}

void CPModern::recieveIrInfo(const QByteArray &data)
{
    QList<QByteArray> dataList = data.split('\r');

    if(dataList.size()<3)
    {
        qWarning() << "ir info comm answer has incorrect count of arguments: " << dataList.size();
        return;
    }

    QString irLinkPath = dataList.at(0);
    QString wavName = dataList.at(1);
    qint64 wavSize = m_symbolsToRecieve = QString(dataList.at(2)).toInt();
    qDebug() << "IR name:" << wavName << ", size:" << wavSize;
    switch(m_presetManager.currentState())
    {
        case PresetState::SetCompare:
        case PresetState::Compare:
        {
            actualPresetModern->irFile.setIrName(wavName);
            actualPresetModern->irFile.setIrLinkPath(irLinkPath);
            IR->setImpulseName(wavName);
            break;
        }

        case PresetState::Changing:
        {
            actualPresetModern->irFile.setIrName(wavName);
            actualPresetModern->irFile.setIrLinkPath(irLinkPath);

            savedPresetModern->irFile = actualPresetModern->irFile;
            IR->setImpulseName(wavName);
        }

        case PresetState::Exporting:
        {
            emit m_presetManager.currentStateChanged(); // Для того чтобы экран BUSY правильно отобразил стадию этапа
            emit sgDisableTimeoutTimer();

            m_symbolsToRecieve = wavSize;
            actualPreset->setIrName(wavName);
            break;
        }

        default:
        {
            actualPreset->setIrName(wavName);
            IR->setImpulseName(wavName);
        }
    }
    emit currentIrFileChanged();
    m_presetListModel.updatePreset(actualPreset);
}

void CPModern::irDownloaded(const QString &irPath, const QByteArray &data)
{
    // QByteArray impulseData = QByteArray::fromHex(data);

    switch(m_presetManager.currentState())
    {
        case PresetState::Exporting:
        {
            QUrl url(m_pathToExport);
            actualPresetModern->exportData(m_pathToExport, data);
            emit sgDeviceMessage(DeviceMessageType::PresetExportFinished, url.path());
            m_presetManager.returnToPreviousState();
            break;
        }

        default:{}
    }
}

void CPModern::getPresetListCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    QString fullList = data;

    QStringList separatedList = fullList.split("\r");

    m_presetsList.clear();

    quint8 bankNumber=0;
    quint8 presetNumber=0;

    QStringList::const_iterator it = separatedList.constBegin();
    while (it != separatedList.constEnd())
    {
        PresetModern* currentListPreset = new PresetModern(this);

        currentListPreset->setBankPreset(bankNumber, presetNumber);

        QStringList separatedArgs = (*it).split("|");

        QString irName;

        if(separatedArgs.size()<3)
        {
            qWarning() << "incorrect list record format: " << *it;
            goto ending;
        }

        irName = separatedArgs.at(0);
        currentListPreset->setIrName(irName);
        currentListPreset->setIsIrEnabled(separatedArgs.at(1).toInt());
        currentListPreset->setPresetName(separatedArgs.at(2));

    ending:
        m_presetsList.append(currentListPreset);

        if(presetNumber == m_maxPresetCount-1)
        {
            presetNumber = 0;
            bankNumber++;
        }
        else
        {
            presetNumber++;
        }

        it++;
    }

    m_presetListModel.refreshModel(&m_presetsList);
}

void CPModern::listCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    if(arguments.indexOf("INCORRECT_ARGUMENTS") != -1)
    {
        qWarning() << "Incorrect ls request";
        return;
    }

    if(arguments.indexOf("OPEN_DIR_FAILED") != -1)
    {
        qWarning() << "Device can't open requested directory";
        return;
    }

    QList<QByteArray> dataList = data.split('\r');
    if(arguments.indexOf("ir_library") != -1)
    {
        m_irsInLibrary.clear();
        foreach(auto ba, dataList)
        {
            m_irsInLibrary.append({ba, arguments});
        }
        std::sort(m_irsInLibrary.begin(), m_irsInLibrary.end(),
              [](const IrFile& a, const IrFile& b) -> bool {return a.irName() < b.irName();});
    }
    else
    {
        m_irsInFolder.clear();
        foreach(auto ba, dataList)
        {
            m_irsInFolder.append({ba, arguments});
        }
        std::sort(m_irsInLibrary.begin(), m_irsInLibrary.end(),
                  [](const IrFile& a, const IrFile& b) -> bool {return a.irName() < b.irName();});
    }
    emit irsListChanged();
}

void CPModern::requestNextChunkCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    qDebug() << "remaining part " << m_rawFirmwareData.size();

    if(m_rawFirmwareData.length() > 0)
    {
        QByteArray baSend, baTmp;
        baTmp = m_rawFirmwareData.left(uploadBlockSize);
        m_rawFirmwareData.remove(0, baTmp.length());

        baSend.append(QString("%1\n").arg(baTmp.length()).toUtf8());
        baSend.append(baTmp);

        emit sgSendWithoutConfirmation(baSend);
    }
    else
    {
        // нулевой блок это знак что файл загружен
        emit sgSendWithoutConfirmation("0\n");
    }
    emit sgProcessCommands();
}
//-------------------------------------acknowledegs------------------------------------------

void CPModern::ackPresetChangeCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    // actualPreset.clearWavData();
    // m_presetManager.returnToPreviousState(); // for correct hardware changing

    m_presetManager.setCurrentState(PresetState::Changing);
    pushReadPresetCommands();
    emit sgProcessCommands();
}

void CPModern::ackPresetSavedCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    emit presetSaved();
}

void CPModern::copyCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    if(arguments == "complete")
    {
        emit sgPushCommandToQueue("ls ir_library\r\n", false);
        emit sgPushCommandToQueue("ir info");
        // pushReadPresetCommands();
    }
    else
    {
        qWarning() << "Copy error"; //TODO сообщение пользователю
        emit sgDeviceError(DeviceErrorType::CopyFileError);
    }
}

void CPModern::clipCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    if(arguments.size() > 0)
    {
        if(arguments == "io")
        {
            QStringList separatedList = QString(data).split("\r");
            if(separatedList.size() > 1)
                emit ioClipped(separatedList.at(0).toInt(), separatedList.at(1).toInt());
        }

        if(arguments == "ir")
        {
            QStringList separatedList = QString(data).split("\r");
            if(separatedList.size() > 1)
                emit irClipped(separatedList.at(0).toInt(), separatedList.at(1).toInt());
        }
    }
}

void CPModern::fwuFinishedCommHandler(const QString &command, const QByteArray &arguments, const QByteArray &data)
{
    if(m_presetManager.currentState() == PresetState::FirmwareUpdate)
    {
        emit sgDeviceMessage(DeviceMessageType::FirmwareUpdateFinished);
        m_presetManager.returnToPreviousState();
    }
}

void CPModern::formatFinishedCommHandler(const QString &command, const QByteArray &argument, const QByteArray &data)
{
    qDebug() << __FUNCTION__;
    emit sgDeviceMessage(DeviceMessageType::FormatMemoryFinished);
    m_presetManager.returnToPreviousState();
}
