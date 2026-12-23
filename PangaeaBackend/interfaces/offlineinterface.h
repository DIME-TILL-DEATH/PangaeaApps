#ifndef OFFLINEINTERFACE_H
#define OFFLINEINTERFACE_H

#include <QThread>

#include "abstractinterface.h"
#include "abstractmockdevice.h"

class MockWorkerHost : public QObject
{
    Q_OBJECT
public:
    explicit MockWorkerHost(QObject *parent = nullptr);

public slots:
    void initialize(const QString &deviceName);
    void writeToDevice(const QByteArray &data);

signals:
    void ready();
    void initializationFailed();
    void answerReady(const QByteArray &data);

private:
    AbstractMockDevice *m_device{nullptr};
};

class OfflineInterface : public AbstractInterface
{
    Q_OBJECT
public:
    explicit OfflineInterface(QObject *parent = nullptr);
    ~OfflineInterface() override;

    void startScan() override;
    void stopScan() override;
    QList<DeviceDescription> discoveredDevicesList() override;
    bool connect(DeviceDescription device) override;
    void disconnectFromDevice() override;
    void write(const QByteArray& data) override;

signals:
    void sgWriteToMock(const QByteArray &data);

private:
    MockWorkerHost *m_mockHost{nullptr};
    QThread *m_mockThread{nullptr};
    quint64 m_mockSessionId{0};
    QList<QThread*> m_retiringThreads;
    QList<DeviceDescription> m_discoveredDevicesList;
};

#endif // OFFLINEINTERFACE_H
