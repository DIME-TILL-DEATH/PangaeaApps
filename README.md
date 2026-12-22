# PangaeaApps

PangaeaApps is a Qt/C++ and QML application suite for AMT Pangaea device families. The repository contains desktop and mobile frontends, the device/backend layer, and an in-app WAV-to-IR conversion pipeline based on Qt Multimedia.

The product targets macOS, Windows, Linux, Android, and iOS. The current desktop application version is **1.1.2612**; mobile versioning is independent. Android and iOS are distributed through their respective stores. This repository is entering an active refactoring cycle; the documentation records confirmed constraints and current source structure, not a promise that the current architecture is permanent.

## Project structure

- `PangaeaBackend/` — device/domain logic, transport interfaces, models, modules, mock devices, and backend threading.
- `PangaeaFrontend/` — Qt Quick/QML application, desktop and mobile presentation, UI-facing C++ facades, translations, manuals, and firmware resources.
- `PangaeaBackend/utils/audioirconverter.*` — Qt Multimedia WAV decoding and mono / 48 kHz / signed-24-bit PCM WAV output.
- `PangaeaFrontend/irbatchconverter.*` and `PangaeaFrontend/Desktop/qml/Layouts/IrConverterWindow.qml` — desktop batch-conversion workflow.
- `tests/Backend/` — backend Qt Test sources; currently not enabled by the root build.
- `deploy_*/` — platform packaging inputs and deployment assets.
- `deploy_windows/resources/` — tracked Windows installer resources, including the x64 VC++ redistributable and installer artwork.
- `deploy_windows/bin/` — generated Windows installer output (ignored by Git).
- The Windows application Release staging directory is `<build-dir>/bin/release` and can be safely removed between builds.

## Supported product targets and Qt baseline

- **macOS:** macOS 11 is currently required. Qt 6.7.3 compatibility is preferred when achievable with small, localized code differences.
- **Windows and Linux:** desktop product targets, aligned with EgoApp's desktop scope. Minimum OS/distribution baselines remain to be confirmed.
- **Android:** Google Play distribution; ARM ABIs only, with x86 devices out of scope.
- **iOS:** App Store distribution.
- **Qt:** 6.12.1 is the current baseline except for the macOS compatibility target above. Mobile Qt versions may be raised to meet store requirements.

The product aims to run on older devices where reasonable, without excessive complexity or compromises to maintainability. See [Platform support](docs/PLATFORM_SUPPORT.md) for details and validation status. Clean-checkout build and packaging instructions are available for [Windows](docs/WINDOWS_BUILD.md), [Linux](docs/LINUX_BUILD.md), [Android](docs/ANDROID_BUILD.md), and [iOS](docs/IOS_BUILD.md).

## Build baseline visible in source

- CMake minimum: 3.21.1 at the repository root.
- C++ standard: C++17.
- Qt: Qt 6 with CMake/QML module integration.
- Android: target SDK 36, minimum SDK 28 are set in `PangaeaFrontend/CMakeLists.txt`.
- macOS: deployment target 11.0 and universal `arm64;x86_64` are set before compiler initialization; Qt 6.7.3 is pinned for macOS. See [macOS build and release](docs/macOS_BUILD.md) for clean build commands and Release packaging.

These are source-level build settings, not evidence that every platform configuration has been built or validated.

## Agent documentation

Start with [AGENTS.md](AGENTS.md), then [docs/AI_CONTEXT.md](docs/AI_CONTEXT.md). See the [documentation index](docs/README.md) for architecture, platform notes, and remaining open questions.

## License

See [LICENSE.md](LICENSE.md).
