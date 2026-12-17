# Architecture

This document is a deliberately high-level map of the current source tree. It is not a complete call graph, and it must not be read as a target architecture for the refactoring.

## Source layout

- `PangaeaBackend/` — device-domain classes, protocol-facing logic, transport interfaces, models, modules, utilities, mock devices, and thread controller.
- `PangaeaFrontend/` — application entry point, QML-facing C++ facades, QML modules, desktop/mobile UI, translations, manuals, and firmware resources.
- `WavConverterLib/` — converter library.
- `WavConverterShell/` — desktop shell added by the root build only when neither Android nor iOS is targeted.
- `tests/Backend/` — backend Qt Test targets and test sources; root integration is currently disabled by commented-out CMake lines.
- `deploy_windows/`, `deploy_mac/`, `deploy_linux/` — packaging inputs and deployment assets.

## Planned converter replacement

After the five-platform clean-checkout build task is complete, the agreed direction is to replace the external/legacy WAV/IR conversion stack with an application-owned Qt-based converter class and a dedicated window inside Pangaea. The intended cleanup includes the SoX dependency, `WavConverterLib`, `WavConverterShell`, and the standalone `IrConverter` target plus their deployment/package references.

This is planned work, not the current architecture. Until Task 2 in [the roadmap](ROADMAP.md) is implemented, the source tree and platform build flows still contain the legacy converter components. The detailed Qt API, format coverage, threading, and error-handling design remain to be established during that task.

## Startup and major objects

The inspected `PangaeaFrontend/main.cpp` currently:

1. Creates `QGuiApplication` and configures organization/application metadata.
2. Creates `Core`, `NetCore`, and `InterfaceManager`.
3. Creates a `ThreadController`, then moves `Core` and `NetCore` to its backend thread.
4. Creates UI-facing facades (`UiCore`, `UiSettings`, `UiInterfaceManager`) and registers them as QML singletons.
5. Connects UI, core, network, and interface signals/slots.
6. Loads the `PangaeaFrontend.Main` QML module with `loadFromModule`.

This is a source-level outline, not a complete ownership or shutdown description. In particular, the exact thread affinity of transport objects and the lifecycle of all heap-allocated objects need a dedicated review.

## Threading overview

The current `ThreadController` creates and starts two worker threads named `Backend thread` and `Connections thread`, and its destructor calls `quit()`/`wait()` on both.

The startup code explicitly moves `Core` and `NetCore` to the backend thread. `InterfaceManager` is constructed without a parent and is not explicitly moved in `main.cpp`. The owner confirms that the `Connections thread` is currently not used; do not assign responsibilities or infer object affinity from its existence. Its future removal or reuse is an architectural decision to make deliberately during refactoring.

## Offline / Mock Device boundary

The Offline interface is implemented in `PangaeaBackend/interfaces/offlineinterface.cpp` and `offlineinterface.h`.

- A dedicated `QThread` named `Mock thread` is created for the selected mock device.
- The mock worker thread must be active only while a Mock device is connected; it may be stopped/destroyed on disconnect and recreated on the next connection.
- A selected `AbstractMockDevice` implementation is moved to that thread.
- Mock replies and UART-buffer updates are connected using `Qt::QueuedConnection`.
- The shared UART `QByteArray` is protected by a `QMutex` when the interface appends outgoing data.
- The current mock inventory includes CP16 Legacy, CP16 Modern, LA3, and (outside Android/iOS) CP100FX mono and stereo variants.

**Required invariant:** mock-device processing simulates an independent physical device and must not depend on the backend command-processing loop. Preserve a separate execution context and asynchronous communication across this boundary. The thread's connect/disconnect and shutdown implementation must safely account for queued events, QObject ownership/affinity, and thread termination.

## Frontend variants

CMake selects `Desktop/qml/Main.qml` for desktop builds and `Mobile/qml/Main.qml` for Android/iOS. Desktop and mobile QML component sets are configured in separate CMake subdirectories. Keep platform-specific changes localized and verify resource/QML module registration after restructuring.

## Documentation boundary

Update this overview when major source boundaries, startup composition, or thread ownership change. Put detailed contracts in focused documents only when the corresponding subsystem has stabilized.
