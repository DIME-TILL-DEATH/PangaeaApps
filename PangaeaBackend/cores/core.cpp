#include <QDir>
#include <QStandardPaths>

#include <QFile>


#include "core.h"

#include "cplegacy.h"
#include "cpmodern.h"
#include "lapreamp.h"
#include "cp100fx.h"

Core::Core(QObject *parent) : QObject(parent)
{
    timeoutTimer = new QTimer(this);
    connect(timeoutTimer, &QTimer::timeout, this, &Core::recieveTimeout);

    m_chunkTimer = new QTimer(this);
    m_chunkTimer->setSingleShot(true);
    connect(m_chunkTimer, &QTimer::timeout, this, &Core::sendNextChunk);
}

void Core::disconnectFromDevice()
{
    timeoutTimer->stop();
    m_chunkTimer->stop();
    m_activeCommand.clear();
    m_activeCommandOffset = 0;
    m_hasActiveCommand = false;

    commandsPending.clear();
    commandsSended.clear();
    m_pendingCommandBytes = 0;

    if(currentDevice)
    {
        emit sgCurrentDeviceChanged(nullptr);
        currentDevice->deleteLater();
        currentDevice = nullptr;
    }
    emit sgReadyToDisconnect();
}

void Core::slInterfaceConnected(DeviceDescription interfaceDescription)
{
    m_currentConnectionType = interfaceDescription.connectionType();

    timeoutTimer->start(1000);

    pushCommandToQueue("amtdev");
    processCommands();
}

void Core::parseInputData(QByteArray ba)
{
    // qInfo() << "->" << __FUNCTION__ << ":" << ba;

    if(symbolsToRecieve > 0)
    {
        symbolsRecieved += ba.size()/2; // 1 byte = 2 symbols, 0xFF
    }
    else symbolsRecieved = 0;

    updateProgressBar();

    if(currentDevice)
    {
        emit sgReadFromInterface(ba);
    }

    QList<QByteArray> parseResult;
    if(amtDevParser.getParse(ba, &parseResult))
    {
        if(currentDevice)
        {
            emit sgCurrentDeviceChanged(nullptr);
            delete currentDevice;
            currentDevice = nullptr;
        }

        DeviceType deviceType = static_cast<DeviceType>(parseResult.at(0).toUInt());

        switch(deviceType)
        {
        case DeviceType::MODERN_CP: currentDevice = new CPModern(this); break;
        case DeviceType::LA3: currentDevice = new LAPreamp(this); break;
        case DeviceType::CP100FX: currentDevice = new Cp100fx(this, Cp100fx::MONO_MOD); break;
        case DeviceType::CP100FX_S: currentDevice = new Cp100fx(this, Cp100fx::STEREO_MOD); break;
        default: currentDevice = new CPLegacy(this);
        }

        connect(currentDevice, &AbstractDevice::sgDeviceInstanciated, this, &Core::slDeviceInstanciated, Qt::QueuedConnection);
        currentDevice->initDevice(deviceType);
        timeoutTimer->setInterval(10000);

        if(commandsSended.size()>0) commandsSended.removeFirst();
    }
}

void Core::slCommandsRecieved(QList<QByteArray> recievedAnswer)
{
    foreach(QByteArray answer, recievedAnswer)
    {
        for(int i=0; i < commandsSended.size(); i++)
        {
            if(commandsSended.at(i).indexOf(answer) == 0)
            {
                commandsSended.remove(i);
            }
        }
    }
    processCommands();
}

void Core::slDeviceInstanciated()
{
    connect(currentDevice, &AbstractDevice::sgWriteToInterface, this, &Core::sgWriteToInterface, Qt::QueuedConnection);
    connect(currentDevice, &AbstractDevice::sgCommandsRecieved, this, &Core::slCommandsRecieved, Qt::QueuedConnection);
    connect(this, &Core::sgReadFromInterface, currentDevice, &AbstractDevice::parseAnswers, Qt::QueuedConnection);
    connect(currentDevice, &AbstractDevice::sgPushCommandToQueue, this, &Core::pushCommandToQueue, Qt::QueuedConnection);
    connect(currentDevice, &AbstractDevice::sgSendWithoutConfirmation, this, &Core::sendWithoutConfirmation, Qt::QueuedConnection);
    connect(currentDevice, &AbstractDevice::sgProcessCommands, this, &Core::processCommands, Qt::QueuedConnection);
    connect(currentDevice, &AbstractDevice::sgDisconnect, this, &Core::disconnectFromDevice, Qt::QueuedConnection);
    connect(currentDevice, &AbstractDevice::sgRequestNewestFirmware, this, &Core::sgRequestNewestFirmware, Qt::QueuedConnection);

    // Parameter changes made during device construction are buffered until the
    // device has completed instantiation. Mock responses are delivered through
    // their own event loop, so UI startup does not require a blocking delay.
    currentDevice->setParametersReady(true);

    currentDevice->readFullState();

    emit sgCurrentDeviceChanged(currentDevice);
}

