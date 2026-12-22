# Platform support

This page distinguishes owner-confirmed product targets, source-observed configuration, and actual validation evidence. A CMake branch or deployment script is not proof of a tested runtime or shippable package.

## Owner-confirmed target policy

| Platform | Product target | Confirmed policy |
|---|---|---|
| macOS | Yes | macOS 11 is required. Prefer Qt 6.7.3 compatibility where this can be achieved with small, localized code differences. |
| Windows | Yes | Dedicated clean-build host: Windows 10 version 1809 with Qt 6.12.1. This does not establish the minimum supported end-user Windows version. |
| Linux | Yes | Same desktop product target scope as EgoApp. Supported distribution/version and exact release toolchain remain to be confirmed. |
| Android | Yes | Google Play Release distribution uses armeabi-v7a and arm64-v8a. Debug builds use the developer-selected Qt Android Kit ABI, including x86/x86_64 when installed. |
| iOS | Yes | The minimum deployment target is inherited from the selected Qt iOS toolchain; the project does not pin a separate iOS minimum. |

Desktop platforms are macOS, Windows, and Linux. Android and iOS are first-class product targets. The product aims to run on older devices where reasonable, but not at the cost of excessive application complexity or architectural compromise.

## Qt version policy

- Qt 6.12.1 is the current baseline on platforms other than macOS.
- macOS should remain compatible with Qt 6.7.3 where feasible through small, localized source differences.
- If maintaining Qt 6.7.3 requires disproportionate complexity, raise the compatibility trade-off for an explicit decision rather than spreading workarounds throughout the codebase.
- Android/iOS Qt versions may be increased periodically to satisfy Google Play and App Store requirements.
- These are owner-provided development/release baselines, not evidence that every platform configuration has passed build, test, or runtime validation.

## Source-observed build configuration

| Platform | Configuration found in source | Additional notes / not established |
|---|---|---|
| macOS | Deployment target 11.0; universal arm64;x86_64; Qt 6.7.3; desktop QML entry point; Release packaging commands | Owner confirms the complete pre-migration Debug/Release and distribution acceptance flow on the designated Mac. Repeat clean-checkout validation after converter migration. |
| Windows | WIN32 desktop configuration; Release staging under <build-dir>/bin/release; Inno Setup writes the installer to deploy_windows/artifacts; x64 installer embeds the tracked redistributable | Windows 10 version 1809 is the agreed build host, not the declared minimum end-user OS. The revised output-directory layout still requires an owner-side Release/installer recheck. |
| Linux | CMAKE_SYSTEM_NAME=Linux; Release stages dependencies and Debian assembly under the build directory, then writes tar.gz and Debian packages to deploy_linux/artifacts using cqtdeployer | Owner reports successful Debug/Release builds and package generation on Ubuntu 24.04 / Qt 6.12.1. Runtime launch, archive extraction, Debian installation, and supported end-user distributions remain open. |
| Android | Target SDK 36; minimum SDK 28 (Android 9 / API 28); Debug uses the selected Qt Kit ABI; Release packages armeabi-v7a + arm64-v8a; pinned KDAB Android OpenSSL source | Earlier QAudioDecoder smoke tests passed on one modern device and one Android 10 device (Android 10 on the preserved control branch). On 2026-12-22, the owner reported that upload-time conversion on a modern device failed to open a WAV that passed format inspection. The migration now copies SAF URIs to app-private storage with `QFile::copy()` before inspection/conversion; modern-device retest is pending. |
| iOS | iOS-specific sources, custom Info.plist, launch screen and asset catalog; Xcode generator; Qt Multimedia FFmpeg frameworks embedded with qt_add_ios_ffmpeg_libraries() | A physical iPad QAudioDecoder smoke test passed with Qt 6.12.1 / FFmpeg 9.0.2. Post-migration Release Archive/IPA embedding and signing must be rechecked. Independent IPA verification remains open. |

## Qt Multimedia and FFmpeg

The in-app converter uses Qt Multimedia's QAudioDecoder. It requests mono, 48 kHz, Int32 decoded buffers and packs them into signed little-endian 24-bit PCM WAV. Upload-time conversion runs synchronously on the application thread on all platforms; desktop batch conversion remains on a worker thread. The required output format is mono / 48,000 Hz / signed 24-bit PCM. Input is WAV-only, full decoded duration is preserved, and no generic product-size cap is applied. The RIFF 32-bit container limit is the only format-level output bound.

