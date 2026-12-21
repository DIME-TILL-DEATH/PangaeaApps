# iOS development, build, and App Store export

Qt Creator is the primary IDE for editing, configuring, building, deploying, and debugging Pangaea on iOS. Xcode remains a mandatory Apple toolchain and is used by Qt Creator underneath. Its GUI is needed for one-time account/device setup and may be needed for occasional signing or archive inspection.

A successful build is not proof that the app launches on a device or that an exported IPA is correctly signed. Record actual checks in [the roadmap](ROADMAP.md).

## Prerequisites

- Apple Silicon Mac.
- Xcode with the iOS platform and Command Line Tools installed. Check compatibility with Qt 6.12.1 before upgrading Xcode.
- Qt 6.12.1 **macOS host tools** and **iOS** components, installed through Qt Online Installer.
- Qt Creator with CMake support, preferably the version supplied/recommended with the Qt installation.
- CMake 3.21.1 or newer.
- Tracked iOS SoX archive: `sox_lib/lib.ios/libsox.a`. It remains a legacy link dependency until the planned converter replacement.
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

The minimum iOS deployment target is determined by the selected Qt iOS toolchain. The iOS Info.plist deliberately does not define the macOS-only `LSMinimumSystemVersion` key; Qt/Xcode supply the iOS `MinimumOSVersion` metadata from the toolchain deployment target. Do not set `CMAKE_OSX_DEPLOYMENT_TARGET` to a project-defined fixed value: Qt configures it to the minimum supported by that Qt version. Before `project()`, root CMake uses the selected `CMAKE_OSX_SYSROOT` (`iphoneos` or `iphonesimulator`) to distinguish an Apple mobile build from macOS; `CMAKE_SYSTEM_NAME` is not available early enough because the Qt toolchain establishes it during `project()`. This prevents the macOS 11.0 default from being written into an iOS build's cache. After `project()` loads the Qt toolchain, root CMake propagates the Qt-provided deployment target through `CMAKE_XCODE_ATTRIBUTE_IPHONEOS_DEPLOYMENT_TARGET` before application and Qt-generated QML targets are created. Configuration fails explicitly if the Qt iOS toolchain does not provide a deployment target. Device compatibility therefore depends on the installed Qt version; no specific oldest iPhone model is claimed as supported without runtime validation.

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
-DCMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM:STRING=YOUR_TEAM_ID
```

The Team ID is not a secret. It is optional for compile-only work, but physical-device deployment requires valid development signing. Use CMake's standard `CMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM` setting; Qt Creator's existing Xcode signing value is reused by both the app target and the automatic IPA pipeline. The older project-specific `PANGAEA_IOS_DEVELOPMENT_TEAM` setting remains supported as an optional override, but must not be configured separately when the standard Xcode attribute is already set.

After changing the generator, SDK, architecture, or Qt kit, use a **new/empty build directory**. Do not reuse a build tree between device and Simulator SDKs.

## Debug build, deploy, and debug from Qt Creator

1. Select the iOS device kit and connected device as the run destination.
2. Select **Debug**.
3. Build in Qt Creator. CMake generates an Xcode project and invokes Apple's toolchain through the Xcode generator.
4. Select **Run** or **Start Debugging** in Qt Creator. Qt Creator uses Xcode tooling to install and launch the app.
5. Set C++ breakpoints and use Qt Creator's debugger/output panes. Qt Creator documents C++ debugging on iOS 17+ with Xcode 16+.
6. Verify startup, the main mobile UI, BLE permission prompts, file access, and required development workflows.

You do not need to open the Xcode project manually during the normal edit/build/run/debug cycle. If deployment or signing fails, inspect device pairing and signing state in Xcode's Devices and Accounts screens.

## iOS Simulator status

The current iOS build acceptance target is a physical iPhone/iPad. Simulator support is not a requirement for Task 1 and no separate SoX Simulator archive will be produced for the legacy converter stack.

The current converter dependency includes a platform-specific native SoX archive. CMake selects the archive by SDK but deliberately does not inspect its existence or architecture during configuration. A Simulator Kit may still fail during linking because a device archive is not a Simulator binary. Do not work around this by linking a device binary into the Simulator target. This limitation is intentionally deferred: after the clean-checkout builds for all five platforms are complete, the roadmap schedules replacement of the legacy converter stack with an in-app Qt-based converter. Simulator support should be reassessed against that new implementation rather than investing in another SoX build.

For Task 1, use a physical iPhone/iPad for iOS Debug acceptance. Desktop Qt kits remain useful for rapid UI iteration but do not replace device testing.

## Release build and App Store IPA

Release is the distributable build configuration. Build it normally from Qt Creator; no separate packaging target or manual archive/export command is required.

1. Configure the iOS kit as described above: Xcode generator, `iphoneos`, `arm64`, and `PANGAEA_IOS_DEVELOPMENT_TEAM`.
2. In Qt Creator, select the iOS device kit and **Release** configuration.
3. Run **Build** for the application target.

The iOS application target has a CMake `POST_BUILD` step that runs only for the actual Xcode `Release` configuration. It automatically:
- creates a signed `.xcarchive` with `xcodebuild archive`;
- exports the App Store IPA using automatic signing;
- verifies the IPA structure, bundle identifier, arm64 device architecture, Apple Team ID, and code signature;
- writes the verified `.ipa` to `deploy_ios/artifacts/` and prints its exact path.

The hook is deliberately attached to the application build itself: Debug remains a normal compile/deploy/debug workflow, while a successful Release build means the distribution IPA has also been created and verified. If archive, export, or verification fails, the post-build step reports the failing stage and causes the Release build to fail. Xcode's detailed diagnostics are preserved in the Qt Creator build output.

The CMake hook uses the generated Xcode configuration (`$<CONFIG>`), not `CMAKE_BUILD_TYPE`, because Xcode is a multi-configuration generator. The archive command uses a temporary DerivedData root outside the Qt Creator build tree and overrides only `CONFIGURATION_BUILD_DIR` and `CONFIGURATION_TEMP_DIR` to isolate the nested app products. It deliberately leaves `SYMROOT` and `OBJROOT` under Xcode's control: recent Xcode archive actions expect their standard DerivedData layout for `ArchiveIntermediates/.../BuildProductsPath`, and redirecting those roots can make that path unavailable. An environment guard prevents the nested Xcode build from overwriting the outer `Release-iphoneos` product or recursively launching another archive/export operation.

The Team ID is taken from `CMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM` (the standard Xcode attribute configured by Qt Creator). For compatibility, `PANGAEA_IOS_DEVELOPMENT_TEAM` is also accepted and takes precedence when explicitly set. The release script reads either value from the build directory's `CMakeCache.txt`; certificates, private keys, and provisioning profiles remain in the local Keychain/Xcode account. The archive is kept in the build directory as `Pangaea-mobile.xcarchive`; intermediate archive build products are isolated in a temporary directory under the macOS temporary directory. The final IPA is written to `deploy_ios/artifacts/`, ready for Transporter. This generated output directory is ignored by Git. The iOS bundle version is configured independently from Android: `CFBundleVersion=1.2.14` and `CFBundleShortVersionString=2.14`. Android retains its existing `1.2.15` version.

`deploy_ios/release_ipa.sh` is the implementation invoked by the CMake Release hook. `deploy_ios/verify_ipa.sh` remains available as an independent diagnostic. App Store Connect upload, processing, metadata, compliance answers, and submission remain separate store operations; the generated IPA can be uploaded with Transporter.

## Build warning triage

The original Debug/Release log included project-owned narrowing warnings around Qt container sizes and transfer counters, ignored file-open results, and the deprecated `Q_OS_MAC` macro. The source changes use `qsizetype` for container offsets/sizes, 64-bit transfer accounting, checked conversion at fixed-width file-format boundaries, explicit file-open handling, and `Q_OS_MACOS` for the existing macOS-only BLE path.

Raw preset/state payloads are now length-checked before decoding or copying into fixed-size structures. The serialized field widths and byte order are preserved; oversized or truncated chunks are rejected rather than silently truncated or copied past a destination buffer.

The previous log also contained `libtool: no symbols` diagnostics for generated Qt/QML/MOC objects and Xcode Run Script dependency-analysis notes. These are not C++ source warnings; they are intentionally not suppressed or modified blindly. Recheck a fresh build log after these changes, because Qt/Xcode-generated diagnostics can vary by build configuration.

## App Store Connect upload

1. Sign in to [App Store Connect](https://appstoreconnect.apple.com/) using the authorized account.
2. Open the Pangaea app record and confirm the target version/build and store metadata.
3. Upload the IPA using Apple's Transporter app, or use Xcode Organizer's **Distribute App** flow for the archive.
4. Wait for App Store Connect processing and resolve any validation errors.
5. Select the processed build for the intended version and complete metadata, compliance, and review submission manually.

Uploading, store processing, metadata, compliance answers, and submission remain manual. Do not store App Store Connect credentials or API keys in the repository.

## Acceptance record

Record in [the roadmap](ROADMAP.md) and [the engineering handoff](../HANDOFF.md):
- branch and exact `dev` base commit;
- macOS, Xcode, iOS SDK, Qt Creator, Qt iOS kit, CMake, and compiler versions;
- clean Debug/Release configure and build commands;
- Debug device model/iOS version and launch/debugging result;
- archive path and Xcode archive result;
- IPA path, automatic verifier output, bundle identifier, architecture, and Team ID;
- whether Simulator support was added and validated or remains unavailable;
- remaining manual signing/export steps.

Owner-reported completion on 2026-12-17: CMake configuration, Debug build, local signing, physical-iPhone deployment and launch, Release compilation, Xcode Archive, and App Store IPA export have succeeded on the designated Apple Silicon Mac with Qt 6.12.1, Xcode 27.2 (27B52), and iOS SDK 27.2. The previous owner-reported IPA export predates the consolidated release script; independent verification with `verify_ipa.sh` remains pending. App Store Connect upload/processing has not been performed. A clean-checkout build from integrated `dev` is also still required. The consolidated `release_ipa.sh` pipeline has not yet been run on the designated Mac; its shell syntax was checked, but the archive/export and IPA verifier still require owner-side execution. Do not treat export alone as proof that the IPA passes verification or App Store validation.
