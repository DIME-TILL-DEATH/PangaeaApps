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

The owner expects macOS builds and release packaging to follow the same process as EgoApp. The current EgoApp `dev` branch was inspected: its Release path deploys Qt dependencies, verifies minimum macOS load commands, creates App Store and Standalone packages, signs with AMT Developer ID identities, and provides a separate `notarytool`/stapler procedure for the Standalone package. PangaeaApps is being adapted to that flow; the existing CMake packaging commands still need a complete parity review and the manual notarization/stapling guide must be ported. Do not invent credentials or claim notarization until the produced package has been accepted and stapled.

The root `CMakeLists.txt` now sets `CMAKE_OSX_DEPLOYMENT_TARGET=11.0` and `CMAKE_OSX_ARCHITECTURES=arm64;x86_64` before the first `project()` call, so compiler/toolchain initialization sees the intended deployment target and universal architectures. The macOS frontend rejects Qt versions other than 6.7.3. The Release post-build path runs `macdeployqt`, then checks every Mach-O file in the deployed application bundle for both architectures and verifies Mach-O minimum-OS load commands against macOS 11.0. These safeguards have not yet been executed on the required Apple Silicon Mac.

### Windows

The frontend Release path copies the executable and documentation into `deploy_windows/release`, runs `windeployqt`, and invokes Inno Setup (`ISCC.exe`). Minimum Windows version, architecture policy, and current packaging validation remain open.

### Linux

The frontend Release path copies the executable and docs into `deploy_linux` and references a staged `libxcb-cursor.so.0` plus cqtdeployer. Target distribution/version, architecture, packaging formats, and runtime dependency policy remain open.

### Android

CMake currently sets target SDK 36 and minimum SDK 28. The owner confirms ARM-only distribution through Google Play. Release builds currently include manual final steps, including enabling/signing the Android package. Whether these steps can and should be automated in the build pipeline is a future implementation decision; store submission itself should not be assumed to be a CMake responsibility.

### iOS

The application is distributed through the App Store. The current release process includes manual packaging/handoff to Xcode. Investigate which signing/archive/export steps can be automated safely and which require Xcode or App Store Connect interaction. Do not assume the entire store release can be driven by CMake.

### Reproducible macOS configure/build commands

Use a clean checkout and a single-configuration Ninja generator so `CMAKE_BUILD_TYPE` selects the existing Debug/Release packaging branches. Install Qt 6.7.3 for macOS and the Xcode Command Line Tools first.

```bash
# Debug
cmake -S . -B build-macos-debug -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_PREFIX_PATH="$HOME/Qt/6.7.3/macos"
cmake --build build-macos-debug --parallel

# Release (also runs the current deploy/sign/package post-build commands)
cmake -S . -B build-macos-release -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$HOME/Qt/6.7.3/macos"
cmake --build build-macos-release --parallel
```

Launch the Debug application with:

```bash
open build-macos-debug/PangaeaFrontend/pangaea-desktop.app
```

The Release checks include `deploy_mac/verify_universal_macos.sh` (every Mach-O file must contain `arm64` and `x86_64`) and `deploy_mac/verify_min_macos.sh` (nested app metadata and Mach-O minimum-OS load commands must not require a macOS version newer than 11.0). These are documented commands, not validation evidence. Confirm the Qt installation path, configure/build results, runtime behavior, signing identities, package outputs, and notarization on the designated Mac before marking macOS complete.

## Backend test policy

Backend tests are required on all target platforms: macOS, Windows, Linux, Android, and iOS, subject to the practical test execution capabilities of each platform. The test strategy must ensure that desktop changes do not break mobile and mobile changes do not break desktop.

The inspected baseline contains backend Qt Test sources, but root integration was disabled by commented-out CMake lines. Cross-platform test enablement and CI execution are required refactoring work, not a currently validated capability. Any platform-specific test exclusion must be explicit, technically justified, and documented.

## Validation status

No platform build, test, package, install, notarization, store upload, or runtime validation was performed for this documentation update. Add evidence only when reproducible and tied to a specific OS/Qt/toolchain configuration.

See [OPEN_QUESTIONS.md](OPEN_QUESTIONS.md) for remaining policy and implementation details.
