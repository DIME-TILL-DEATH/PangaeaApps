#include <QMetaEnum>
#include <QStandardPaths>
#include <QPermission>

#include <QGuiApplication>


#ifdef Q_OS_ANDROID
#include <QGeoPositionInfoSource>
#include <QtCore/private/qandroidextras_p.h>
#include "../utils/androidutils.h"
#endif

#include "bleinterface.h"

BleInterface::BleInterface(QObject *parent)
    : AbstractInterface{parent},
    m_control{nullptr},
    m_service{nullptr}
{
#ifdef Q_OS_ANDROID
    appSettings = new QSettings(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                       + "/settings.conf", QSettings::NativeFormat);

    appSettings->setFallbacksEnabled(false);
    appSettings->beginGroup("AutoconnectSettings");
//        m_autoconnectDevicetMAC = appSettings->value("MAC address", 0).toString();
    appSettings->endGroup();

    int size = appSettings->beginReadArray("Unique module names");
    for(int i=0; i<size; ++i)
    {
        appSettings->setArrayIndex(i);

        QString MACAddress = appSettings->value("MAC address").toString();
        QString name = appSettings->value("Name").toString();
        m_moduleUniqueNames.insert(MACAddress, name);
    }
    appSettings->endArray();
#elif defined(Q_OS_IOS)
    appSettings = new QSettings(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                                    + "/settings.plist", QSettings::NativeFormat);

    appSettings->setFallbacksEnabled(false);
    appSettings->beginGroup("AutoconnectSettings");
    appSettings->endGroup();

    int size = appSettings->beginReadArray("Unique module names");
    for(int i=0; i<size; ++i)
    {
        appSettings->setArrayIndex(i);

        QString MACAddress = appSettings->value("MAC address").toString();
        QString name = appSettings->value("Name").toString();
        m_moduleUniqueNames.insert(MACAddress, name);
    }
    appSettings->endArray();
#else
    appSettings = new QSettings(QSettings::UserScope, this);
#endif

    m_deviceDiscoveryAgent = new QBluetoothDeviceDiscoveryAgent(); // parent = this: Main COM uninit tried from another thread

    QBluetoothDeviceDiscoveryAgent::connect(m_deviceDiscoveryAgent, &QBluetoothDeviceDiscoveryAgent::deviceDiscovered,
            this, &BleInterface::addDevice);

    QBluetoothDeviceDiscoveryAgent::connect(m_deviceDiscoveryAgent, &QBluetoothDeviceDiscoveryAgent::errorOccurred,
            this, &BleInterface::deviceScanError);

    QBluetoothDeviceDiscoveryAgent::connect(m_deviceDiscoveryAgent, &QBluetoothDeviceDiscoveryAgent::finished,
            this, &BleInterface::scanTimeout);


    QObject::connect(this, &QObject::destroyed, m_deviceDiscoveryAgent, &QObject::deleteLater);

    m_description = "BLE";
    m_connectionType = DeviceConnectionType::BLE;

    rssiUpdateTimer = new QTimer(this);
    rssiUpdateTimer->setInterval(1000);
    QObject::connect(rssiUpdateTimer, &QTimer::timeout, this, &BleInterface::requestRssi);
}

BleInterface::~BleInterface()
{

}

