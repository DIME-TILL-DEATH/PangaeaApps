#include <QDebug>
#include <QFileInfo>
#include <QDir>
#include <QPointer>
#include <QStandardPaths>
#include <QDesktopServices>

#include <QProcess>
#include <QCoreApplication>
#include <QUrl>
#include <QQmlFile>

#include <QSettings>

#include "irworker.h"
#include "irbatchconverter.h"

#include "uicore.h"

#ifdef Q_OS_ANDROID
#include <jni.h>
#include "activityresultmanager.h"

ActivityResultManager activityResultHandler;
#endif

#ifdef Q_OS_IOS
#include "Mobile/ios/src/iosutils.hpp"
#endif

UiCore* UiCore::instance = nullptr;

UiCore::UiCore(QObject *parent)
    : QObject{parent}
{
    m_currentDevice = &dummyDevice;
    m_irBatchConverter = new IrBatchConverter(this);

#if defined(Q_OS_ANDROID)
    appSettings = new QSettings(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                       + "/settings.conf", QSettings::NativeFormat, this);

    connect(&activityResultHandler, &ActivityResultManager::sgIrFilePicked, this,
            [this](const QString &filePath, const QString &fileName) {
        uploadIr(filePath, m_dstIrPath, fileName);
    });
    connect(&activityResultHandler, &ActivityResultManager::sgIrFileListPicked, this, qOverload<QList<QUrl>, QUrl>(&UiCore::uploadIr));
    connect(&activityResultHandler, &ActivityResultManager::sgPresetFilePicked, this, &UiCore::slImportPreset);
    connect(&activityResultHandler, &ActivityResultManager::sgFirmwareFilePicked, this, &UiCore::slFirmwareFilePicked);
    connect(&activityResultHandler, &ActivityResultManager::sgPresetFileCreated, this, &UiCore::slExportPreset);
#elif defined(Q_OS_IOS)
    appSettings = new QSettings(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                                    + "/settings.plist", QSettings::NativeFormat, this);

    IosUtils::wakeLockDisable();
#else
    appSettings = new QSettings(QSettings::UserScope);
#endif
}

UiCore::~UiCore()
{
    const QString convertedRoot = IRWorker::convertedIrDirectory();
    if (!convertedRoot.isEmpty())
        QDir(convertedRoot).removeRecursively();
}

void UiCore::disconnectFromDevice()
{
    disconnect(m_currentDevice);
    m_currentDevice = &dummyDevice;
    emit currentDeviceChanged();
    emit sgDisconnectFromDevice();
}


void UiCore::uploadIr(QString srcFilePath, QString dstFilePath, QString originalFileName)
{
    const auto reportFailure = [this](const QString &message) {
        qWarning().noquote() << "IR upload preparation failed:" << message;
        emit sgIrConversionFailed(message);
    };
    qInfo().noquote() << "IR upload selected:"
                      << QFileInfo(originalFileName.isEmpty() ? srcFilePath : originalFileName).fileName()
                      << "destination:" << dstFilePath;
    if (m_irConversionInProgress) {
        reportFailure(tr("A WAV conversion is already running."));
        return;
    }

    m_dstIrPath = dstFilePath;

#ifdef Q_OS_ANDROID
    QString copyError;
    m_pickedIrPath = IRWorker::copySourceToLocalFile(srcFilePath, originalFileName, &copyError);
    if (m_pickedIrPath.isEmpty()) {
        reportFailure(copyError.isEmpty()
            ? tr("The selected WAV file could not be copied to app storage.") : copyError);
        return;
    }
#elif defined(Q_OS_IOS)
    IosUtils::copyFileToTmp(srcFilePath, m_pickedIrPath);
#else
    m_pickedIrPath = srcFilePath;
#endif
    if (m_pickedIrPath.isEmpty() || !QFileInfo::exists(m_pickedIrPath)) {
        reportFailure(tr("The selected WAV file is not accessible."));
        return;
    }

    const QFileInfo sourceInfo(m_pickedIrPath);
    const QString fileName = sourceInfo.fileName();
    const bool autoTrim = appSettings->value("auto_trim_wav", false).toBool();
    const bool autoConvert = appSettings->value("auto_convert_wav", false).toBool();
    qInfo().noquote() << "IR upload source ready:" << sourceInfo.fileName()
                      << "bytes:" << sourceInfo.size()
                      << "auto-convert:" << autoConvert << "auto-trim:" << autoTrim;

    const stWavHeader header = IRWorker::getFormatWav(m_pickedIrPath);
    const bool canonical = header.audioFormat == 1 && header.sampleRate == 48000
        && header.bitsPerSample == 24 && header.numChannels == 1
        && header.blockAlign == 3 && header.subchunk2Size > 0 && header.subchunk2Size % 3 == 0;

    // Check capacity before device validation only for an already canonical WAV.
    // A non-canonical source changes size during conversion, so its capacity must
    // be checked against the converted output in continueIrUpload().
    if (canonical && m_currentDevice->deviceType() > DeviceType::LEGACY_DEVICES
        && !autoTrim && sourceInfo.size() > m_currentDevice->maxIrSize()) {
        emit sgUiMessage(UiMessageType::PROPOSE_IR_TRIM,
                         tr("File is bigger than processing IR"),
                         {fileName, m_pickedIrPath, m_dstIrPath});
        return;
    }

    qInfo() << "IR upload source format:"
            << "canonical:" << canonical << "sample rate:" << header.sampleRate
            << "channels:" << header.numChannels << "bits:" << header.bitsPerSample
            << "data bytes:" << header.subchunk2Size;
    if (autoConvert && !canonical) {
        qInfo() << "IR upload requires WAV conversion";
        beginIrConversion(autoTrim);
        return;
    }

    // With auto-conversion disabled, keep the original device/QML format-consent
    // path instead of routing the source through a new upload state machine.
    qInfo().noquote() << "Passing IR file to device upload:" << sourceInfo.fileName();
    m_currentDevice->startIrUpload(m_pickedIrPath, m_dstIrPath, autoTrim);
}

