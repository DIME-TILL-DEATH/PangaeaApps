#include <QThread>
#include <QDir>
#include <QStandardPaths>

#include <QFile>

#include <QtGui/QGuiApplication>

#include "core.h"

#include "cplegacy.h"
#include "cpmodern.h"
#include "lapreamp.h"
#include "cp100fx.h"

Core::Core(QObject *parent) : QObject(parent)
{
    timeoutTimer = new QTimer(this);
    connect(timeoutTimer, &QTimer::timeout, this, &Core::recieveTimeout);
}

void Core::disconnectFromDevice()
{
    timeoutTimer->stop();

    commandsPending.clear();
    commandsSended.clear();

    if(currentDevice)
    {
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
            delete(currentDevice);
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
    currentDevice->moveToThread(QGuiApplication::instance()->thread());

    connect(currentDevice, &AbstractDevice::sgWriteToInterface, this, &Core::sgWriteToInterface, Qt::QueuedConnection);
    connect(currentDevice, &AbstractDevice::sgCommandsRecieved, this, &Core::slCommandsRecieved, Qt::QueuedConnection);
    connect(this, &Core::sgReadFromInterface, currentDevice, &AbstractDevice::parseAnswers, Qt::QueuedConnection);
    connect(currentDevice, &AbstractDevice::sgPushCommandToQueue, this, &Core::pushCommandToQueue, Qt::QueuedConnection);
    connect(currentDevice, &AbstractDevice::sgSendWithoutConfirmation, this, &Core::sendWithoutConfirmation, Qt::QueuedConnection);
    connect(currentDevice, &AbstractDevice::sgProcessCommands, this, &Core::processCommands, Qt::QueuedConnection);
    connect(currentDevice, &AbstractDevice::sgDisconnect, this, &Core::disconnectFromDevice, Qt::QueuedConnection);
    connect(currentDevice, &AbstractDevice::sgRequestNewestFirmware, this, &Core::sgRequestNewestFirmware, Qt::QueuedConnection);

    if(m_currentConnectionType == DeviceConnectionType::Offline)
    {
        // Подождать пока прогрузится интерфейс, тк MOCK устройства отвечают слишком быстро в том же потоке
        // TODO возможно нужны сигналы подтверждения от loader
        QThread::msleep(100);

        ControlValue::delayedSend = false;
    }
    switch(m_currentConnectionType)
    {
    case DeviceConnectionTypeEnum::USB:
    {
        ControlValue::delayedSend = false;
        break;
    }
    case DeviceConnectionTypeEnum::Offline:
    {
        QThread::msleep(100);
        ControlValue::delayedSend = false;
        break;
    }
    default: ControlValue::delayedSend = false;
    }

    currentDevice->readFullState();

    emit sgCurrentDeviceChanged(currentDevice);
}

void Core::pushCommandToQueue(QByteArray command, bool finalize)
{
    if(finalize) command.append("\r\n"); // \r

    commandsPending.append(command);
    calculateSendVolume();
}

void Core::sendWithoutConfirmation(QByteArray data, qint64 dataSizeToSend, qint64 dataSizeToRecieve)
{
    if(dataSizeToSend > -1) symbolsToSend = dataSizeToSend;

    if(dataSizeToRecieve > -1) symbolsToRecieve = dataSizeToRecieve;

    commandsSended.clear();
    commandsPending.append(data);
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
    if(commandsSended.count()>0) return;

    if(commandsPending.size()>0)
    {
        QByteArray commandToSend = commandsPending.takeFirst();

        int chunckSize;
        int sleepTime;


        switch(m_currentConnectionType)
        {
        // case DeviceDescription::DeviceConnectionType::USBManual:
        case DeviceConnectionType::USB:
        {
            chunckSize=512;
            sleepTime=50;
            break;
        }
        case DeviceConnectionType::BLE:
        {
            chunckSize= 120;
            sleepTime=150;
            break;
        }

        default:
        {
            chunckSize=512;
            sleepTime=50;
        }
        }

        if((commandToSend.length() > chunckSize))
        {
            if(currentDevice)
            {
                for(int sendPosition=0; sendPosition < commandToSend.length(); sendPosition += chunckSize)
                {
                    timeoutTimer->stop();
                    sendCommand(commandToSend.mid(sendPosition, chunckSize));
                    // QCoreApplication::processEvents();
                    QThread::msleep(sleepTime);
                    timeoutTimer->start();
                }
            }
        }
        else
        {
            sendCommand(commandToSend);
        }

        emit sgInterfaceTransmittingData();
        commandsSended.append(commandToSend);
    }
    else
    {
        if(symbolsSended >= symbolsToSend)
        {
            emit sgInterfaceTransmittingDataFinished();
        }
    }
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
            emit sgCurrentDeviceChanged(nullptr);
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