void BleInterface::startScan()
{
    QCoreApplication *app = QCoreApplication::instance();
#ifdef Q_OS_ANDROID
    if(app)
    {
        constexpr int ANDROID_12_API_LEVEL = 31;
        qInfo() << "Android SDK version: " << QNativeInterface::QAndroidApplication::sdkVersion();
        if (QNativeInterface::QAndroidApplication::sdkVersion() < ANDROID_12_API_LEVEL)
        {
            app->requestPermission(QLocationPermission{}, [this, app](const QPermission &permission)
            {
                if(permission.status() == Qt::PermissionStatus::Granted)
                {
                    qInfo() << "Geolocation permission granted";
                    app->requestPermission(QBluetoothPermission{}, [this](const QPermission &permission)
                    {
                        if(permission.status() == Qt::PermissionStatus::Granted)
                        {
                            qInfo() << "Bluetooth permission granted";
                            if(state() == InterfaceState::Idle)
                            {
                               startDiscovering();
                            }
                        }
                        else
                        {
                            qWarning() << "Bluetooth permission not granted!";
                            emit sgInterfaceUnavaliable(DeviceConnectionType::BLE, "UnknownBleError");
                        }
                    });
                }
                else
                {
                    qWarning() << "Geolocation permission not granted!";
                    emit sgInterfaceUnavaliable(DeviceConnectionType::BLE, "GeolocationPermissionDenied");
                }
            });
        }
        else
        {
            auto checkAndRequestBluetoothPermissions = [this, app]() {
                bool scanGranted = AndroidUtils::checkPermission("android.permission.BLUETOOTH_SCAN");
                bool connectGranted = AndroidUtils::checkPermission("android.permission.BLUETOOTH_CONNECT");
                
                qInfo() << "BLUETOOTH_SCAN granted: " << scanGranted;
                qInfo() << "BLUETOOTH_CONNECT granted: " << connectGranted;
                
                if (scanGranted && connectGranted) {
                    qInfo() << "Bluetooth permissions granted";
                    if(state() == InterfaceState::Idle) {
                        startDiscovering();
                    }
                } else {
                    // Request missing permissions
                    if (!scanGranted) {
                        qInfo() << "Requesting BLUETOOTH_SCAN permission";
                        AndroidUtils::requestPermission("android.permission.BLUETOOTH_SCAN");
                    }
                    if (!connectGranted) {
                        qInfo() << "Requesting BLUETOOTH_CONNECT permission";
                        AndroidUtils::requestPermission("android.permission.BLUETOOTH_CONNECT");
                    }
                    
                    // Re-check after request
                    QTimer::singleShot(500, this, [this]() {
                        bool scanGranted = AndroidUtils::checkPermission("android.permission.BLUETOOTH_SCAN");
                        bool connectGranted = AndroidUtils::checkPermission("android.permission.BLUETOOTH_CONNECT");
                        
                        if (scanGranted && connectGranted) {
                            qInfo() << "Bluetooth permissions now granted";
                            if(state() == InterfaceState::Idle) {
                                startDiscovering();
                            }
                        } else {
                            qWarning() << "Bluetooth permission not granted!";
                            emit sgInterfaceUnavaliable(DeviceConnectionType::BLE, "UnknownBleError");
                        }
                    });
                }
            };
            
            checkAndRequestBluetoothPermissions();
        }
    }
#else

    if(app)
    {
        app->requestPermission(QBluetoothPermission{}, [this](const QPermission &permission)
        {
            if(permission.status() == Qt::PermissionStatus::Granted)
            {
                // qDebug() << "Bluetooth permission granted";
                if(state() == InterfaceState::Idle)
                {
                    startDiscovering();
                }

                if(state() == InterfaceState::PowerOff)
                {
                    QBluetoothLocalDevice device;
                    if(device.hostMode() != QBluetoothLocalDevice::HostPoweredOff)
                    {
                        startDiscovering();
                    }
                    else
                    {
                        QTimer::singleShot(2500, this, &BleInterface::startScan);
                    }
                }
            }
            else
            {
                qWarning() << "Bluetooth permission not granted!";
                sgInterfaceError(QObject::tr("Bluetooth permission not granted!"));
            }
        });
    }
#endif
}

void BleInterface::stopScan()
{
    if(m_deviceDiscoveryAgent)
    {
        m_deviceDiscoveryAgent->stop();
    }
    setState(InterfaceState::Idle);
}

void BleInterface::startDiscovering()
{
#ifndef Q_OS_IOS
    QBluetoothLocalDevice device;

    if(!device.isValid())
    {
        qInfo() << "Bluetooth is not valid";
        emit sgInterfaceUnavaliable(DeviceConnectionType::BLE, "Device is unavaliable");

#if defined(Q_OS_LINUX) || defined(Q_OS_MACOS) || defined(Q_OS_WIN)
        setState(InterfaceState::Unavaliable);
#else
        prevState();
#endif
        return;
    }

    if(device.hostMode() == QBluetoothLocalDevice::HostPoweredOff)
    {
        isAvaliable = false;
        m_qlFoundDevices.clear();
        emit sgDeviceListUpdated(DeviceConnectionType::BLE, m_qlFoundDevices);
        emit sgInterfaceUnavaliable(DeviceConnectionType::BLE, "HostPoweredOff");
#if (defined(Q_OS_LINUX) || defined(Q_OS_MACOS) || defined(Q_OS_WIN)) && not defined(Q_OS_ANDROID)
        setState(InterfaceState::PowerOff);
#else
        device.powerOn();
        prevState();
#endif
        return;
    }
#endif
    
    m_deviceDiscoveryAgent->setLowEnergyDiscoveryTimeout(5000);
    m_deviceDiscoveryAgent->start(QBluetoothDeviceDiscoveryAgent::LowEnergyMethod);

#ifdef Q_OS_MACOS
        m_deviceDiscoveryAgent->setLowEnergyDiscoveryTimeout(5000);
        m_deviceDiscoveryAgent->start();
#endif

    isAvaliable = true;
    setState(InterfaceState::Scanning);
}

