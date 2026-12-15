# Platform support

This page separates owner-confirmed product targets and policy from source-observed build configuration and validation evidence. A CMake branch or deployment script is not proof of a tested runtime or shippable package.

## Owner-confirmed target policy

| Platform | Product target | Confirmed policy |
|---|---|---|
| macOS | Yes | macOS 11 is currently required. Prefer Qt 6.7.3 compatibility where this can be achieved with small, localized code differences. |
| Windows | Yes | Same desktop product target scope as EgoApp. Minimum Windows version and exact release toolchain remain to be confirmed. |
| Linux | Yes | Same desktop product target scope as EgoApp. Supported distribution/version and exact release toolchain remain to be confirmed. |
| Android | Yes | Store distribution through Google Play. ARM ABIs only; x86 devices are out of scope. Qt version may be raised periodically to satisfy store requirements. |
| iOS | Yes | Store distribution through the App Store. Qt version may be raised periodically to satisfy store requirements. |

The desktop platforms are macOS, Windows, and Linux. Android and iOS are additional first-class product targets. The product aims to run on older devices where reasonable, but not at the cost of excessive application complexity or architectural compromise.

## Qt version policy

- Qt 6.12.1 is the current baseline on all platforms other than macOS.
- macOS should remain compatible with Qt 6.7.3 where feasible through small, localized source differences.
- If maintaining Qt 6.7.3 requires disproportionate complexity, raise the compatibility trade-off for an explicit decision rather than spreading compatibility workarounds throughout the codebase.
- Android/iOS Qt versions may be increased periodically to satisfy Google Play and App Store requirements.
- These are owner-provided development/release baselines, not evidence that every platform configuration has passed build, test, or runtime validation.

## Source-observed build configuration

| Platform | Configuration found in source | Additional notes / not established |
|---|---|---|
| macOS | Deployment target 11.0; universal `arm64;x86_64`; desktop QML entry point; Release packaging commands | Owner confirms macOS 11 is required and Qt 6.7.3 is preferred. Actual notarization/signing validation is not established by source alone. |
| Windows | `WIN32` desktop configuration; Release staging uses `windeployqt` and Inno Setup | Minimum Windows version and supported architectures still need confirmation. |
| Linux | `LINUX` desktop configuration; Release staging references `deploy_linux` and cqtdeployer-related assets | Supported distribution/version, architectures, and dependency baseline still need confirmation. |
| Android | Target SDK 36; minimum SDK 28; Android-specific sources and native libraries | Owner confirms ARM-only target policy. Exact ABI package names and minimum tested Android release are not confirmed here. |
| iOS | iOS-specific sources, Info.plist and bundle configuration; USB interface source excluded | Minimum iOS version and device baseline remain to be confirmed. |

## Build-system baseline

- Root CMake minimum: 3.21.1.
- C++ standard: C++17.
- Qt 6 is required.
- Root CMake always adds `WavConverterLib` and `PangaeaBackend` / `PangaeaFrontend`; it adds `WavConverterShell` only when neither Android nor iOS is targeted.
- The frontend chooses Desktop or Mobile QML entry points according to platform configuration.

## Platform release expectations

### macOS

The owner expects macOS builds and release packaging to follow the same process as EgoApp. An early refactoring milestone is to inspect EgoApp's current build, signing, notarization, and packaging workflow and port/adapt the applicable process to PangaeaApps. Do not invent command sequences or credentials; verify the current EgoApp implementation and document any intentional differences.

The source currently sets `CMAKE_OSX_DEPLOYMENT_TARGET=11.0` and `CMAKE_OSX_ARCHITECTURES=arm64;x86_64`. Release commands include `macdeployqt`, code signing, and package generation for App Store and Standalone paths. These commands do not establish that certificates, entitlements, notarization, or produced packages are currently valid.

### Windows

The frontend Release path copies the executable and documentation into `deploy_windows/release`, runs `windeployqt`, and invokes Inno Setup (`ISCC.exe`). Minimum Windows version, architecture policy, and current packaging validation remain open.

### Linux

The frontend Release path copies the executable and docs into `deploy_linux` and references a staged `libxcb-cursor.so.0` plus cqtdeployer. Target distribution/version, architecture, packaging formats, and runtime dependency policy remain open.

### Android

CMake currently sets target SDK 36 and minimum SDK 28. The owner confirms ARM-only distribution through Google Play. Release builds currently include manual final steps, including enabling/signing the Android package. Whether these steps can and should be automated in the build pipeline is a future implementation decision; store submission itself should not be assumed to be a CMake responsibility.

### iOS

The application is distributed through the App Store. The current release process includes manual packaging/handoff to Xcode. Investigate which signing/archive/export steps can be automated safely and which require Xcode or App Store Connect interaction. Do not assume the entire store release can be driven by CMake.

## Backend test policy

Backend tests are required on all target platforms: macOS, Windows, Linux, Android, and iOS, subject to the practical test execution capabilities of each platform. The test strategy must ensure that desktop changes do not break mobile and mobile changes do not break desktop.

The inspected baseline contains backend Qt Test sources, but root integration was disabled by commented-out CMake lines. Cross-platform test enablement and CI execution are required refactoring work, not a currently validated capability. Any platform-specific test exclusion must be explicit, technically justified, and documented.

## Validation status

No platform build, test, package, install, notarization, store upload, or runtime validation was performed for this documentation update. Add evidence only when reproducible and tied to a specific OS/Qt/toolchain configuration.

See [OPEN_QUESTIONS.md](OPEN_QUESTIONS.md) for remaining policy and implementation details.
