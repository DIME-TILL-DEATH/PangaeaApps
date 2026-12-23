#include <QtTest>
#include <QSignalSpy>
#include <QTimer>

#include "core.h"
#include "abstractdevice.h"
#include "abstractmodule.h"
#include "controlvalue.h"

class CoreTests : public QObject
{
    Q_OBJECT

private slots:
    void largeBleCommandIsChunkedWithoutBlocking();
    void controlValueInitializationBufferingIsPerDevice();
};

void CoreTests::largeBleCommandIsChunkedWithoutBlocking()
{
    Core core;
    QSignalSpy writeSpy(&core, &Core::sgWriteToInterface);
    QVERIFY(writeSpy.isValid());

    core.slInterfaceConnected(
        DeviceDescription("Test BLE device", "test", DeviceConnectionType::BLE));
    QTRY_COMPARE_WITH_TIMEOUT(writeSpy.count(), 1, 500);
    QCOMPARE(writeSpy.at(0).at(0).toByteArray(), QByteArray("amtdev\r\n"));

    // Acknowledge discovery so the next command can enter the send queue.
    core.slCommandsRecieved({QByteArray("amtdev")});

    QTimer heartbeat;
    QSignalSpy heartbeatSpy(&heartbeat, &QTimer::timeout);
    QVERIFY(heartbeatSpy.isValid());
    heartbeat.start(10);

    const QByteArray command(300, 'x');
    core.pushCommandToQueue(command, false);
    core.processCommands();

    // BLE chunks remain paced at 120 bytes / 150 ms, but the event loop must
    // continue servicing the heartbeat while the remaining chunks are pending.
    QTRY_COMPARE_WITH_TIMEOUT(writeSpy.count(), 4, 2000);
    QCOMPARE(writeSpy.at(1).at(0).toByteArray().size(), 120);
    QCOMPARE(writeSpy.at(2).at(0).toByteArray().size(), 120);
    QCOMPARE(writeSpy.at(3).at(0).toByteArray().size(), 60);
    QVERIFY(heartbeatSpy.count() >= 5);

    QCOMPARE(core.commAwaitsAnswer().size(), 1);
    QCOMPARE(core.commAwaitsAnswer().first(), command);
}

void CoreTests::controlValueInitializationBufferingIsPerDevice()
{
    AbstractDevice firstDevice(nullptr);
    auto *firstModule = new AbstractModule(
        &firstDevice, static_cast<ModuleType>(0), "First module", "");
    auto *firstControl = new ControlValue(
        firstModule, nullptr, "first", "First control", "", 0, 31, 0, 31);
    firstControl->modifyDisplayValue(0);

    QSignalSpy firstWrites(&firstDevice, &AbstractDevice::sgWriteToInterface);
    QVERIFY(firstWrites.isValid());

    firstControl->setDisplayValue(10);
    QCOMPARE(firstWrites.count(), 0);

    firstDevice.setParametersReady(true);
    QCOMPARE(firstWrites.count(), 1);

    firstControl->setDisplayValue(11);
    QCOMPARE(firstWrites.count(), 2);

    // A second device remains in its own initialization phase; readiness of
    // the first device must not release its buffered parameter changes.
    AbstractDevice secondDevice(nullptr);
    auto *secondModule = new AbstractModule(
        &secondDevice, static_cast<ModuleType>(0), "Second module", "");
    auto *secondControl = new ControlValue(
        secondModule, nullptr, "second", "Second control", "", 0, 31, 0, 31);
    secondControl->modifyDisplayValue(0);

    QSignalSpy secondWrites(&secondDevice, &AbstractDevice::sgWriteToInterface);
    QVERIFY(secondWrites.isValid());

    secondControl->setDisplayValue(5);
    QCOMPARE(secondWrites.count(), 0);
    secondDevice.setParametersReady(true);
    QCOMPARE(secondWrites.count(), 1);
}

QTEST_GUILESS_MAIN(CoreTests)
#include "tst_core.moc"
