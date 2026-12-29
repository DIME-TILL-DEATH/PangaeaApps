#include <QtTest>
#include "presetlistmodel.h"

class TestPresetListModel : public QObject
{
    Q_OBJECT
private slots:
    void startsEmpty()
    {
        PresetListModel model;
        QCOMPARE(model.rowCount(QModelIndex()), 0);
    }
    void exposesPresetRoles()
    {
        PresetListModel model;
        const auto roles = model.roleNames();
        QVERIFY(roles.contains(PresetListModel::PresetNameRole));
        QCOMPARE(roles.value(PresetListModel::PresetNameRole), QByteArray("presetName"));
    }
    void refreshesFromCurrentPresetList()
    {
        PresetListModel model;
        QList<PresetAbstract *> presets;
        model.refreshModel(&presets);
        QCOMPARE(model.rowCount(QModelIndex()), 0);
    }
    void rejectsInvalidIndexes()
    {
        PresetListModel model;
        QVERIFY(!model.data(QModelIndex(), PresetListModel::PresetNameRole).isValid());
    }
};
QTEST_MAIN(TestPresetListModel)
#include "tst_presetlistmodel.moc"