void BleInterface::scanTimeout()
{
    checkDevicesAvaliabliy();
    updateBLEDevicesList();

    if(state() == InterfaceState::Scanning)
    {
        qDebug() << "Restart scan";
        startDiscovering();
    }
    else
    {
        qDebug() << "Stop scan";
        m_deviceDiscoveryAgent->stop();
    }
}

void BleInterface::addDevice(const QBluetoothDeviceInfo &device)
{
    QString address;

#ifdef Q_OS_MACOS
    address = device.deviceUuid().toString();
#else
    address = device.address().toString();
#endif

    if(device.name().indexOf("AMT PANGAEA") == 0 )
    {
        if(!m_avaliableDevices.contains(device))
        {
            qInfo() << "Finded BLE Device name: " << device.name() << " Address: " << address;
            m_avaliableDevices.append(device);
            updateBLEDevicesList();
        }
    }
}

void BleInterface::updateBLEDevicesList()
{
  m_qlFoundDevices.clear();

  if(!isAvaliable) return;

  for (const QBluetoothDeviceInfo &currentDevice : m_avaliableDevices)
  {
      QString uniqueName;
      QString strAddress;
#ifdef Q_OS_MACOS
      strAddress = currentDevice.deviceUuid().toString();
#else
     strAddress = currentDevice.address().toString();
#endif

      QString strName = m_moduleUniqueNames.value(strAddress, "");
      if(m_moduleUniqueNames.contains(strAddress) && strName!="")
      {
        uniqueName = "-" + strName;
      }

      DeviceDescription currentDescription{currentDevice.name() + uniqueName, strAddress, DeviceConnectionType::BLE};
      m_qlFoundDevices.append(currentDescription);
  }
  emit sgDeviceListUpdated(DeviceConnectionType::BLE, m_qlFoundDevices);
}

void BleInterface::checkDevicesAvaliabliy()
{
    for(int i=0; i < m_avaliableDevices.size(); i++)
    {
        QString macAddress = m_avaliableDevices.at(i).address().toString();
        const QBluetoothDeviceInfo* dev_ptr = getDeviceByAddress(macAddress);

        if(dev_ptr == nullptr) m_avaliableDevices.removeAt(i);
    }
}

void BleInterface::deviceScanError(QBluetoothDeviceDiscoveryAgent::Error error)
{
    switch(error)
    {
        case QBluetoothDeviceDiscoveryAgent::PoweredOffError:
        {
            qWarning() << __FUNCTION__ << "The Bluetooth adapter is powered off, power it on before doing discovery.";
            emit sgInterfaceUnavaliable(DeviceConnectionType::BLE, "HostPoweredOff");
            break;
        }
        case QBluetoothDeviceDiscoveryAgent::UnknownError:
        {
            qDebug() << __FUNCTION__ << "An unknown error has occurred.";
            emit sgInterfaceUnavaliable(DeviceConnectionType::BLE, "UnknownBleError");
            break;
        }
        case QBluetoothDeviceDiscoveryAgent::LocationServiceTurnedOffError:
        {
            qWarning() << __FUNCTION__ << "Location services turned off";
            emit sgInterfaceUnavaliable(DeviceConnectionType::BLE, "GeolocationIsOff");
            break;
        }
        default:
        {
            QMetaEnum errorString = QMetaEnum::fromType<QBluetoothDeviceDiscoveryAgent::Error>();
            qDebug() << __FUNCTION__ << errorString.valueToKey(error);

            if(state() != InterfaceState::Connected)
            {
                checkDevicesAvaliabliy();
                updateBLEDevicesList();
                startScan();
            }
        }
    }
}

