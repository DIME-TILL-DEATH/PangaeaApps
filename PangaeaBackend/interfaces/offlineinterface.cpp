#include "offlineinterface.h"

#include <QDebug>
#include <QTimer>

#include "mockcp16legacy.h"
#include "mockcp16modern.h"
#include "mockla3.h"
#include "mockcp100fx.h"

MockWorkerHost::MockWorkerHost(QObject *parent)
    : QObject{parent}
{
}

void MockWorkerHost::initialize(const QString &deviceName)
{
    Q_ASSERT(QThread::currentThread() == thread());

    if(deviceName == MockCP16Legacy::mockName())
        m_device = new MockCP16Legacy(this);
    else if(deviceName == MockCP16Modern::mockName())
        m_device = new MockCP16Modern(this);
    else if(deviceName == MockLa3::mockName())
        m_device = new MockLa3(this);
    else if(deviceName == MockCP100fx::mockName())
        m_device = new MockCP100fx(Cp100fx::MONO_MOD, this);
    else if(deviceName == MockCP100fx::mockName() + "-S")
        m_device = new MockCP100fx(Cp100fx::STEREO_MOD, this);
    else
    {
        emit initializationFailed();
        return;
    }

    QObject::connect(m_device, &AbstractMockDevice::answerReady,
                     this, &MockWorkerHost::answerReady, Qt::DirectConnection);
    emit ready();
}

void MockWorkerHost::writeToDevice(const QByteArray &data)
{
    Q_ASSERT(QThread::currentThread() == thread());
    if(m_device)
        m_device->writeToDevice(data);
}

OfflineInterface::OfflineInterface(QObject *parent)
    : AbstractInterface{parent}
{
}

OfflineInterface::~OfflineInterface()
{
    if(m_mockThread)
        disconnectFromDevice();

    // A regular disconnect is asynchronous; join any retiring worker threads
    // here so no running QThread outlives its owner.
    for(QThread *thread : m_retiringThreads)
    {
        if(thread)
        {
            thread->requestInterruption();
            thread->quit();
            thread->wait();
        }
    }
    m_retiringThreads.clear();
}

void OfflineInterface::startScan()
{
    m_discoveredDevicesList.append({DeviceDescription(MockCP16Legacy::mockName(), "virtual", DeviceConnectionType::Offline)});
    m_discoveredDevicesList.append({DeviceDescription(MockCP16Modern::mockName(), "virtual", DeviceConnectionType::Offline)});
    m_discoveredDevicesList.append({DeviceDescription(MockLa3::mockName(), "virtual", DeviceConnectionType::Offline)});
#if !defined(Q_OS_ANDROID) && !defined(Q_OS_IOS)
    m_discoveredDevicesList.append({DeviceDescription(MockCP100fx::mockName(), "virtual", DeviceConnectionType::Offline)});
    m_discoveredDevicesList.append({DeviceDescription(MockCP100fx::mockName() + "-S", "virtual", DeviceConnectionType::Offline)});
#endif
    emit sgDeviceListUpdated(DeviceConnectionType::Offline, m_discoveredDevicesList);
}

void OfflineInterface::stopScan()
{
}

QList<DeviceDescription> OfflineInterface::discoveredDevicesList()
{
    return m_discoveredDevicesList;
}

bool OfflineInterface::connect(DeviceDescription device)
{
    if(m_mockThread)
        disconnectFromDevice();

    m_mockThread = new QThread(this);
    m_mockThread->setObjectName("Mock thread");
    m_mockHost = new MockWorkerHost;

    m_mockHost->moveToThread(m_mockThread);
    if(m_mockHost->thread() != m_mockThread)
    {
        delete m_mockHost;
        m_mockHost = nullptr;
        delete m_mockThread;
        m_mockThread = nullptr;
        emit sgInterfaceError(tr("Unable to move Offline Mock host to its thread"));
        return false;
    }

    const quint64 sessionId = ++m_mockSessionId;
    QObject::connect(m_mockThread, &QThread::finished,
                     m_mockHost, &QObject::deleteLater);
    QObject::connect(m_mockThread, &QThread::started,
                     m_mockHost, [host = m_mockHost, name = device.name()]() {
                         host->initialize(name);
                         QTimer::singleShot(0, host, []() {
                             if(QThread::currentThread()->isInterruptionRequested())
                                 QThread::currentThread()->quit();
                         });
                     }, Qt::DirectConnection);
    QObject::connect(m_mockHost, &MockWorkerHost::ready,
                     this, [this, sessionId, device]() {
                         if(sessionId == m_mockSessionId)
                         {
                             qInfo() << "Virtual device connected" << device.name();
                             setState(InterfaceState::Connected);
                             emit sgInterfaceConnected(device);
                         }
                     }, Qt::QueuedConnection);
    QObject::connect(m_mockHost, &MockWorkerHost::initializationFailed,
                     this, [this, sessionId]() {
                         if(sessionId == m_mockSessionId)
                         {
                             emit sgInterfaceError(tr("Unable to initialize Offline Mock device"));
                         }
                     }, Qt::QueuedConnection);
    QObject::connect(m_mockHost, &MockWorkerHost::answerReady,
                     this, [this, sessionId](const QByteArray &data) {
                         if(sessionId == m_mockSessionId)
                             emit sgNewData(data);
                     }, Qt::QueuedConnection);
    QObject::connect(this, &OfflineInterface::sgWriteToMock,
                     m_mockHost, &MockWorkerHost::writeToDevice, Qt::QueuedConnection);

    m_mockThread->start();
    return true;
}

void OfflineInterface::disconnectFromDevice()
{
    ++m_mockSessionId;
    if(m_mockThread)
    {
        QThread *thread = m_mockThread;
        MockWorkerHost *host = m_mockHost;
        m_mockThread = nullptr;
        m_mockHost = nullptr;

        if(host)
        {
            QObject::disconnect(this, &OfflineInterface::sgWriteToMock,
                                host, &MockWorkerHost::writeToDevice);
            QObject::disconnect(host, nullptr, this, nullptr);
        }

        m_retiringThreads.append(thread);
        QObject::connect(thread, &QThread::finished, this, [this, thread]() {
            m_retiringThreads.removeAll(thread);
            thread->deleteLater();
        });
        thread->requestInterruption();
        thread->quit();
    }

    emit sgInterfaceDisconnected(m_connectedDevice);
    setState(InterfaceState::Idle);
}

void OfflineInterface::write(const QByteArray &data)
{
    if(!m_mockHost || !m_mockThread)
    {
        emit sgInterfaceError(tr("Offline Mock device is not connected"));
        return;
    }

    emit sgWriteToMock(data);
}
