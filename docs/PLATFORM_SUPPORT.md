# Platform support

This page separates owner-confirmed product targets and policy from source-observed build configuration and validation evidence. A CMake branch or deployment script is not proof of a tested runtime or shippable package.

## Owner-confirmed target policy

| Platform | Product target | Confirmed policy |
|---|---|---|
| macOS | Yes | macOS 11 is currently required. Prefer Qt 6.7.3 compatibility where this can be achieved with small, localized code differences. |
| Windows | Yes | Dedicated clean-build host: Windows 10 version 1809 with Qt 6.12.1. This does not establish the minimum supported end-user Windows version. |
| Linux | Yes | Same desktop product target scope as EgoApp. Supported distribution/version and exact release toolchain remain to be confirmed. |
| Android | Yes | Google Play Release distribution uses `armeabi-v7a` and `arm64-v8a`. Debug builds use only the developer-selected Qt Android Kit ABI, including x86/x86_64 when installed. Qt version may be raised periodically to satisfy store requirements. |
| iOS | Yes | The minimum deployment target is inherited from the selected Qt iOS toolchain; the project does not pin a separate iOS minimum. Owner confirms Debug launch on a physical iPhone and successful Release compilation/archive/IPA export with Qt 6.12.1; broader device compatibility and IPA verification remain unestablished. |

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
| macOS | Deployment target 11.0; universal `arm64;x86_64`; desktop QML entry point; Release packaging commands | Owner confirms macOS 11 is required and Qt 6.7.3 is preferred. Complete Debug/Release and distribution acceptance is owner-confirmed on the designated Mac. |
| Windows | `WIN32` desktop configuration; Release staging writes to `<build-dir>/bin/release`; Inno Setup writes the installer to `deploy_windows/artifacts`; x64 installer embeds the tracked redistributable from `deploy_windows/resources` | Windows 10 version 1809 is the agreed build host, not yet the declared minimum end-user OS. Windows Release packaging requires the tracked x64 VC++ Redistributable in `deploy_windows/resources` and Inno Setup. |
| Linux | `CMAKE_SYSTEM_NAME=Linux` desktop configuration; Release stages dependencies and Debian assembly under the build directory, then writes tar.gz and Debian packages to `deploy_linux/artifacts` using cqtdeployer | Owner reports successful Debug and Release builds and generation of both package formats on Ubuntu 24.04 / Qt 6.12.1. Only QML type-metadata warnings remain at configure time; runtime and package installation checks are open. Supported end-user distributions/versions and architecture policy remain to be confirmed. |
| Android | Target SDK 36; minimum SDK 28; Debug uses the selected Qt Kit ABI; Release explicitly packages `armeabi-v7a` + `arm64-v8a`; ABI-specific OpenMP/SoX libraries; pinned KDAB Android OpenSSL source | Owner confirms ARM-only Google Play Release policy. Debug build is owner-reported successful; Honor Magic 8 Pro UI/insets/touch behavior needs investigation. Release AAB and signature remain unverified. |
| iOS | iOS-specific sources, custom Info.plist, launch screen and asset catalog; legacy converter dependency links a static SoX archive without CMake-time existence/architecture inspection; Xcode generator required; root CMake detects the mobile SDK from the pre-project `CMAKE_OSX_SYSROOT`, then inherits the deployment target from Qt and propagates it to Xcode targets after `project()` | The effective minimum iOS version follows the installed Qt version. Owner-reported feature-branch checks: Debug device launch, Release compilation, Xcode Archive, and IPA export succeeded on 2026-12-17 with Qt 6.12.1 / Xcode 27.2 / iOS SDK 27.2. Independent IPA verification and clean-checkout validation from integrated `dev` remain pending. Task 1 acceptance targets a physical device; Simulator support is deferred until the planned converter replacement. See [iOS build guide](IOS_BUILD.md). |

## Build-system baseline

- Root CMake minimum: 3.21.1.
- C++ standard: C++17.
- Qt 6 is required.
- Root CMake always adds `WavConverterLib` and `PangaeaBackend` / `PangaeaFrontend`; it adds `WavConverterShell` only when neither Android nor iOS is targeted.
- The frontend chooses Desktop or Mobile QML entry points according to platform configuration.

## Platform release expectations

### macOS

The macOS release pipeline is configured from the current EgoApp implementation. Release packaging produces an App Store package and a Developer ID Standalone package. The Standalone package is manually notarized and stapled using [manual_notarization.md](../deploy_mac/Standalone/manual_notarization.md); the App Store package follows the existing App Store Connect handoff.

