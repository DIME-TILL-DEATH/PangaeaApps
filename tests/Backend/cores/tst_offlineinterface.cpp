#include <QtTest>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTimer>

#include "offlineinterface.h"
#include "mockcp16legacy.h"
#include "mockcp16modern.h"
#include "mockla3.h"
#include "mockcp100fx.h"

class OfflineInterfaceTests : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void fragmentedAndCoalescedCommands();
    void allMockTypesRespond();
    void disconnectReconnectInvalidatesOldSession();
};

void OfflineInterfaceTests::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
}

void OfflineInterfaceTests::fragmentedAndCoalescedCommands()
{
    OfflineInterface interface;
    QSignalSpy dataSpy(&interface, &AbstractInterface::sgNewData);
    QVERIFY(dataSpy.isValid());

    const DeviceDescription device(
        MockCP16Legacy::mockName(), "virtual", DeviceConnectionType::Offline);
    QVERIFY(interface.connect(device));

    // The parser must preserve a partial command across independent queued
    // byte messages, then process two complete commands in one message.
    interface.write("amt");
    interface.write("dev\r\namtver\r\n");

    QTRY_COMPARE_WITH_TIMEOUT(dataSpy.count(), 2, 2000);
    QCOMPARE(dataSpy.at(0).at(0).toByteArray(), QByteArray("amtdev\r3\nEND\n"));
    QCOMPARE(dataSpy.at(1).at(0).toByteArray(), QByteArray("amtver\r1.04.04\nEND\n"));

    QTimer heartbeat;
    QSignalSpy heartbeatSpy(&heartbeat, &QTimer::timeout);
    QVERIFY(heartbeatSpy.isValid());
    heartbeat.start(5);

    QByteArray batch;
    for(int i = 0; i < 1000; ++i)
        batch.append("amtver\r\n");
    interface.write(batch);

    QTRY_COMPARE_WITH_TIMEOUT(dataSpy.count(), 1002, 5000);
    QTRY_VERIFY_WITH_TIMEOUT(heartbeatSpy.count() > 0, 1000);
    interface.disconnectFromDevice();
}

void OfflineInterfaceTests::allMockTypesRespond()
{
    struct MockCase
    {
        QString name;
        QByteArray expected;
    };

    QList<MockCase> cases{
        {MockCP16Legacy::mockName(), "amtdev\r3\nEND\n"},
        {MockCP16Modern::mockName(), "amtdev\r16\nEND\n"},
        {MockLa3::mockName(), "amtdev\r17\nEND\n"}
    };
#if !defined(Q_OS_ANDROID) && !defined(Q_OS_IOS)
    cases.append({MockCP100fx::mockName(), "amtdev\r5\nEND\n"});
    cases.append({MockCP100fx::mockName() + "-S", "amtdev\r6\nEND\n"});
#endif

    for(const MockCase &mockCase : cases)
    {
        OfflineInterface interface;
        QSignalSpy dataSpy(&interface, &AbstractInterface::sgNewData);
        QVERIFY(dataSpy.isValid());

        const DeviceDescription device(
            mockCase.name, "virtual", DeviceConnectionType::Offline);
        QVERIFY(interface.connect(device));
        interface.write("amtdev\r\n");

        QTRY_COMPARE_WITH_TIMEOUT(dataSpy.count(), 1, 2000);
        QCOMPARE(dataSpy.at(0).at(0).toByteArray(), mockCase.expected);
        interface.disconnectFromDevice();
    }
}

void OfflineInterfaceTests::disconnectReconnectInvalidatesOldSession()
{
    OfflineInterface interface;
    QSignalSpy dataSpy(&interface, &AbstractInterface::sgNewData);
    QVERIFY(dataSpy.isValid());

    QVERIFY(interface.connect(DeviceDescription(
        MockCP16Legacy::mockName(), "virtual", DeviceConnectionType::Offline)));
    interface.write("amtdev\r\n");
    interface.disconnectFromDevice();

    QVERIFY(interface.connect(DeviceDescription(
        MockCP16Modern::mockName(), "virtual", DeviceConnectionType::Offline)));
    interface.write("amtdev\r\n");

    QTRY_COMPARE_WITH_TIMEOUT(dataSpy.count(), 1, 2000);
    QCOMPARE(dataSpy.at(0).at(0).toByteArray(), QByteArray("amtdev\r16\nEND\n"));
    // The active connection is intentionally left open to exercise destructor shutdown.
}

QTEST_GUILESS_MAIN(OfflineInterfaceTests)
#include "tst_offlineinterface.moc"