void UiCore::uploadIr(QUrl srcFilePath, QUrl dstFilePath)
{
#ifdef Q_OS_ANDROID
    m_dstIrPath = dstFilePath.path();
    pickFile(ActivityType::PICK_IR, "audio/*");
    return;
#else

    QString filePath =  srcFilePath.path();

#ifdef Q_OS_IOS
    filePath.prepend("file://");
#endif

#ifdef Q_OS_WINDOWS
    filePath.remove(0, 1); // remove first absolute '/' symbol
#endif
    m_dstIrPath = dstFilePath.path();

    qDebug() << filePath << " to " << m_dstIrPath;
    uploadIr(filePath, m_dstIrPath);
#endif
}

void UiCore::uploadIr(QList<QUrl> fileList, QUrl dstFilePath)
{
    m_uploadFileList = fileList;

#ifndef Q_OS_ANDROID
    m_dstIrPath = dstFilePath.path();
#endif
    impulseUploaded();
}

void UiCore::convertAndUploadIr(QString sourcePath, QString destinationPath)
{
    qInfo() << "IR conversion requested; explicit source:" << !sourcePath.isEmpty();
    if (!sourcePath.isEmpty())
        m_pickedIrPath = sourcePath;
    if (!destinationPath.isEmpty())
        m_dstIrPath = destinationPath;

    beginIrConversion(appSettings->value("auto_trim_wav", false).toBool());
}

void UiCore::beginIrConversion(bool trimConsent)
{
    const auto reportFailure = [this](const QString &message) {
        qWarning().noquote() << "IR conversion failed:" << message;
        emit sgIrConversionFailed(message);
    };
    if (m_irConversionInProgress) {
        reportFailure(tr("A WAV conversion is already running."));
        return;
    }
    if (!m_currentDevice || m_currentDevice == &dummyDevice) {
        reportFailure(tr("Connect to a device before converting an impulse response."));
        return;
    }
    if (m_pickedIrPath.isEmpty() || !QFileInfo::exists(m_pickedIrPath)) {
        reportFailure(tr("The selected WAV file is not accessible."));
        return;
    }

    const QFileInfo sourceInfo(m_pickedIrPath);
    qInfo().noquote() << "Starting IR WAV conversion:" << sourceInfo.fileName()
                      << "bytes:" << sourceInfo.size() << "trim consent:" << trimConsent;
    m_irConversionInProgress = true;
    QPointer<AbstractDevice> conversionDevice = m_currentDevice;

    QString conversionError;
    const QString outputPath = IRWorker::convertWav(m_pickedIrPath, &conversionError);
    m_irConversionInProgress = false;

    if (!conversionDevice || m_currentDevice != conversionDevice.data()) {
        reportFailure(tr("The connected device changed during conversion. Please select the file again."));
        return;
    }
    if (outputPath.isEmpty()) {
        reportFailure(conversionError.isEmpty()
            ? tr("WAV conversion failed.") : conversionError);
        return;
    }

    const QFileInfo outputInfo(outputPath);
    qInfo().noquote() << "IR WAV conversion succeeded:" << outputInfo.fileName()
                      << "bytes:" << outputInfo.size();
    m_pickedIrPath = outputPath;
    continueIrUpload(trimConsent);
}

