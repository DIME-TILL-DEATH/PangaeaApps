#include <QtTest>
#include "deviceslistmodel.h"

class TestDevicesListModel : public QObject
{
    Q_OBJECT
private slots:
    void startsEmpty()
    {
        DevicesListModel model;
        QCOMPARE(model.rowCount(QModelIndex()), 0);
    }
    void addsAndRemovesDevicesForAnInterface()
    {
        DevicesListModel model;
        QList<DeviceDescription> devices{
            DeviceDescription("CP16", "usb:1", DeviceConnectionType::USB)
        };
        model.updateInterfaceList(DeviceConnectionType::USB, devices);
        QCOMPARE(model.rowCount(QModelIndex()), 1);
        devices.clear();
        model.updateInterfaceList(DeviceConnectionType::USB, devices);
        QCOMPARE(model.rowCount(QModelIndex()), 0);
    }
    void exposesDeviceDescriptionRole()
    {
        DevicesListModel model;
        QList<DeviceDescription> devices{
            DeviceDescription("CP16", "usb:1", DeviceConnectionType::USB)
        };
        model.updateInterfaceList(DeviceConnectionType::USB, devices);
        const int role = model.roleNames().key("deviceDescription");
        QVERIFY(role != 0);
        const auto description = model.data(model.index(0, 0), role).value<DeviceDescription>();
        QCOMPARE(description.name(), QString("CP16"));
        QCOMPARE(description.address(), QString("usb:1"));
    }
    void rejectsInvalidIndexes()
    {
        DevicesListModel model;
        QVERIFY(!model.data(QModelIndex(), Qt::DisplayRole).isValid());
    }
};
QTEST_MAIN(TestDevicesListModel)
#include "tst_deviceslistmodel.moc"