QList<DeviceDescription> BleInterface::discoveredDevicesList()
{
    return m_qlFoundDevices;
}

bool BleInterface::connect(DeviceDescription device)
{
        m_connectedDevice = device;
        setState(InterfaceState::Connecting);

        slStartConnect(device.address());
        // emit sgConnectionStarted();

        return true;
}

void BleInterface::slStartConnect(QString address)
{
    qDebug() << "Trying to connect, address: " << address;

    const QBluetoothDeviceInfo* deviceToConnect = getDeviceByAddress(address);

    if(deviceToConnect == nullptr)
    {
        qDebug() << "Device is unavalibale";
        emit sgDeviceUnavaliable(DeviceConnectionType::BLE, "nullPointer");
        prevState();
        startScan();
        return;
    }

    emit sgConnectionStarted();

#ifdef Q_OS_MACOS
    m_currentDeviceAddress = deviceToConnect->deviceUuid().toString();
#else
    m_currentDeviceAddress = deviceToConnect->address().toString();
#endif

    appSettings->setFallbacksEnabled(false);
    appSettings->beginGroup("AutoconnectSettings");
    appSettings->setValue("BLE_address", m_currentDeviceAddress);
    appSettings->endGroup();
    appSettings->sync();

    m_moduleName = m_moduleUniqueNames.value(m_currentDeviceAddress, "");

    setState(InterfaceState::UpdateModuleName);
    emit sgModuleNameUpdated(m_moduleName);

    if (m_control)
    {
        m_control->disconnectFromDevice();
        disconnect(m_control, &QLowEnergyController::rssiRead, this, &BleInterface::rssiReaded);
        disconnect(m_control, &QLowEnergyController::connectionUpdated, this, &BleInterface::connectionParametersUpdated);
        delete m_control;
        m_control = 0;
    }

    m_control = QLowEnergyController::createCentral(*deviceToConnect, this);
    m_control->setRemoteAddressType(QLowEnergyController::RandomAddress);

    qDebug() << "BLE thread" << thread();
    qDebug() << "control thread" << m_control->thread();

    QBluetoothDeviceDiscoveryAgent::connect(m_control, &QLowEnergyController::connected,
            this, &BleInterface::deviceConnected);

    QBluetoothDeviceDiscoveryAgent::connect(m_control, &QLowEnergyController::disconnected,
            this, &BleInterface::deviceDisconnected);

    QBluetoothDeviceDiscoveryAgent::connect(m_control, &QLowEnergyController::serviceDiscovered,
            this, &BleInterface::serviceDiscovered);

    QBluetoothDeviceDiscoveryAgent::connect(m_control, &QLowEnergyController::discoveryFinished,
            this, &BleInterface::serviceScanDone);

    QBluetoothDeviceDiscoveryAgent::connect(m_control, &QLowEnergyController::errorOccurred,
            this, &BleInterface::controllerError);


    qDebug() << m_control->state();
    m_control->connectToDevice();
    setState(Connecting);
}

void BleInterface::deviceConnected()
{
    QLowEnergyConnectionParameters connectionParams;
    connectionParams.setIntervalRange(20, 75);  //10, 25
    m_control->requestConnectionUpdate(connectionParams);
    QObject::connect(m_control, &QLowEnergyController::connectionUpdated, this, &BleInterface::connectionParametersUpdated);

#if defined(Q_OS_ANDROID) | defined(Q_OS_IOS) | defined(Q_OS_MACOS)
    m_control->readRssi();
    QObject::connect(m_control, &QLowEnergyController::rssiRead, this, &BleInterface::rssiReaded);
#endif

    dataToWrite.clear();
    m_queuedWriteBytes = 0;
    m_writeInFlight = false;

    setState(Connected);
    m_control->discoverServices();
}

void BleInterface::serviceDiscovered(const QBluetoothUuid &gatt)
{
    if(gatt==QBluetoothUuid(QUuid(UARTSERVICEUUID)))
    {
        m_bFoundUARTService =true;
        qDebug() << "UART service found!";
    }
    qDebug() << __FUNCTION__ << gatt;
}

