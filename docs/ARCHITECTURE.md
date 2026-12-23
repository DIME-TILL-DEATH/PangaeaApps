# Architecture

This document is a concise map of the current source tree and execution boundaries. It is not a target architecture for the ongoing refactoring.

## Source layout

- `PangaeaBackend/` — device-domain classes, protocol-facing logic, transport interfaces, models, modules, utilities, Mock devices, and thread controller.
- `PangaeaFrontend/` — application entry point, QML-facing C++ facades, QML modules, desktop/mobile UI, translations, manuals, and firmware resources.
- `tests/Backend/` — backend Qt Test sources.
- `tests/AudioConverter/` — focused conversion test sources.
- `deploy_windows/`, `deploy_mac/`, `deploy_linux/`, `deploy_android/`, `deploy_ios/` — packaging inputs and deployment assets.

## Startup overview

The current `PangaeaFrontend/main.cpp`:

1. Creates `QGuiApplication` and configures application metadata.
2. Creates `Core`, `NetCore`, and `InterfaceManager`.
3. Creates a `ThreadController` and moves `Core` and `NetCore` to the backend thread.
4. Creates UI-facing facades and registers them as QML singletons.
5. Connects UI, core, network, and interface signals/slots.
6. Loads the platform-specific QML application module.

This is a source-level outline, not a complete ownership or shutdown description. Trace construction, parenting, affinity, and connections before changing lifecycle behavior.

## Threading and Mock-device boundary

- The backend command-processing context is distinct from the Mock-device worker context.
- A dedicated Mock worker thread exists only while a Mock device is connected. It is stopped on disconnect and created again for a subsequent Mock connection.
- Mock replies and shared UART-buffer updates use asynchronous cross-thread communication; the shared buffer is mutex-protected.
- Mock-device processing must remain independent of the backend command-processing loop.

Preserve QObject affinity, queued signal/slot delivery, ownership, pending-event handling, and safe thread shutdown when changing this boundary.

## Frontend variants

CMake selects Desktop QML for desktop builds and Mobile QML for Android/iOS. Their component sets are configured in separate subdirectories. Keep platform-specific changes localized and verify resource/QML module registration after restructuring.

Update this overview only when major source boundaries, startup composition, or thread ownership change. Detailed implementation history belongs in Git commits, not here.