void UiCore::continueIrUpload(bool trimConsent)
{
    const auto reportFailure = [this](const QString &message) {
        qWarning().noquote() << "Converted IR upload preparation failed:" << message;
        emit sgIrConversionFailed(message);
    };
    if (!m_currentDevice || m_currentDevice == &dummyDevice) {
        reportFailure(tr("Connect to a device before uploading an impulse response."));
        return;
    }

    const QFileInfo fileInfo(m_pickedIrPath);
    if (!fileInfo.isFile()) {
        reportFailure(tr("The selected WAV file is no longer available."));
        return;
    }

    const stWavHeader header = IRWorker::getFormatWav(m_pickedIrPath);
    const bool canonical = header.audioFormat == 1 && header.sampleRate == 48000
        && header.bitsPerSample == 24 && header.numChannels == 1
        && header.blockAlign == 3 && header.subchunk2Size > 0 && header.subchunk2Size % 3 == 0;
    qInfo().noquote() << "Converted IR ready for device:" << fileInfo.fileName()
                      << "bytes:" << fileInfo.size() << "canonical:" << canonical
                      << "sample rate:" << header.sampleRate
                      << "channels:" << header.numChannels << "bits:" << header.bitsPerSample;
    if (!canonical) {
        reportFailure(tr("The converted WAV file is not in the required mono, 48 kHz, 24-bit PCM format."));
        return;
    }
    const quint64 deviceLimit = m_currentDevice->maxIrSize();
    if (canonical && deviceLimit > 0
        && static_cast<quint64>(fileInfo.size()) > deviceLimit && !trimConsent) {
        emit sgUiMessage(UiMessageType::PROPOSE_IR_TRIM,
                         tr("The selected impulse response exceeds this device's IR capacity. Do you want to trim it?"),
                         {fileInfo.fileName(), m_pickedIrPath, m_dstIrPath});
        return;
    }

    qInfo().noquote() << "Starting device IR upload:" << fileInfo.fileName()
                      << "destination:" << m_dstIrPath;
    m_currentDevice->startIrUpload(m_pickedIrPath, m_dstIrPath, trimConsent);
}

void UiCore::exportPreset(QUrl dstPath)
{
#ifdef Q_OS_ANDROID
    QJniObject ACTION_CREATE_DOCUMENT = QJniObject::getStaticObjectField<jstring>("android/content/Intent", "ACTION_CREATE_DOCUMENT");
    QJniObject CATEGORY_OPENABLE = QJniObject::getStaticObjectField<jstring>("android/content/Intent", "CATEGORY_OPENABLE");
    QJniObject EXTRA_TITLE = QJniObject::getStaticObjectField<jstring>("android/content/Intent", "EXTRA_TITLE");

    jint FLAG_READ_PERMISSION = QJniObject::getStaticField<jint>("android/content/Intent", "FLAG_GRANT_READ_URI_PERMISSION");
    jint FLAG_WRITE_PERMISSION = QJniObject::getStaticField<jint>("android/content/Intent", "FLAG_GRANT_WRITE_URI_PERMISSION");
    jint FLAG_PERSISTABLE_PERMISSION = QJniObject::getStaticField<jint>("android/content/Intent", "FLAG_GRANT_PERSISTABLE_URI_PERMISSION");

    QJniObject intent("android/content/Intent");
    if (ACTION_CREATE_DOCUMENT.isValid() && intent.isValid())
    {
        intent.callObjectMethod("setAction", "(Ljava/lang/String;)Landroid/content/Intent;", ACTION_CREATE_DOCUMENT.object<jstring>());
        intent.callObjectMethod("setType", "(Ljava/lang/String;)Landroid/content/Intent;", QJniObject::fromString("audio/*").object<jstring>());


        intent.callObjectMethod("putExtra", "(Ljava/lang/String;Ljava/lang/String;)Landroid/content/Intent;",
                                EXTRA_TITLE.object<jstring>(),
                                QJniObject::fromString("Pangaea_preset.pst").object<jstring>());

        intent.callObjectMethod("addCategory", "(Ljava/lang/String;)Landroid/content/Intent;", CATEGORY_OPENABLE.object<jstring>());

        intent.callObjectMethod("addFlags", "(I)Landroid/content/Intent;", FLAG_READ_PERMISSION);
        intent.callObjectMethod("addFlags", "(I)Landroid/content/Intent;", FLAG_WRITE_PERMISSION);
        intent.callObjectMethod("addFlags", "(I)Landroid/content/Intent;", FLAG_PERSISTABLE_PERMISSION);

        QtAndroidPrivate::startActivity(intent, ActivityType::CREATE_PRESET, &activityResultHandler);
    }
// #elif defined(Q_OS_IOS)

#else
    QString filePath = dstPath.path();
    #ifdef Q_OS_WIN
    filePath.remove(0, 1);
    #endif
    m_currentDevice->exportPreset(filePath, dstPath.fileName());
#endif
}