void BleInterface::serviceScanDone()
{
    delete m_service;
    m_service=0;

    if(m_bFoundUARTService)
    {
        m_service = m_control->createServiceObject(QBluetoothUuid(QUuid(UARTSERVICEUUID)),this);
    }

    if(!m_service)
    {
        qDebug() <<"UART service not found";
        return;
    }

    QBluetoothDeviceDiscoveryAgent::connect(m_service, &QLowEnergyService::stateChanged,
            this, &BleInterface::serviceStateChanged);
    QBluetoothDeviceDiscoveryAgent::connect(m_service, &QLowEnergyService::characteristicChanged,
            this, &BleInterface::updateData);
    QBluetoothDeviceDiscoveryAgent::connect(m_service, &QLowEnergyService::descriptorWritten,
            this, &BleInterface::confirmedDescriptorWrite);
    QBluetoothDeviceDiscoveryAgent::connect(m_service, &QLowEnergyService::errorOccurred,
            this, &BleInterface::serviceError);
    QBluetoothDeviceDiscoveryAgent::connect(m_service, &QLowEnergyService::characteristicWritten,
            this, &BleInterface::characteristicWritten);

    m_service->discoverDetails();
    setState(ServiceFound);
}


void BleInterface::deviceDisconnected()
{
    qWarning() << "Remote device disconnected(UART service disconnected)";

    dataToWrite.clear();
    m_queuedWriteBytes = 0;
    m_writeInFlight = false;
    rssiUpdateTimer->stop();
    emit sgInterfaceDisconnected(m_connectedDevice);
    emit sgInterfaceError("Remote device disconnected");
}

void BleInterface::controllerError(QLowEnergyController::Error error)
{
    qDebug() << "Cannot connect to remote device.";
    qWarning() << "Controller Error:" << error;
    emit sgInterfaceError("Controller error");
}

void BleInterface::serviceStateChanged(QLowEnergyService::ServiceState s)
{
    switch(s)
    {
    case QLowEnergyService::RemoteServiceDiscovered:
    {
       const QLowEnergyCharacteristic TxChar = m_service->characteristic(QBluetoothUuid(QUuid(TXUUID)));
       const QLowEnergyCharacteristic  RxChar = m_service->characteristic(QBluetoothUuid(QUuid(RXUUID)));

       const QLowEnergyDescriptor m_notificationDescTx = TxChar.clientCharacteristicConfiguration();
       if (m_notificationDescTx.isValid())
       {
           m_service->writeDescriptor(m_notificationDescTx, QByteArray::fromHex("0100"));
       }
       processWriteQueue();
       break;
    }
    default:
        //nothing for now
        break;
    }
}

void BleInterface::updateData(const QLowEnergyCharacteristic &c,const QByteArray &value)
{
    // ignore any other characteristic change
    if (c.uuid() != QBluetoothUuid(QUuid(TXUUID)))
           return;

    emit sgNewData(value);
}

void BleInterface::confirmedDescriptorWrite(const QLowEnergyDescriptor &d,
                                         const QByteArray &value)
{
    if (d.isValid() && d == m_notificationDescTx && value == QByteArray("0000"))
    {
        m_control->disconnectFromDevice();

        if(m_service != nullptr)
        {
            delete m_service;
            m_service = 0;
        }
    }
    setState(AcquireData);

    emit sgInterfaceConnected(m_connectedDevice);
}

void BleInterface::connectionParametersUpdated(const QLowEnergyConnectionParameters &newParameters)
{
    qInfo() << "Connection parameters updated, intervals:"
            << newParameters.minimumInterval()
            << newParameters.maximumInterval()
            << " supervision timeout:" << newParameters.supervisionTimeout()
            << " latency" << newParameters.latency();
}

void BleInterface::write(const QByteArray &data)
{
    if(data.isEmpty())
        return;

    if(m_queuedWriteBytes + data.size() > MaxQueuedWriteBytes)
    {
        emit sgInterfaceError(tr("Bluetooth write queue limit exceeded"));
        return;
    }

    dataToWrite.enqueue(data);
    m_queuedWriteBytes += data.size();
    processWriteQueue();
}

