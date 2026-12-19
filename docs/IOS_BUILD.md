# iOS development, build, and App Store export

Qt Creator is the primary IDE for editing, configuring, building, deploying, and debugging Pangaea on iOS. Xcode remains a mandatory Apple toolchain and is used by Qt Creator underneath. Its GUI is needed for one-time account/device setup and may be needed for occasional signing or archive inspection.

A successful build is not proof that the app launches on a device or that an exported IPA is correctly signed. Record actual checks in [the roadmap](ROADMAP.md).

## Prerequisites

- Apple Silicon Mac.
- Xcode with the iOS platform and Command Line Tools installed. Check compatibility with Qt 6.12.1 before upgrading Xcode.
- Qt 6.12.1 **macOS host tools** and **iOS** components, installed through Qt Online Installer.
- Qt Creator with CMake support, preferably the version supplied/recommended with the Qt installation.
- CMake 3.28 or newer for this Qt Multimedia integration. The general project minimum remains 3.21.1 on other platforms; Qt 6.12's qt_add_ios_ffmpeg_libraries() requires 3.28+.
- Tracked iOS SoX archive: `sox_lib/lib.ios/libsox.a`. It remains a legacy link dependency until the planned converter replacement. Do not remove it until the Qt Multimedia smoke test and package checks pass on a physical device.
- Apple Developer account access and local signing assets for physical-device deployment and App Store distribution. Certificates, private keys, provisioning profiles, and passwords must remain in the local Keychain/Xcode account.

Check the toolchain:

```bash
xcodebuild -version
xcode-select -p
xcrun --sdk iphoneos --show-sdk-version
cmake --version
```

Initialize Xcode once, accept its license, install requested platform components, and select the intended installation:

```bash
sudo xcode-select -s /Applications/Xcode.app/Contents/Developer
sudo xcodebuild -license
```

The minimum iOS deployment target is determined by the selected Qt iOS toolchain. Do not set `CMAKE_OSX_DEPLOYMENT_TARGET` to a project-defined fixed value: Qt configures it to the minimum supported by that Qt version. Before `project()`, root CMake uses the selected `CMAKE_OSX_SYSROOT` (`iphoneos` or `iphonesimulator`) to distinguish an Apple mobile build from macOS; `CMAKE_SYSTEM_NAME` is not available early enough because the Qt toolchain establishes it during `project()`. This prevents the macOS 11.0 default from being written into an iOS build's cache. After `project()` loads the Qt toolchain, root CMake propagates the Qt-provided deployment target through `CMAKE_XCODE_ATTRIBUTE_IPHONEOS_DEPLOYMENT_TARGET` before application and Qt-generated QML targets are created. Configuration fails explicitly if the Qt iOS toolchain does not provide a deployment target. Device compatibility therefore depends on the installed Qt version; no specific oldest iPhone model is claimed as supported without runtime validation.

## Clean checkout

```bash
git clone https://github.com/DIME-TILL-DEATH/PangaeaApps.git
cd PangaeaApps
git status --short
```

Keep build directories outside tracked source folders.

## One-time Xcode setup

Xcode supplies Apple's compiler, SDKs, Simulator, signing tools, and deployment utilities. It is required even if you normally work only in Qt Creator.

1. Open Xcode once and complete first-run setup.
2. Sign in to the Apple Developer account that owns `com.amtelectronics.pangaea`.
3. Ensure an Apple Development certificate and development provisioning are available for device testing.
4. Ensure an Apple Distribution certificate and App Store provisioning capability are available for release.
5. Connect the iPhone/iPad by USB. In Xcode's **Window > Devices and Simulators**, complete pairing/trust and enable Developer Mode on the device when prompted.

This is normally a one-time operation per Mac/account/device. Qt Creator can subsequently build, install, run, and debug the app on a configured device.

## Configure Qt Creator

1. Start Qt Creator and open the repository's top-level `CMakeLists.txt`.
2. In **Preferences > Kits**, verify that Qt Creator detected the Xcode toolchain and Qt 6.12.1 iOS Qt version. Suitable iOS kits are normally created automatically after installing Xcode and Qt for iOS.
3. In **Projects > Build & Run**, select the iOS kit for the connected device.
4. Use a dedicated build directory, for example `build/ios-device-debug`.
5. In **Build Settings > CMake**, ensure the generator is **Xcode**. The repository intentionally rejects other generators for iOS.
6. Add these CMake values in the kit's initial/current configuration or Additional CMake Options:

```text
-DCMAKE_OSX_SYSROOT=iphoneos
-DCMAKE_OSX_ARCHITECTURES=arm64
-DPANGAEA_IOS_DEVELOPMENT_TEAM=YOUR_TEAM_ID
```

