#include <QtTest>
#include "filebrowsermodel.h"

class TestFileBrowserModel : public QObject
{
    Q_OBJECT
private slots:
    void exposesInitialEntries()
    {
        FileBrowserModel model;
        QCOMPARE(model.rowCount(QModelIndex()), 3);
        const auto roles = model.roleNames();
        const int nameRole = roles.key("name");
        QVERIFY(nameRole != 0);
        QCOMPARE(model.data(model.index(1, 0), nameRole).toString(), QString("MESA"));
    }
    void replacesEntries()
    {
        FileBrowserModel model;
        const QList<FileBrowserModel::FsObject> entries{
            {"presets", FileBrowserModel::Dir},
            {"preset.wav", FileBrowserModel::File}
        };
        model.updateFsObjectsList(entries);
        QCOMPARE(model.rowCount(QModelIndex()), 2);
        const int typeRole = model.roleNames().key("type");
        QCOMPARE(model.data(model.index(0, 0), typeRole).toInt(), int(FileBrowserModel::Dir));
        QCOMPARE(model.data(model.index(1, 0), typeRole).toInt(), int(FileBrowserModel::File));
    }
    void tracksCurrentFolder()
    {
        FileBrowserModel model;
        QSignalSpy changed(&model, &FileBrowserModel::currentFolderChanged);
        model.setCurrentFolder("/presets");
        QCOMPARE(model.currentFolder(), QString("/presets"));
        QCOMPARE(changed.count(), 1);
        model.setCurrentFolder("/presets");
        QCOMPARE(changed.count(), 1);
    }
    void rejectsInvalidIndexes()
    {
        FileBrowserModel model;
        QVERIFY(!model.data(QModelIndex(), Qt::DisplayRole).isValid());
    }
};
QTEST_MAIN(TestFileBrowserModel)
#include "tst_filebrowsermodel.moc"
