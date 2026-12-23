# Architecture

This document describes the implemented source boundaries and execution model. It must not describe planned behavior as already implemented.

## Source layout

- `PangaeaBackend/` — device-domain classes, protocol handling, transport interfaces, models, modules, utilities, Mock devices, and Core/NetCore.
- `PangaeaFrontend/` — application entry point, QML-facing C++ facades, QML modules, desktop/mobile UI, translations, manuals, and firmware resources.
- `tests/Backend/` and `PangaeaBackend/tests/` — backend Qt Test sources and legacy device integration tests.
- `deploy_windows/`, `deploy_mac/`, `deploy_linux/`, `deploy_android/`, `deploy_ios/` — packaging inputs and deployment assets.

## Implemented execution model

The application creates `Core`, `NetCore`, and `InterfaceManager` in the Main thread. Their QML-facing device tree, transport interfaces, and network manager also live in Main. The former production BackendThread has been removed.

- **Main thread:** QGuiApplication, QML engine and UI facades, Core, NetCore, InterfaceManager, USB, BLE, OfflineInterface, QSerialPort, BLE controller/service objects, QNetworkAccessManager, and current AbstractDevice/models.
- **Independent MockThread:** created lazily by OfflineInterface for each active Offline connection. The Mock worker owns its protocol parser and incremental IR upload state; queued QByteArray value messages cross the boundary.
- **No BackendThread:** Core command chunk pacing uses a single-shot QTimer. QNetworkAccessManager, QSerialPort, and BLE service operations use asynchronous APIs/queues. The current device QObject tree remains in Main, so QML no longer receives a QObject that lives in a backend worker thread.

## Transport behavior

- Core preserves command order with a timer-driven chunk sender and a 16 MiB pending-command byte budget. Existing USB/default (512 bytes / 50 ms) and BLE (120 bytes / 150 ms) pacing is retained pending validation against transport completion.
- USB has a bounded write queue and tracks partial QSerialPort acceptance plus `bytesWritten`.
- BLE has a bounded write queue and permits one WriteWithResponse operation in flight, advancing on `characteristicWritten`.
- NetCore uses QNetworkAccessManager's asynchronous API in Main.
- These source changes are not proof of hardware behavior; USB/BLE require platform and physical-device validation.

## QObject ownership and QML

Core owns `currentDevice` as a child. Both now live in Main; the invalid attempt to move a parented device to the GUI thread is removed. Core publishes `nullptr` to UiCore before deleting/replacing the previous device, and the same-thread current-device notification is delivered directly to avoid a stale QML pointer window.

## Offline Mock boundary — remaining work

OfflineInterface is the only application component that selects concrete Mock types and controls the Mock thread. A private MockWorkerHost creates the concrete device inside MockThread after its event loop starts. OfflineInterface sends copied QByteArray messages through a queued slot; the worker owns its parser and IR upload receive state. No shared UART buffer or mutex crosses the thread boundary. The thread is created on connect. Normal disconnect invalidates the session and requests quit without blocking the GUI; the finished thread is deleted asynchronously. OfflineInterface joins any retiring threads during destruction.

```mermaid
flowchart LR
    subgraph Main["Main thread"]
        QML["QML / UI facades"]
        Core["Core + current AbstractDevice"]
        Net["NetCore + QNetworkAccessManager"]
        IM["InterfaceManager"]
        USB["USB / QSerialPort"]
        BLE["BLE / Qt Bluetooth"]
        OFF["OfflineInterface"]
    end
    subgraph Mock["Independent MockThread"]
        Worker["Mock QObject + parser"]
    end
    QML <--> Core
    Core <--> IM
    IM --> USB
    IM --> BLE
    IM --> OFF
    OFF -->|"queued QByteArray"| Worker
    Worker -->|"queued reply QByteArray"| OFF
    Net <--> QML
```

Update this page when the remaining Mock boundary changes or when source ownership changes again. Detailed implementation history belongs in Git commits and the threading audit report.
