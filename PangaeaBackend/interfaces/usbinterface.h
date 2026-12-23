#ifndef USBINTERFACE_H
#define USBINTERFACE_H

#include <QTimer>
#include <QQueue>

#if defined (Q_OS_ANDROID)
#include "android_serial/qserialport.h"
#include "android_serial/qserialportinfo.h"
#else
#include <QSerialPort>
#include <QSerialPortInfo>
#endif

#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>

#include "abstractinterface.h"


class UsbInterface : public AbstractInterface
{
    Q_OBJECT
public:
    explicit UsbInterface(QObject *parent = nullptr);

    void startScan();
    void stopScan();
    QList<DeviceDescription> discoveredDevicesList();

    bool connect(DeviceDescription device);
    void disconnectFromDevice();

    void write(const QByteArray &data);

    static bool hasCapable();

private slots:
    void slReadyRead();
    void slBytesWritten(qint64 bytes);
    void slError(QSerialPort::SerialPortError error);
    void processWriteQueue();
    void slDestroyed(QObject* obj);

    void slPortTimer();

private:
    QSerialPort* m_port{nullptr};
    QTimer* m_timer{nullptr};

    QQueue<QByteArray> m_writeQueue;
    QByteArray m_activeWrite;
    qint64 m_activeWriteOffset{0};
    qint64 m_bytesAwaitingWritten{0};
    qint64 m_queuedWriteBytes{0};
    static constexpr qint64 MaxQueuedWriteBytes = 1024 * 1024;

    QList<DeviceDescription> m_discoveredDevices;

    void discoverDevices();

    // settings
    void loadSettings();
    bool isManualConnectAllowed{false};
    QString manualConnectionPortName{"COM3"};

    void checkConnection();
};

#endif // USBINTERFACE_H
