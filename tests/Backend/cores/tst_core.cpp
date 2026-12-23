#include <QtTest>
#include <QSignalSpy>
#include <QTimer>

#include "core.h"

class CoreTests : public QObject
{
    Q_OBJECT

private slots:
    void largeBleCommandIsChunkedWithoutBlocking();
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

QTEST_GUILESS_MAIN(CoreTests)
#include "tst_core.moc"