The Team ID is not a secret. It is optional for compile-only work, but physical-device deployment requires valid development signing. The project enables automatic signing and applies this Team ID when `PANGAEA_IOS_DEVELOPMENT_TEAM` is set.

After changing the generator, SDK, architecture, or Qt kit, use a **new/empty build directory**. Do not reuse a build tree between device and Simulator SDKs.

## Debug build, deploy, and debug from Qt Creator

1. Select the iOS device kit and connected device as the run destination.
2. Select **Debug**.
3. Build in Qt Creator. CMake generates an Xcode project and invokes Apple's toolchain through the Xcode generator.
4. Select **Run** or **Start Debugging** in Qt Creator. Qt Creator uses Xcode tooling to install and launch the app.
5. Set C++ breakpoints and use Qt Creator's debugger/output panes. Qt Creator documents C++ debugging on iOS 17+ with Xcode 16+.
6. Verify startup, the main mobile UI, BLE permission prompts, file access, and required development workflows.

You do not need to open the Xcode project manually during the normal edit/build/run/debug cycle. If deployment or signing fails, inspect device pairing and signing state in Xcode's Devices and Accounts screens.

## Qt Multimedia FFmpeg deployment and on-device smoke test

Qt 6.12's iOS FFmpeg binaries from the Qt Online Installer must be embedded into the application bundle. The frontend calls qt_add_ios_ffmpeg_libraries(\${PROJECT_NAME}) on the application executable. This command requires CMake 3.28 or newer, embeds the FFmpeg frameworks, configures their runtime search path, and enables code signing on copy. Configuration fails if the selected Qt package does not expose the helper. The custom Info.plist also includes the camera and microphone usage-description keys required by Qt Multimedia on iOS; the converter itself does not record microphone input or use the camera.

Use a separate Debug build directory and enable the smoke-test launch argument:

```bash
"$HOME/Qt/6.12.1/ios/bin/qt-cmake" \
    -S . -B build/ios-audio-smoke -G Xcode \
    -DCMAKE_OSX_SYSROOT=iphoneos \
    -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DPANGAEA_AUDIO_CONVERTER_SMOKE_TEST=ON \
    -DPANGAEA_IOS_DEVELOPMENT_TEAM=YOUR_TEAM_ID
cmake --build build/ios-audio-smoke --config Debug --parallel
```

The option adds --audio-converter-smoke-test to the generated Xcode scheme. Deploy and run the app on a physical iPhone/iPad from Qt Creator or Xcode. The app creates a short stereo 16 kHz/16-bit WAV in its sandbox, runs the same AudioIrConverter implementation used by the application, validates mono 48 kHz/signed 24-bit output and duration, logs the actual decoded buffer format, and exits with status 0/1.

The smoke-test launch enables QT_DEBUG_PLUGINS=1; inspect the Qt Creator application output for the FFmpeg multimedia plugin being loaded. Acceptance requires:
- the FFmpeg framework(s) are present under the built .app/Frameworks directory and included in the signed app bundle;
- Xcode signs the embedded frameworks and the final app signature verifies;
- QAudioDecoder::isSupported() is true;
- the actual decoded buffer is Int32, mono, and 48 kHz;
- the log reports QT_MEDIA_BACKEND=ffmpeg and AUDIO CONVERTER SMOKE TEST PASSED;
- the app exits normally after the test.

Build the normal Release Archive as a separate check after Debug. Inspect the exported app/IPA to confirm the FFmpeg frameworks remain embedded and signed. A successful CMake configure or linker run alone is not mobile runtime acceptance. Keep SoX until the physical-device smoke test and Release bundle audit both pass.

## iOS Simulator status

The current iOS build acceptance target is a physical iPhone/iPad. Simulator support is not a requirement for the post-converter Task 1 validation; no separate SoX Simulator archive will be produced.

The current converter dependency includes a platform-specific native SoX archive. CMake selects the archive by SDK but deliberately does not inspect its existence or architecture during configuration. A Simulator Kit may still fail during linking because a device archive is not a Simulator binary. Do not work around this by linking a device binary into the Simulator target. This limitation is intentionally deferred while Task 2 replaces the legacy converter stack with an in-app Qt-based converter before final Task 1 clean-checkout acceptance. Simulator support should be reassessed against that new implementation rather than investing in another SoX build.

For Task 1, use a physical iPhone/iPad for iOS Debug acceptance. Desktop Qt kits remain useful for rapid UI iteration but do not replace device testing.

## Release build and Xcode Archive

Use a separate build directory and the same iOS device kit. In Qt Creator, select **Release**, keep the deployment target supplied by the Qt iOS kit, configure the same `iphoneos` SDK, `arm64` architecture, and Team ID, then build target `Pangaea-mobile`.

Inspect the generated project and scheme before archiving:

```bash
xcodebuild -list -project build/ios-device-release/PangaeaApp.xcodeproj
```