The root CMake configuration establishes `CMAKE_OSX_DEPLOYMENT_TARGET=11.0` and `CMAKE_OSX_ARCHITECTURES=arm64;x86_64` before the first `project()` call and pins Qt 6.7.3 for the complete macOS build. IrConverter follows EgoApp’s WavConverter model: it is a plain executable at `Contents/MacOS/IrConverter`, launched directly by the frontend. `macdeployqt` deploys the main app and helper executable together, sharing the outer app’s Qt frameworks and plugins. The helper executable receives its own App Store child-process entitlements or Developer ID Hardened Runtime signature. Release validation scans every Mach-O file in the assembled outer bundle, including the nested helper, for both architectures and checks Mach-O minimum-OS load commands.

The App Store bundle is signed with Apple Distribution and its installer with 3rd Party Mac Developer Installer. The Standalone bundle is signed with Developer ID Application, Hardened Runtime, and secure timestamps; its installer is signed with Developer ID Installer. The build verifies app and package signatures.

Owner-reported validation (2026-12-16): the complete macOS acceptance flow is confirmed successful on the designated Apple Silicon Mac. This includes Debug build and launch, Release build, universal `arm64;x86_64` and macOS 11 compatibility checks, App Store and Developer ID Standalone package creation, signing verification, Standalone notarization with Apple's `Accepted` result, stapling, package/Gatekeeper checks, installation, and runtime verification. The Qt 6.7.3 icon workaround explicitly copies `pangaea.icns` into `Contents/Resources` in both Debug and Release bundles. The current desktop application version is `1.1.2613`; mobile versioning is independent. The preceding owner-reported macOS acceptance run used `1.1.2612`; the updated version and current App Store signing correction require a fresh Release validation.

### Windows

The Windows clean-build target is a dedicated PC running Windows 10 version 1809 with Qt 6.12.1. The current installer target is x64; this build-host requirement does not by itself define the minimum supported end-user Windows version.

The Release flow follows the current EgoApp implementation: stage the Pangaea and IrConverter executables plus the converter DLL in `<build-dir>/bin/release`, run `windeployqt` for both executables, include application documentation, and generate the Inno Setup script in `<build-dir>/bin` and write the installer to `deploy_windows/artifacts`. The tracked `deploy_windows/resources/vc_redist.x64.exe` prerequisite is embedded directly by Inno Setup and remains outside the disposable build output. The installer checks the installed Microsoft Visual C++ runtime and installs the bundled x64 redistributable only when the required runtime is absent. Windows signing is not required.

See [Windows build and release](WINDOWS_BUILD.md) for prerequisites, clean-checkout commands, redistributable placement, and validation steps. The owner confirms that the Windows Debug/Release builds and installer acceptance flow pass on the designated Windows PC; the corrected output-directory layout is a follow-up build-system change and requires a fresh owner-side Release/installer check.

### Linux

The Linux Release path stages the application under the build directory, deploys both `Pangaea-desktop` and `IrConverter` with the selected Qt kit through cqtdeployer, and creates the existing tar.gz and Debian package formats in `deploy_linux/artifacts`; disposable deployment and Debian staging remain in the build directory. The Debian package architecture is mapped from `CMAKE_SYSTEM_PROCESSOR` (`x86_64` to `amd64`, `aarch64` to `arm64`); unsupported processor names fail configuration, and the package is no longer incorrectly marked `Architecture: all`.

Owner-reported validation on Ubuntu 24.04 with Qt 6.12.1 confirms successful Debug and Release builds and generation of both Release package formats. The previous QTP0001/QTP0004 policy and missing Qt Bluetooth/SerialPort imported-target warnings are no longer reported; only QML type-metadata (`.qmltypes`) warnings remain and are not yet diagnosed. Debug launch, archive inspection/extraction and launch, Debian installation, desktop-entry launch, and IR Converter runtime checks remain open. Supported end-user distributions and architecture policy are still not established.

### Android

CMake sets target SDK 36 and minimum SDK 28. Debug targets the ABI of the selected Qt Android Kit; Release explicitly packages `armeabi-v7a` and `arm64-v8a` for Google Play. The ABI-specific OpenMP and SoX libraries are checked at configure time, and the selected OpenMP library is linked from the same ABI-specific path that is packaged. The KDAB Android OpenSSL helper is fetched from an immutable commit rather than the moving `master` branch.