void BleInterface::processWriteQueue()
{
    if(m_writeInFlight || dataToWrite.isEmpty() || !m_service)
        return;

    if(m_service->state() != QLowEnergyService::RemoteServiceDiscovered)
        return;

    const QLowEnergyCharacteristic rxChar =
        m_service->characteristic(QBluetoothUuid(QUuid(RXUUID)));
    if(!rxChar.isValid())
    {
        dataToWrite.clear();
        m_queuedWriteBytes = 0;
        emit sgInterfaceError(tr("Bluetooth UART write characteristic is unavailable"));
        return;
    }

    m_writeInFlight = true;
    m_service->writeCharacteristic(rxChar, dataToWrite.head(),
                                   QLowEnergyService::WriteWithResponse);
}

void BleInterface::characteristicWritten(const QLowEnergyCharacteristic &characteristic,
                                         const QByteArray &newValue)
{
    Q_UNUSED(newValue);

    if(characteristic.uuid() != QBluetoothUuid(QUuid(RXUUID)) || !m_writeInFlight)
        return;

    if(!dataToWrite.isEmpty())
    {
        const QByteArray completed = dataToWrite.dequeue();
        m_queuedWriteBytes -= completed.size();
    }
    m_writeInFlight = false;
    processWriteQueue();
}

void BleInterface::serviceError(QLowEnergyService::ServiceError newError)
{
    qWarning() << "UART BLE service error: " << newError;
    dataToWrite.clear();
    m_queuedWriteBytes = 0;
    m_writeInFlight = false;
    emit sgInterfaceError(tr("Bluetooth UART service write failed"));
}

void BleInterface::disconnectFromDevice()
{
    qDebug() << "BLE disconnecting from device";

    dataToWrite.clear();
    m_queuedWriteBytes = 0;
    m_writeInFlight = false;

    if (m_control)
    {
        m_control->disconnectFromDevice();
        QBluetoothDeviceDiscoveryAgent::disconnect(m_control, nullptr, nullptr, nullptr);
    }

    if(m_service)
    {
        QBluetoothDeviceDiscoveryAgent::disconnect(m_service, nullptr, nullptr, nullptr);
    }

    emit sgInterfaceDisconnected(m_connectedDevice);
    setState(InterfaceState::Idle);
    m_avaliableDevices.clear();
}

const QBluetoothDeviceInfo *BleInterface::getDeviceByAddress(const QString &address)
{
    for(int i=0; i< m_deviceDiscoveryAgent->discoveredDevices().size(); i++)
    {
        QString devAddress;
#ifdef Q_OS_MACOS
        devAddress = m_deviceDiscoveryAgent->discoveredDevices().at(i).deviceUuid().toString();
#else
        devAddress = m_deviceDiscoveryAgent->discoveredDevices().at(i).address().toString();
#endif
        if(devAddress == address)
            return &m_deviceDiscoveryAgent->discoveredDevices().at(i);
    }
    return nullptr;
}

void BleInterface::setModuleName(QString name)
{
    qInfo() << "Settling unique module name:" << name << " to MAC:" << m_currentDeviceAddress;
    if(name != m_moduleName)
    {
        m_moduleName = name;

        m_moduleUniqueNames.insert(m_currentDeviceAddress, m_moduleName);

#if  defined(Q_OS_ANDROID)
        QSettings settings(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                           + "/settings.conf", QSettings::NativeFormat);
#elif defined(Q_OS_IOS)
        QSettings settings(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                                        + "/settings.plist", QSettings::NativeFormat);
#else
        QSettings settings(QSettings::UserScope);
#endif
        settings.setFallbacksEnabled(false);
        int i=0;

        settings.beginWriteArray("Unique module names");
        for(QHash<QString, QString>::iterator it=m_moduleUniqueNames.begin(); it!=m_moduleUniqueNames.end(); ++it)
        {
            settings.setArrayIndex(i);
            settings.setValue("MAC address", it.key());
            settings.setValue("Name", it.value());
            i++;
        }
        settings.endArray();
        settings.sync();
    }
}

const QString &BleInterface::moduleName() const
{
    return m_moduleName;
}

void BleInterface::rssiMeasuring(bool isEnabled)
{
    if(isEnabled) rssiUpdateTimer->start();
    else rssiUpdateTimer->stop();
}

void BleInterface::requestRssi()
{
#if defined(Q_OS_ANDROID) | defined(Q_OS_IOS) | defined(Q_OS_MACOS)
    if(m_control)
        m_control->readRssi();
#endif
}