Then archive (adjust project/scheme names only if the generated names differ):

```bash
xcodebuild \
    -project build/ios-device-release/PangaeaApp.xcodeproj \
    -scheme Pangaea-mobile \
    -configuration Release \
    -destination 'generic/platform=iOS' \
    -archivePath "$PWD/build/ios-device-release/Pangaea-mobile.xcarchive" \
    -allowProvisioningUpdates \
    archive
```

Xcode may ask to create/update provisioning profiles for the selected team. Resolve signing/capability errors in the local Apple Developer account; never add a profile or key to Git.

Check the archive and inspect it in Organizer if needed:

```bash
test -d build/ios-device-release/Pangaea-mobile.xcarchive
open build/ios-device-release/Pangaea-mobile.xcarchive
```

Opening Organizer is an occasional release-validation step, not part of everyday Qt Creator work.

## Build warning triage

The original Debug/Release log included project-owned narrowing warnings around Qt container sizes and transfer counters, ignored file-open results, and the deprecated `Q_OS_MAC` macro. The source changes use `qsizetype` for container offsets/sizes, 64-bit transfer accounting, checked conversion at fixed-width file-format boundaries, explicit file-open handling, and `Q_OS_MACOS` for the existing macOS-only BLE path.

Raw preset/state payloads are now length-checked before decoding or copying into fixed-size structures. The serialized field widths and byte order are preserved; oversized or truncated chunks are rejected rather than silently truncated or copied past a destination buffer.

The previous log also contained `libtool: no symbols` diagnostics for generated Qt/QML/MOC objects and Xcode Run Script dependency-analysis notes. These are not C++ source warnings; they are intentionally not suppressed or modified blindly. Recheck a fresh build log after these changes, because Qt/Xcode-generated diagnostics can vary by build configuration.

## Export and verify the App Store IPA

After creating the signed Xcode Archive, export the App Store distribution IPA with the repository script. It generates a temporary ExportOptions plist, invokes `xcodebuild -exportArchive`, requires exactly one IPA in the output directory, and runs `verify_ipa.sh` automatically.

Pass the Team ID used by the local Xcode account (it is not a secret). You can set it in the environment or pass it as the third argument:

```bash
PANGAEA_IOS_DEVELOPMENT_TEAM=YOUR_TEAM_ID \
    bash deploy_ios/export_ipa.sh \
    "$PWD/build/ios-device-release/Pangaea-mobile.xcarchive" \
    "$PWD/build/ios-device-release/export"
```

Alternatively:

```bash
bash deploy_ios/export_ipa.sh \
    "$PWD/build/ios-device-release/Pangaea-mobile.xcarchive" \
    "$PWD/build/ios-device-release/export" \
    YOUR_TEAM_ID
```

The exported IPA is left in the selected export directory. The verifier checks IPA structure, bundle identifier, executable, arm64 device architecture, and code signature. It does not submit the app or guarantee App Store review acceptance. Signing certificates, private keys, provisioning profiles, and passwords remain in the local Keychain/Xcode account; no credentials are written to the repository.

## Manual App Store Connect upload

1. Sign in to [App Store Connect](https://appstoreconnect.apple.com/) using the authorized account.
2. Open the Pangaea app record and confirm the target version/build and store metadata.
3. Upload the IPA using Apple's Transporter app, or use Xcode Organizer's **Distribute App** flow for the archive.
4. Wait for App Store Connect processing and resolve any validation errors.
5. Select the processed build for the intended version and complete metadata, compliance, and review submission manually.

Uploading, publishing, and automating App Store Connect interaction are outside this build task. Do not store App Store Connect credentials or API keys in the repository.

## Acceptance record

Record in [the roadmap](ROADMAP.md) and [the engineering handoff](../HANDOFF.md):
- branch and exact `dev` base commit;
- macOS, Xcode, iOS SDK, Qt Creator, Qt iOS kit, CMake, and compiler versions;
- clean Debug/Release configure and build commands;
- Debug device model/iOS version and launch/debugging result;
- archive path and Organizer validation result;
- IPA path, verifier output, bundle identifier, architecture, and Team ID;
- whether Simulator support was added and validated or remains unavailable;
- remaining manual signing/export steps.

Owner-reported completion on 2026-12-17: CMake configuration, Debug build, local signing, physical-iPhone deployment and launch, Release compilation, Xcode Archive, and App Store IPA export have succeeded on the designated Apple Silicon Mac with Qt 6.12.1, Xcode 27.2 (27B52), and iOS SDK 27.2. The exported IPA has not yet been independently checked with `verify_ipa.sh`; that check is intentionally deferred by the owner. App Store Connect upload/processing has not been performed. A clean-checkout build from integrated `dev` is also still required. Do not treat export alone as proof that the IPA passes verification or App Store validation.