void UiCore::importPreset(QString filePath)
{
#ifdef Q_OS_ANDROID
    Q_UNUSED(filePath)

    pickFile(ActivityType::PICK_PRESET, "*/*", false);
#elif defined(Q_OS_IOS)
    QString tmpFilePath;
    IosUtils::copyFileToTmp(filePath, tmpFilePath);
    slImportPreset(tmpFilePath, "");
#else
    slImportPreset(filePath, "");
#endif
}

void UiCore::slExportPreset(QString fullFilePath, QString fileName)
{
    m_currentDevice->exportPreset(fullFilePath, fileName);
}

void UiCore::slImportPreset(QString fullFilePath, QString fileName)
{
    m_currentDevice->importPreset(fullFilePath, fileName);
}

void UiCore::impulseUploaded()
{
    if(m_uploadFileList.isEmpty()) return;

    QUrl fileUrl = m_uploadFileList.takeFirst();
#ifdef Q_OS_ANDROID
    const QString uriString = fileUrl.toString(QUrl::FullyEncoded);
    const QJniObject uriObject = QJniObject::callStaticObjectMethod(
        "android/net/Uri", "parse", "(Ljava/lang/String;)Landroid/net/Uri;",
        QJniObject::fromString(uriString).object<jstring>());
    const QString fileName = QJniObject::callStaticObjectMethod(
        "com.amtelectronics.utils/JavaFile", "getFileName",
        "(Landroid/net/Uri;Landroid/content/Context;)Ljava/lang/String;",
        uriObject.object<jobject>(), QNativeInterface::QAndroidApplication::context().object<jobject>()).toString();
    uploadIr(uriString, m_dstIrPath, fileName);
#else
    uploadIr(fileUrl, m_dstIrPath);
#endif
}

void UiCore::slFirmwareFilePicked(QString filePath, QString fileName)
{
#ifdef Q_OS_IOS
    QString tmpFilePath;
    IosUtils::copyFileToTmp(filePath, tmpFilePath);

    filePath = tmpFilePath;

    QFileInfo fileInfo(filePath);
    fileName = fileInfo.fileName();
#endif

    emit sgFirmwareFilePicked(filePath, fileName);
}

void UiCore::slProposeNetFirmwareUpdate(Firmware* updateFirmware, Firmware* oldFirmware)
{
    emit sgNewFirmwareAvaliable(updateFirmware->firmwareVersion());
}

void UiCore::openManualExternally(QString fileName)
{
    QString appLanguage = appSettings->value("application_language", "autoselect").toString();

    if(appLanguage=="autoselect")
    {
        appLanguage = QLocale().name().left(2);
    }

    QString fullFileName =  fileName + "_" + appLanguage + ".pdf";

#ifdef Q_OS_ANDROID
    QString filePath = ":/docs/" + fullFileName;
    QFile pdfFile(filePath);

    if(!pdfFile.exists())
    {
        fullFileName = fileName + ".pdf";
        filePath = ":/docs/" + fullFileName;
        pdfFile.setFileName(filePath);
    }

    QString temporallyPath = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)+"/" + fullFileName;
    pdfFile.copy(temporallyPath);

    qDebug() << "Final manual path: " << temporallyPath;

    QJniObject::callStaticMethod<void>(
        "com.amtelectronics.utils/JavaFile", "openFileExternally",
        "(Ljava/lang/String;Landroid/content/Context;)V",
        QJniObject::fromString(fullFileName).object<jstring>(),
        QNativeInterface::QAndroidApplication::context());
