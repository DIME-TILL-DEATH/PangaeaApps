#include <QtTest>
#include "moduleslistmodel.h"

class TestModulesListModel : public QObject
{
    Q_OBJECT
private slots:
    void startsEmpty()
    {
        ModulesListModel model;
        QCOMPARE(model.rowCount(QModelIndex()), 0);
    }
    void exposesModuleRoles()
    {
        ModulesListModel model;
        const auto roles = model.roleNames();
        QVERIFY(roles.contains(Qt::UserRole + 1));
        QVERIFY(roles.contains(Qt::UserRole + 2));
        QCOMPARE(roles.value(Qt::UserRole + 1), QByteArray("moduleType"));
        QCOMPARE(roles.value(Qt::UserRole + 2), QByteArray("moduleInstance"));
    }
    void rejectsInvalidIndexes()
    {
        ModulesListModel model;
        QVERIFY(!model.data(QModelIndex(), Qt::UserRole + 1).isValid());
    }
};
QTEST_MAIN(TestModulesListModel)
#include "tst_moduleslistmodel.moc"