On Android and iOS, QT_MEDIA_BACKEND=ffmpeg is set before QGuiApplication construction. The Android native backend does not implement QAudioDecoder::setAudioFormat(), which the converter needs. Android SAF `content://` selections are copied to a unique app-private local file with Qt `QFile::copy()` before format inspection or decoding; this restores the previously working URI-to-local-file boundary and avoids asking QAudioDecoder to open a content URI. Upload-time conversion runs synchronously in the application thread on all platforms so the conversion step cannot race the device's sequential upload/acknowledgement queue. On iOS, Qt's FFmpeg frameworks are embedded with qt_add_ios_ffmpeg_libraries(); this requires CMake 3.28+ and an iOS Qt package that includes the helper. The custom iOS Info.plist retains the camera and microphone usage-description keys required by Qt Multimedia.

Physical-device validation completed before the temporary smoke-test harness was removed:

- Android: FFmpeg backend initialized; QAudioDecoder::isSupported() was true; actual decoded buffers were mono / 48 kHz / Int32; stereo 16 kHz / 16-bit WAV converted to mono / 48 kHz / signed 24-bit PCM WAV. The smoke test passed. A SIGBUS occurred after main() returned 0 during Qt main-loop shutdown; the owner explicitly deferred this separate lifecycle issue.
- iOS: FFmpeg 9.0.2 initialized on a physical iPad; QAudioDecoder was supported; actual buffers were mono / 48 kHz / Int32; the same conversion scenario passed.
- Android 10: the owner reports that the physical-device smoke test passed on the preserved control branch `refactor/in-app-audio-converter`. This confirms the tested Android 10 device/configuration only; post-migration signed AAB and full application acceptance remain separate checks.

The temporary startup smoke-test path, test-only code, diagnostics, and instructions have been removed. Permanent focused converter tests remain under tests/AudioConverter.

## Build-system baseline

- Root CMake minimum: 3.21.1; iOS Qt Multimedia integration requires CMake 3.28+.
- C++ standard: C++17.
- Qt 6 is required.
- Root CMake adds PangaeaBackend and PangaeaFrontend; there are no SoX, WavConverterLib, WavConverterShell, or standalone IrConverter targets.
- PangaeaBackend links Qt Multimedia for QAudioDecoder.
- PangaeaFrontend links Qt Concurrent for desktop batch conversion; upload-time conversion runs on the application thread on all platforms.
- Android packages no SoX or OpenMP converter libraries.
- The frontend chooses Desktop or Mobile QML entry points according to platform configuration.

## Platform release expectations

### macOS

The macOS release pipeline follows the current EgoApp process. Release packaging produces an App Store package and a Developer ID Standalone package. The Standalone package is manually notarized and stapled using deploy_mac/Standalone/manual_notarization.md; the App Store package follows the existing App Store Connect handoff.

The root CMake configuration establishes CMAKE_OSX_DEPLOYMENT_TARGET=11.0 and CMAKE_OSX_ARCHITECTURES=arm64;x86_64 before the first project() call and pins Qt 6.7.3. The Pangaea application is deployed and signed as one bundle; there is no separate IR converter executable or child-process entitlement. macdeployqt deploys the Qt Multimedia backend and other Qt runtime dependencies.

Owner-reported validation (2026-12-16) confirms the complete pre-migration macOS acceptance flow on the designated Apple Silicon Mac, including Debug/Release, universal architecture and macOS 11 checks, App Store and Developer ID Standalone packages, signing verification, notarization, stapling, Gatekeeper checks, installation, and runtime verification. Repeat the clean-checkout build and package checks after migration. The Qt 6.7.3 icon workaround explicitly copies pangaea.icns into Contents/Resources in both Debug and Release bundles. Desktop application version: 1.1.2612; mobile versioning is unchanged.

### Windows

The Windows clean-build target is a dedicated PC running Windows 10 version 1809 with Qt 6.12.1. The current installer target is x64; this build-host requirement does not by itself define the minimum supported end-user Windows version.

The Release installer contains the Pangaea application and its actual Qt/runtime dependencies only. The tracked deploy_windows/resources/vc_redist.x64.exe prerequisite is embedded directly by Inno Setup and remains outside disposable build output. The installer checks the installed Microsoft Visual C++ runtime and installs the bundled x64 redistributable only when required. Windows signing is not required.

See Windows build and release (WINDOWS_BUILD.md). Repeat the Release/installer check after migration.

### Linux