#elif defined(Q_OS_IOS)
        QString filePath = ":/docs/" + fullFileName;
        QFile pdfFile(filePath);

        if(!pdfFile.exists())
        {
            qDebug() << "Manual finded inresources";
            fullFileName = fileName + ".pdf";
            filePath = ":/docs/" + fullFileName;
            pdfFile.setFileName(filePath);
        }

        QString temporallyPath = QStandardPaths::writableLocation(QStandardPaths::TempLocation)+"/" + fullFileName;
        pdfFile.copy(temporallyPath);

        qDebug() << "Final manual path: " << temporallyPath;
        QDesktopServices::openUrl(QUrl::fromLocalFile(temporallyPath));
#elif defined(Q_OS_LINUX)
        QString filePath = QCoreApplication::applicationDirPath() + "/../docs/" + fullFileName;

        QProcess proc;
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.remove("LD_LIBRARY_PATH"); // force evince use system librarys

        proc.setProcessEnvironment(env);
        proc.setProgram("evince");
        proc.setArguments(QStringList(filePath));
        proc.startDetached();
#elif defined(Q_OS_MACOS)
    QString filePath =  QCoreApplication::applicationDirPath() + "/../Resources/docs/" + fullFileName;
    qInfo() << __FUNCTION__ << filePath;
    QDesktopServices::openUrl(QUrl::fromLocalFile(filePath));
#else
    QString filePath =  QCoreApplication::applicationDirPath() + "/docs/" + fullFileName;
    QDesktopServices::openUrl(QUrl::fromLocalFile(filePath));
#endif
}

void UiCore::setModuleName(const QString &newModuleName)
{
    if (m_moduleName == newModuleName)
        return;
    m_moduleName = newModuleName;
    emit sgModuleNameChanged(newModuleName);
}

void UiCore::slCurrentDeviceChanged(AbstractDevice *newDevice)
{
    if(m_currentDevice)
    {
        disconnect(m_currentDevice, &AbstractDevice::impulseUploaded, this, &UiCore::impulseUploaded);
    }

    if(newDevice != nullptr)
    {
        m_currentDevice = newDevice;
        connect(m_currentDevice, &AbstractDevice::impulseUploaded, this, &UiCore::impulseUploaded);
    }
    else
    {
        m_currentDevice = &dummyDevice;
    }

    emit currentDeviceChanged();
}

#ifdef Q_OS_ANDROID
void UiCore::pickFirmwareFile()
{
    pickFile(ActivityType::PICK_FIRMWARE, "*/*", false);
}

void UiCore::pickFile(ActivityType fileType, QString filter, bool allowMultiple)
{
    QJniObject ACTION_OPEN_DOCUMENT = QJniObject::getStaticObjectField<jstring>("android/content/Intent", "ACTION_OPEN_DOCUMENT");
    QJniObject intent("android/content/Intent");

    if(ACTION_OPEN_DOCUMENT.isValid() && intent.isValid())
    {
        intent.callObjectMethod("setAction", "(Ljava/lang/String;)Landroid/content/Intent;", ACTION_OPEN_DOCUMENT.object<jstring>());
        intent.callObjectMethod("setType", "(Ljava/lang/String;)Landroid/content/Intent;", QJniObject::fromString(filter).object<jstring>());

        if(allowMultiple)
        {
            QJniObject EXTRA_ALLOW_MULTIPLE =  QJniObject::getStaticField<jstring>("android/content/Intent", "EXTRA_ALLOW_MULTIPLE");
            intent.callObjectMethod("putExtra", "(Ljava/lang/String;Z)Landroid/content/Intent;", EXTRA_ALLOW_MULTIPLE.object<jstring>(), true);
        }

        jint FLAG_READ_PERMISSION = QJniObject::getStaticField<jint>("android/content/Intent", "FLAG_GRANT_READ_URI_PERMISSION");
        intent.callObjectMethod("addFlags", "(I)Landroid/content/Intent;", FLAG_READ_PERMISSION);

        jint FLAG_PERSISTABLE_PERMISSION = QJniObject::getStaticField<jint>("android/content/Intent", "FLAG_GRANT_PERSISTABLE_URI_PERMISSION");
        intent.callObjectMethod("addFlags", "(I)Landroid/content/Intent;", FLAG_PERSISTABLE_PERMISSION);

        QtAndroidPrivate::startActivity(intent, fileType, &activityResultHandler);
    }
}
#endif

void UiCore::runIrConvertor()
{
    emit sgOpenIrConverterWindow();
}

quint16 UiCore::apiVersion()
{
#ifdef Q_OS_ANDROID
    jint version = QJniObject::getStaticField<jint>("android/os/Build$VERSION", "SDK_INT");
    return version;
#else
    return 1;
#endif
}
