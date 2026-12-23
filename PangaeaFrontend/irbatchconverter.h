#ifndef IRBATCHCONVERTER_H
#define IRBATCHCONVERTER_H

#include <QObject>
#include <QFutureWatcher>
#include <QStringList>
#include <QUrl>
#include <atomic>

class IrBatchConverter final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged FINAL)
    Q_PROPERTY(QString defaultDestinationPath READ defaultDestinationPath CONSTANT FINAL)
    Q_PROPERTY(QUrl defaultDestinationUrl READ defaultDestinationUrl CONSTANT FINAL)

public:
    explicit IrBatchConverter(QObject *parent = nullptr);
    ~IrBatchConverter() override;

    bool busy() const;
    QString defaultDestinationPath() const;
    QUrl defaultDestinationUrl() const;

    Q_INVOKABLE bool prepareDefaultDestination() const;
    Q_INVOKABLE bool startConvert(const QStringList &inputFiles,
                                  const QString &destinationPath,
                                  const QString &prefix,
                                  const QString &suffix);
    Q_INVOKABLE void cancel();

signals:
    void busyChanged();
    void sgFileConverted(const QString &sourcePath, const QString &outputPath);
    void sgFileFailed(const QString &sourcePath, const QString &reason);
    void sgOperationFinished();
    void sgError(const QString &message);

private:
    void setBusy(bool busy);

    QFutureWatcher<void> m_watcher;
    bool m_busy{false};
    std::atomic_bool m_cancelRequested{false};
};

#endif // IRBATCHCONVERTER_H