void Core::pushCommandToQueue(QByteArray command, bool finalize)
{
    if(finalize) command.append("\r\n"); // \r

    if(command.size() > MaxPendingCommandBytes - m_pendingCommandBytes)
    {
        qWarning() << "Core command queue limit exceeded";
        emit sgExchangeError();
        return;
    }
    commandsPending.append(command);
    m_pendingCommandBytes += command.size();
    calculateSendVolume();
}

void Core::sendWithoutConfirmation(QByteArray data, qint64 dataSizeToSend, qint64 dataSizeToRecieve)
{
    if(dataSizeToSend > -1) symbolsToSend = dataSizeToSend;

    if(dataSizeToRecieve > -1) symbolsToRecieve = dataSizeToRecieve;

    commandsSended.clear();
    if(data.size() > MaxPendingCommandBytes - m_pendingCommandBytes)
    {
        qWarning() << "Core command queue limit exceeded";
        emit sgExchangeError();
        return;
    }
    commandsPending.append(data);
    m_pendingCommandBytes += data.size();
}

void Core::calculateSendVolume()
{
    symbolsSended = 0;
    symbolsToSend = 0;
    QByteArray baTmp;
    foreach(baTmp, commandsPending)
    {
        symbolsToSend += baTmp.length();
    }
}

void Core::processCommands()
{
    if(m_hasActiveCommand || commandsSended.count() > 0)
        return;

    if(commandsPending.isEmpty())
    {
        if(symbolsSended >= symbolsToSend)
            emit sgInterfaceTransmittingDataFinished();
        return;
    }

    m_activeCommand = commandsPending.takeFirst();
    m_activeCommandOffset = 0;

    switch(m_currentConnectionType)
    {
    case DeviceConnectionType::USB:
        m_chunkSize = 512;
        m_chunkDelayMs = 50;
        break;
    case DeviceConnectionType::BLE:
        m_chunkSize = 120;
        m_chunkDelayMs = 150;
        break;
    default:
        m_chunkSize = 512;
        m_chunkDelayMs = 50;
        break;
    }

    m_hasActiveCommand = true;
    emit sgInterfaceTransmittingData();
    sendNextChunk();
}

void Core::sendNextChunk()
{
    if(!m_hasActiveCommand)
        return;

    const qint64 remaining = m_activeCommand.size() - m_activeCommandOffset;
    if(remaining <= 0)
    {
        m_pendingCommandBytes -= m_activeCommand.size();
        commandsSended.append(m_activeCommand);
        m_activeCommand.clear();
        m_activeCommandOffset = 0;
        m_hasActiveCommand = false;
        return;
    }

    const qint64 chunkLength = qMin<qint64>(m_chunkSize, remaining);
    sendCommand(m_activeCommand.mid(m_activeCommandOffset, chunkLength));
    m_activeCommandOffset += chunkLength;

    // Restart the protocol response timeout for each accepted application chunk.
    timeoutTimer->start();

    if(m_activeCommandOffset < m_activeCommand.size())
    {
        m_chunkTimer->start(m_chunkDelayMs);
        return;
    }

    m_pendingCommandBytes -= m_activeCommand.size();
    commandsSended.append(m_activeCommand);
    m_activeCommand.clear();
    m_activeCommandOffset = 0;
    m_hasActiveCommand = false;
}

void Core::sendCommand(QByteArray val)
{
    symbolsSended += val.size();
    emit sgWriteToInterface(val);

    updateProgressBar();
}

void Core::updateProgressBar()
{
    if(currentDevice) symbolsToRecieve = currentDevice->symbolsToRecieve();


    const qint64 totalSymbols = symbolsToSend + symbolsToRecieve;
    const qint64 completedSymbols = symbolsSended + symbolsRecieved;
    const float fVal = totalSymbols > 0
        ? static_cast<float>(completedSymbols) / static_cast<float>(totalSymbols)
        : 0.0f;

    // qDebug() << Q_FUNC_INFO << "send:" << symbolsSended << symbolsToSend << "recieved:" << symbolsRecieved << symbolsToRecieve << "fval:" << fVal;
    emit sgSetProgress(fVal, "");
}

void Core::recieveTimeout()
{
    if(commandsSended.size()>0)
    {
        QByteArray commandWithoutAnswer = commandsSended.first();

        sendCount++;
        qInfo("!!!!!!!!!!!!!!!!! recieve timeout, attempt=%d !!!!!!!!!!!!!!!!!", sendCount);

        sendCommand(commandWithoutAnswer);

        if(sendCount>3)
        {
            sendCount = 0;


            commandsPending.clear();
            commandsSended.clear();
            emit sgExchangeError();

            disconnectFromDevice();
            return;
        }
    }
    else
    {
        sendCount = 0;
    }
}

void Core::uploadFirmware(Firmware *newFirmware)
{
    if(currentDevice)
    {
        if(!newFirmware->checkData())
        {
            emit currentDevice->sgDeviceError(DeviceErrorType::FirmwareFileError, QObject::tr("data corrupted"));
            return;
        }

        emit currentDevice->sgDeviceMessage(DeviceMessageType::FirmwareFilePath, "Firmware ver.: " + newFirmware->firmwareVersion());
        currentDevice->uploadFirmware(newFirmware->rawData());
    }
}
