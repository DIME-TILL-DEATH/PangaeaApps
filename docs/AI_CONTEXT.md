# AI context

This is a short entry point for coding agents, not a complete architecture manual or work log.

## Read in this order

1. [`AGENTS.md`](../AGENTS.md) — mandatory engineering and repository rules.
2. [`HANDOFF.md`](../HANDOFF.md) — current branch baseline, evidence, risks, and next action.
3. [Documentation index](README.md) — select architecture/platform material relevant to the task.
4. Source code, tests, build files, and relevant Git history — authoritative for current implementation.

## Project summary

PangaeaApps is a Qt 6 / C++17 / QML application suite for macOS, Windows, Linux, Android, and iOS. It contains a backend for device communication and device-domain behavior, desktop and mobile frontends, mock-device implementations, and WAV/IR converter components.

## Confirmed owner constraints

- Desktop targets are macOS, Windows, and Linux; mobile targets are Android and iOS, distributed through Google Play and the App Store.
- macOS 11 is currently required. Qt 6.7.3 compatibility is preferred on macOS when it can be maintained with small code differences.
- Qt 6.12.1 is the current baseline on platforms other than macOS. Mobile Qt versions may be raised to meet store requirements.
- Android Google Play Release packages contain `armeabi-v7a` and `arm64-v8a`. Debug builds use only the ABI of the Qt Android Kit selected by the developer; x86/x86_64 kits may be used for local debugging.
- iOS minimum deployment target is 13.0 for the current Qt 6.12 API usage; root CMake rejects lower targets and propagates the value to generated Xcode targets.
- Backend regression tests are required on all target platforms.
- The `Connections thread` currently exists in `ThreadController` but is not used.
- The Offline/Mock Device has a dedicated worker execution context only while a Mock device is connected. It must remain independent of the backend command-processing loop.
- Firmware repositories: [CP100FX](https://github.com/DIME-TILL-DEATH/pangaea_cp100fx), [CP16](https://github.com/DIME-TILL-DEATH/CP16), [CP100 Modern](https://github.com/DIME-TILL-DEATH/CP100_modern), and [Ultima U2](https://github.com/DIME-TILL-DEATH/ultima_u2_src). Legacy firmware is not publicly available; request it from the owner when needed.

## Agreed future direction

After all five platform clean-checkout build tasks are complete, Task 2 in [the roadmap](ROADMAP.md) is to replace the legacy WAV/IR converter stack with an application-owned Qt converter class and a dedicated in-app window. The planned removal covers SoX, `WavConverterLib`, `WavConverterShell`, the standalone `IrConverter` target, and obsolete deployment/package references. This is future work only; do not describe it as implemented or change the current converter architecture before that task is started.

## Important implementation baseline

- The root test integration was disabled in the inspected baseline even though backend Qt Test sources exist. Treat cross-platform backend test enablement as a required refactoring task, not as an already satisfied property.
- CMake platform conditionals describe configured build paths, not proof of a tested runtime or shippable package.
- The macOS release pipeline follows EgoApp: IrConverter is a plain executable in `Contents/MacOS`, deployed together with the main app by `macdeployqt -executable` so Qt frameworks/plugins are shared. Release includes universal arm64/x86_64 validation, App Store and Developer ID + Hardened Runtime Standalone packages, and manual Standalone notarization/stapling. The owner confirms the complete macOS Debug/Release, signing, packaging, notarization, installation, Gatekeeper, and runtime acceptance flow is complete on the designated Mac. The Qt 6.7.3 icon workaround explicitly stages `pangaea.icns` in `Contents/Resources`. See [macOS build and release](macOS_BUILD.md) and [the Standalone notarization procedure](../deploy_mac/Standalone/manual_notarization.md).
- Android/iOS store release flows currently include manual final steps. Do not assume those steps are automated or that CMake alone can perform store submission.

## Source layout

See [ARCHITECTURE.md](ARCHITECTURE.md). Avoid copying detailed class inventories into this entry point.