The Linux Release flow deploys only Pangaea-desktop and creates the existing tar.gz and Debian package formats in deploy_linux/artifacts. No converter helper executable, converter library, SoX runtime, or OpenMP converter files are deployed. Verify that the Qt Multimedia FFmpeg backend and its runtime dependencies are available in the packaged application; focused desktop converter CI is not package validation.

Owner-reported validation on Ubuntu 24.04 / Qt 6.12.1 confirms successful Debug/Release builds and generation of both Release package formats. QML type-metadata warnings remain undiagnosed. Debug launch, archive extraction/launch, Debian installation, desktop-entry launch, and in-app IR conversion runtime checks remain open. Supported end-user distributions and architecture policy are not yet established.

### Android

CMake sets target SDK 36 and minimum SDK 28. Debug targets the ABI of the selected Qt Android Kit; Release explicitly packages armeabi-v7a and arm64-v8a for Google Play. No SoX or OpenMP converter libraries are linked or copied. The KDAB Android OpenSSL helper is fetched from an immutable commit rather than the moving master branch.

The Android Gradle template is aligned with Qt 6.12's documented Gradle 9.5.1 / Android Gradle Plugin 9.2.1 toolchain. See Android build (ANDROID_BUILD.md) for Qt/JDK/SDK/NDK prerequisites and AAB verification. The owner reports successful pre-migration Debug/Release builds and confirms both required native ABIs in the generated AAB; signature verification and clean-checkout validation on the designated Ubuntu 24.04 host remain open. Android UI/insets behavior on the Honor Magic 8 Pro also remains open. Store upload/publication remains manual and out of scope.

### iOS

Qt Creator is the primary IDE for CMake configuration, Debug/Release builds, deployment, and C++ debugging. Apple's Xcode toolchain and iOS SDK remain mandatory. The CMake configuration requires the Xcode generator. The minimum deployment target is supplied by the selected Qt iOS toolchain rather than pinned by the project.

Owner-reported feature-branch validation (2026-12-17) with Qt 6.12.1, Xcode 27.2 (27B52), and iOS SDK 27.2: CMake configuration, Debug build, local signing, physical-device deployment/launch, Release compilation, Xcode Archive, and App Store IPA export succeeded. The physical iPad converter smoke test also passed. After migration, repeat the Debug device test and Release Archive/export, verifying that FFmpeg frameworks remain embedded and signed. Independent IPA verification with deploy_ios/verify_ipa.sh remains deferred; App Store Connect upload/processing is out of scope.

Task 1 iOS acceptance targets a physical iPhone/iPad. Simulator support remains deferred and should be reassessed against the Qt Multimedia FFmpeg backend; no separate SoX Simulator archive is required. See iOS build and release (IOS_BUILD.md).

## Backend tests and CI

Backend tests are required on all target platforms, subject to practical test execution capabilities. The inspected baseline still has root backend-test integration commented out; cross-platform backend test enablement remains separate refactoring work.

The focused .github/workflows/audio-converter-ci.yml workflow builds and runs tests/AudioConverter on Ubuntu 22.04 / Qt 6.12.1, Windows Server 2022 / Qt 6.12.1, and macOS 15 Intel / Qt 6.7.3. Run [#51028158559](https://github.com/DIME-TILL-DEATH/PangaeaApps/actions/runs/51028158559) passed configure, build, and tests on all three jobs. The suite covers WAV conversion, non-WAV/malformed rejection, ancillary/odd RIFF chunks, preservation beyond the former 32 KB limit, device-specific frame-aligned trimming, and worker-thread decoding. It does not configure or package the full Pangaea application and does not cover Android/iOS runtime or Release package validation.

## Remaining converter acceptance

Use [DEVICE_ACCEPTANCE_CHECKLIST.md](DEVICE_ACCEPTANCE_CHECKLIST.md) as the minimum acceptance scope for the current migration milestone. Functional checks run in Debug only. Release is checked for successful configure/build; Release runtime behavior is not repeated.

The required result is a working converter on macOS, Windows, Linux, Android, and iOS, plus successful Release builds. Do not expand this milestone into device discovery, unrelated UI, packaging, installer, signing, notarization, or store-submission acceptance.

The desktop converter CI validates the focused converter target on Ubuntu, Windows, and macOS, but the standalone QML workflow still needs a real application check. Android SAF URI copying and synchronous sequential upload-time conversion have been implemented in response to owner-reported failures; both still require owner runtime retesting. iOS physical-device conversion and Linux/macOS desktop application paths remain to be confirmed on the migration branch.

Do not infer full platform acceptance from the focused desktop converter CI.