The Android Gradle template is aligned with Qt 6.12's documented Gradle 9.5.1 / Android Gradle Plugin 9.2.1 toolchain. The build guide documents Qt 6.12.1, JDK 21, Android SDK/NDK prerequisites, Debug APK installation, Release AAB signing through local environment variables, and artifact verification.

The owner reports successful Debug and Release builds from Qt Creator on Windows and confirms by inspecting the generated AAB that native libraries for both `armeabi-v7a` and `arm64-v8a` are present. AAB signature verification and clean-checkout Debug/Release validation on the designated Ubuntu 24.04 host remain open. On the Honor Magic 8 Pro, the current UI overlaps the camera/status-bar area, the navigation-bar region is white, and touch coordinates appear vertically offset. The custom `MainActivity.java` applies edge-to-edge mode and manually pads only the bottom content inset; the cause is not yet confirmed. Android UI/insets acceptance remains open. Store upload/publication remains manual and out of scope.

### iOS

The iOS App Store bundle version is configured independently from Android: `CFBundleVersion=1.2.14` and `CFBundleShortVersionString=2.14`; Android retains `1.2.15`.

Qt Creator is the primary IDE for CMake configuration, Debug/Release builds, deployment, and C++ debugging. Apple's Xcode toolchain and iOS SDK remain mandatory; Qt Creator invokes Xcode tooling for device deployment. The CMake configuration requires the Xcode generator and the current legacy converter stack links a platform-specific SoX archive. CMake selects the archive by SDK but does not validate its existence or architecture at configure time. The minimum deployment target is supplied by the selected Qt iOS toolchain rather than pinned by the project. Root CMake identifies an iOS SDK from `CMAKE_OSX_SYSROOT` before `project()`, then propagates the Qt-provided deployment target to generated Xcode targets after the toolchain initializes.

Owner-reported feature-branch validation (2026-12-17) with Qt 6.12.1, Xcode 27.2 (27B52), and iOS SDK 27.2: CMake configuration, Debug build, local signing, physical-device deployment and launch, Release compilation, Xcode Archive, and App Store IPA export succeeded. The previously exported IPA has not been independently verified; the new one-command release automation is source-level only and still needs owner-side execution. App Store Connect upload/processing has not been performed. Clean-checkout validation from integrated `dev` remains pending.

Task 1 iOS acceptance targets a physical iPhone/iPad. Simulator support is deliberately deferred; do not create a separate SoX Simulator build as part of the current clean-checkout build task. After all five platform build tasks are complete, the roadmap schedules replacement of SoX and the external converter components with an in-app Qt-based converter. Reassess Simulator support as part of that work.

The iOS application target's CMake `POST_BUILD` hook runs for the actual Xcode `Release` configuration, so the ordinary Qt Creator Release build creates a signed Xcode Archive, exports the App Store IPA, and verifies its structure, architecture, Team ID, and signature. Debug builds do not run the distribution pipeline. A packaging failure fails the Release build. `deploy_ios/release_ipa.sh` implements the pipeline and `deploy_ios/verify_ipa.sh` remains an independent diagnostic. App Store Connect upload and processing remain manual. The integrated hook is not yet owner-validated on macOS. See [iOS build and release](IOS_BUILD.md).

### Reproducible macOS configure/build commands

Prerequisites, clean Debug/Release commands, package outputs, signing identities, and manual notarization are documented in [macOS build and release](macOS_BUILD.md). The guide describes the configured workflow; record actual build/runtime/package evidence separately after execution on the designated Mac.

## Backend test policy

Backend tests are required on all target platforms: macOS, Windows, Linux, Android, and iOS, subject to the practical test execution capabilities of each platform. The test strategy must ensure that desktop changes do not break mobile and mobile changes do not break desktop.

The inspected baseline contains backend Qt Test sources, but root integration was disabled by commented-out CMake lines. Cross-platform test enablement and CI execution are required refactoring work, not a currently validated capability. Any platform-specific test exclusion must be explicit, technically justified, and documented.

## Validation status

macOS Debug/Release and full distribution validation are owner-confirmed complete on the designated Mac. Windows Debug/Release and installer acceptance are owner-confirmed complete on the designated Windows PC; the revised output-directory layout still requires a focused recheck. Linux and Android acceptance remain open. iOS feature-branch Debug/device and Release/archive/export checks are owner-confirmed; independent IPA verification and post-integration clean-checkout validation on `dev` remain open. Feature-branch acceptance does not replace the required post-integration validation on `dev`. See [OPEN_QUESTIONS.md](OPEN_QUESTIONS.md) for remaining policy and implementation details.
