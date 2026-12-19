#include <QGuiApplication>
#include <QQmlApplicationEngine>
// #include <QtQml>

#ifdef Q_OS_ANDROID
#include <QJniObject>
#endif

#include <qicon.h>
#include <signal.h>

#include <QDir>

#include <QDebug>

#include "core.h"
#include "uiinterfacemanager.h"
#include "netcore.h"

#include "threadcontroller.h"
#include "logger.h"

#include "interfacemanager.h"

#include "uicore.h"
#include "uisettings.h"
#include "audioirconverter.h"

void manageSegFailure(int signalCode);

int main(int argc, char *argv[])
{
    signal(SIGSEGV, manageSegFailure);
    signal(SIGFPE, manageSegFailure);
    signal(SIGILL, manageSegFailure);

    bool runAudioConverterSmokeTest = false;
    for (int i = 1; i < argc; ++i) {
        if (QByteArray(argv[i]) == QByteArrayLiteral("--audio-converter-smoke-test"))
            runAudioConverterSmokeTest = true;
    }
#if defined(Q_OS_ANDROID) || defined(Q_OS_IOS)
    // setAudioFormat() is required by the converter and unsupported by Qt's legacy native Android backend.
    qputenv("QT_MEDIA_BACKEND", QByteArrayLiteral("ffmpeg"));
#endif
    if (runAudioConverterSmokeTest)
        qputenv("QT_DEBUG_PLUGINS", QByteArrayLiteral("1"));

    QGuiApplication app(argc, argv);

    app.setOrganizationName("AMT");
    app.setOrganizationDomain("amtelectronics.com");

#if defined(Q_OS_IOS) | defined(Q_OS_ANDROID)
    app.setApplicationName("Pangaea-mobile");
#else
    app.setApplicationName("Pangaea-desktop");
#endif

#if defined(Q_OS_LINUX) & !defined(Q_OS_ANDROID)
    QGuiApplication::setWindowIcon(QIcon("qrc:/Images/AMT.svg"));
    app.setApplicationVersion(VERSION_STRING);
#endif

    Logger log;
    log.setAsMessageHandlerForApp();

    qInfo() << "App version: " << app.applicationVersion();

    if (app.arguments().contains(QStringLiteral("--audio-converter-smoke-test"))) {
        QString report;
        const bool passed = AudioIrConverter::runSmokeTest(&report);
        if (passed)
            qInfo().noquote() << report;
        else
            qCritical().noquote() << report;
        return passed ? 0 : 1;
    }

    Core* core = new Core;
    NetCore* netCore = new NetCore;
    InterfaceManager* interfaceManager = new InterfaceManager;

    ThreadController threadController(QThread::currentThread());
    core->moveToThread(threadController.backendThread());
    netCore->moveToThread(threadController.backendThread());
    QObject::connect(threadController.backendThread(), &QThread::finished, core, &QObject::deleteLater);
    QObject::connect(threadController.backendThread(), &QThread::finished, netCore, &QObject::deleteLater);

    //-----------------------------------------------------------------
    // UI creation - allocate in heap for proper QML engine lifecycle
    //----------------------------------------------------------------
    UiCore* uiCore = new UiCore();
    UiCore::instance = uiCore;

    UiSettings* uiSettings = new UiSettings();
    UiSettings::instance = uiSettings;

    UiInterfaceManager* uiInterfaceManager = new UiInterfaceManager();
    UiInterfaceManager::instance = uiInterfaceManager;

    QQmlApplicationEngine engine;

    engine.addImportPath("qml/");
    engine.addImportPath(":/firmwares");
    engine.addImportPath(":/translations");

    qmlRegisterSingletonType<UiCore>("PangaeaFrontend", 1, 0, "UiCore", &UiCore::singletonProvider);
    qmlRegisterSingletonType<UiSettings>("PangaeaFrontend", 1, 0, "UiSettings", &UiSettings::singletonProvider);
    qmlRegisterSingletonType<UiInterfaceManager>("PangaeaFrontend", 1, 0, "InterfaceManager", &UiInterfaceManager::singletonProvider);

    //-------------------------------------------------------------------------------
    // connections
    //-------------------------------------------------------------------------------
    // QObject::connect(core, &Core::sgFirmwareVersionInsufficient, &uiCore, &UiCore::slProposeOfflineFirmwareUpdate, Qt::QueuedConnection);
    QObject::connect(netCore, &NetCore::sgFirmwareDownloaded, core, &Core::uploadFirmware);
    UiSettings::connect(uiSettings, &UiSettings::sgTranslatorChanged, &engine, &QQmlApplicationEngine::retranslate);

    QObject::connect(core, &Core::sgCurrentDeviceChanged, uiCore, &UiCore::slCurrentDeviceChanged, Qt::QueuedConnection);
    QObject::connect(core, &Core::sgSetProgress, uiCore, &UiCore::sgSetProgress, Qt::QueuedConnection);

    QObject::connect(core, &Core::sgRequestNewestFirmware, netCore, &NetCore::requestNewestFirmware);
    QObject::connect(netCore, &NetCore::sgNewAppVersionAvaliable, uiCore, &UiCore::sgNewAppVersionAvaliable);
    QObject::connect(netCore, &NetCore::sgNewFirmwareAvaliable, uiCore, &UiCore::slProposeNetFirmwareUpdate, Qt::QueuedConnection);
    QObject::connect(uiCore, &UiCore::sgDoOnlineFirmwareUpdate, netCore, &NetCore::requestFirmwareFile);
    QObject::connect(uiCore, &UiCore::sgCheckAppUpdates, netCore, &NetCore::requestAppUpdates);
    QObject::connect(netCore, &NetCore::sgDownloadProgress, uiCore, &UiCore::sgDownloadProgress, Qt::QueuedConnection);


    Core::connect(interfaceManager, &InterfaceManager::sgNewData, core, &Core::parseInputData, Qt::QueuedConnection);
    Core::connect(interfaceManager, &InterfaceManager::sgInterfaceConnected, core, &Core::slInterfaceConnected, Qt::QueuedConnection);

    // disconnect
    QObject::connect(uiCore, &UiCore::sgDisconnectFromDevice, core, &Core::disconnectFromDevice, Qt::QueuedConnection);
    Core::connect(core, &Core::sgReadyToDisconnect, interfaceManager, &InterfaceManager::disconnectFromDevice, Qt::QueuedConnection);

    QObject::connect(interfaceManager, &InterfaceManager::sgErrorDisconnect, uiCore, &UiCore::disconnectFromDevice);
    Core::connect(core, &Core::sgExchangeError, uiInterfaceManager, &UiInterfaceManager::sgExchangeError, Qt::QueuedConnection);

    Core::connect(core, &Core::sgWriteToInterface, interfaceManager, &InterfaceManager::writeToDevice, Qt::QueuedConnection);

    Core::connect(core, &Core::sgInterfaceTransmittingData, uiInterfaceManager, &UiInterfaceManager::sgInterfaceTransmittingData, Qt::QueuedConnection);
    Core::connect(core, &Core::sgInterfaceTransmittingDataFinished, uiInterfaceManager, &UiInterfaceManager::sgInterfaceTransmittingDataFinished, Qt::QueuedConnection);

    UiInterfaceManager::connect(uiInterfaceManager, &UiInterfaceManager::startScanning, interfaceManager, &InterfaceManager::startScanning);
    UiInterfaceManager::connect(uiInterfaceManager, &UiInterfaceManager::sgConnectToDevice, interfaceManager, &InterfaceManager::connectToDevice);
    UiInterfaceManager::connect(uiInterfaceManager, &UiInterfaceManager::sgRssiMeasuring, interfaceManager, &InterfaceManager::rssiMeasuring);
    UiInterfaceManager::connect(uiInterfaceManager, &UiInterfaceManager::logDataChanged, interfaceManager, &InterfaceManager::setLogEnadled);

    QObject::connect(uiCore, &UiCore::sgModuleNameChanged, interfaceManager, &InterfaceManager::setModuleName);
    QObject::connect(interfaceManager, &InterfaceManager::sgModuleNameUpdated, uiCore, &UiCore::setModuleName);

    // TODO InterfaceCore теперь в UI thread. Нужен ли отдельный объект?
    QObject::connect(interfaceManager, &InterfaceManager::sgDeviceListUpdated, uiInterfaceManager, &UiInterfaceManager::updateDevicesList);
    QObject::connect(interfaceManager, &InterfaceManager::sgConnectionStarted, uiInterfaceManager, &UiInterfaceManager::sgConnectionStarted);
    QObject::connect(interfaceManager, &InterfaceManager::sgInterfaceConnected, uiInterfaceManager, &UiInterfaceManager::slInterfaceConnected);
    QObject::connect(interfaceManager, &InterfaceManager::sgInterfaceError, uiInterfaceManager, &UiInterfaceManager::sgInterfaceError);
    QObject::connect(interfaceManager, &InterfaceManager::sgInterfaceUnavaliable, uiInterfaceManager, &UiInterfaceManager::slInterfaceUnavaliable);
    QObject::connect(interfaceManager, &InterfaceManager::sgDeviceUnavaliable, uiInterfaceManager, &UiInterfaceManager::sgDeviceUnavaliable);
    QObject::connect(interfaceManager, &InterfaceManager::sgInterfaceDisconnected, uiInterfaceManager, &UiInterfaceManager::sgInterfaceDisconnected);
    QObject::connect(interfaceManager, &InterfaceManager::sgRssiReaded, uiInterfaceManager, &UiInterfaceManager::setRssi);
    //----------------------------------------------------------------

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
        &app, []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);

    engine.loadFromModule("PangaeaFrontend", "Main");

    //----------------------------------------------------------------------
    return app.exec();
}

void manageSegFailure(int signalCode)
{
    qWarning() << "Critical fault! Code:" << signalCode;
    Logger::currentHandler->~Logger();

    signal(signalCode, SIG_DFL);
    QGuiApplication::exit(3);
}
