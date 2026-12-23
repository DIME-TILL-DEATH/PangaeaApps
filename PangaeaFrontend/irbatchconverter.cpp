#include "irbatchconverter.h"

#include "audioirconverter.h"

#include <QDir>
#include <QFileInfo>
#include <QMetaObject>
#include <QStandardPaths>
#include <QtConcurrent/QtConcurrent>

IrBatchConverter::IrBatchConverter(QObject *parent)
    : QObject(parent)
{
    connect(&m_watcher, &QFutureWatcher<void>::finished, this, [this] {
        // Queue the terminal event after all per-file notifications posted by the worker.
        QMetaObject::invokeMethod(this, [this] {
            setBusy(false);
            emit sgOperationFinished();
        }, Qt::QueuedConnection);
    });
}

IrBatchConverter::~IrBatchConverter()
{
    if (m_watcher.isRunning()) {
        m_cancelRequested.store(true);
        m_watcher.waitForFinished();
    }
}

bool IrBatchConverter::busy() const
{
    return m_busy;
}

QString IrBatchConverter::defaultDestinationPath() const
{
    const QString documentsPath = QStandardPaths::writableLocation(
        QStandardPaths::DocumentsLocation);
    if (documentsPath.isEmpty())
        return {};
    return QDir(documentsPath).filePath(
        QStringLiteral("AMT/Pangaea-desktop/convertedIR"));
}

QUrl IrBatchConverter::defaultDestinationUrl() const
{
    const QString path = defaultDestinationPath();
    return path.isEmpty() ? QUrl{} : QUrl::fromLocalFile(path);
}

bool IrBatchConverter::prepareDefaultDestination() const
{
    const QString path = defaultDestinationPath();
    return !path.isEmpty() && QDir().mkpath(path);
}

void IrBatchConverter::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void IrBatchConverter::cancel()
{
    if (m_busy)
        m_cancelRequested.store(true);
}

bool IrBatchConverter::startConvert(const QStringList &inputFiles,
                                    const QString &destinationPath,
                                    const QString &prefix,
                                    const QString &suffix)
{
    if (m_busy) {
        emit sgError(tr("A conversion is already running."));
        return false;
    }
    if (inputFiles.isEmpty()) {
        emit sgError(tr("Select at least one WAV file."));
        return false;
    }
    if (destinationPath.trimmed().isEmpty()) {
        emit sgError(tr("Choose an output folder."));
        return false;
    }

    const QString outputDirectory = QDir(destinationPath).absolutePath();
    if (!QDir(outputDirectory).exists() && !QDir().mkpath(outputDirectory)) {
        emit sgError(tr("Could not create the destination directory."));
        return false;
    }

    m_cancelRequested.store(false);
    setBusy(true);

    m_watcher.setFuture(QtConcurrent::run(
        [this, files = inputFiles, outputDirectory, prefix, suffix] {
            for (const QString &sourcePath : files) {
                if (m_cancelRequested.load())
                    break;

                const QFileInfo sourceInfo(sourcePath);
                QString outputPath;
                QString error;
                if (!sourceInfo.exists() || !sourceInfo.isFile()) {
                    error = tr("The source file does not exist.");
                } else if (sourceInfo.suffix().compare(QStringLiteral("wav"),
                                                       Qt::CaseInsensitive) != 0) {
                    error = tr("Only WAV input files are supported.");
                } else {
                    const QString outputName = prefix + sourceInfo.completeBaseName()
                        + suffix + QLatin1Char('.') + sourceInfo.suffix();
                    outputPath = QDir(outputDirectory).filePath(outputName);
                    if (sourceInfo.absoluteFilePath() == QFileInfo(outputPath).absoluteFilePath()) {
                        error = tr("The output file would overwrite the source WAV.");
                    } else if (!AudioIrConverter::convertWav(sourcePath, outputPath,
                                                             &error, &m_cancelRequested)) {
                        outputPath.clear();
                    }
                }

                if (!error.isEmpty() || outputPath.isEmpty()) {
                    const QString reason = error.isEmpty()
                        ? tr("Conversion failed.") : error;
                    QMetaObject::invokeMethod(this, [this, sourcePath, reason] {
                        emit sgFileFailed(sourcePath, reason);
                    }, Qt::QueuedConnection);
                    if (m_cancelRequested.load())
                        break;
                } else {
                    QMetaObject::invokeMethod(this, [this, sourcePath, outputPath] {
                        emit sgFileConverted(sourcePath, outputPath);
                    }, Qt::QueuedConnection);
                }
            }
        }));
    return true;
}
