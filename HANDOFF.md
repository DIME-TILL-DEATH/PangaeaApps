# Engineering handoff

> Owner platform and engineering constraints are recorded in `AGENTS.md` and `docs/`. This file describes the current work status and next action.

**Updated:** 2026-12-21  
**Integration branch:** `dev`  
**Active topic branch:** `fix/macos-appstore-version-signing`  
**Latest integration:** iOS clean-build/release support merged by squash PR [#6](https://github.com/DIME-TILL-DEATH/PangaeaApps/pull/6) as `cda3fdcbd1462295f0daaf098930fc717adbc1a6`.

## Current status

- Owner-confirmed product targets: macOS, Windows, Linux, Android, and iOS.
- macOS 11 is required; Qt 6.7.3 compatibility is preferred where small localized code differences suffice.
- Qt 6.12.1 is the current baseline on platforms other than macOS; mobile Qt versions may be raised to meet store requirements.
- Android distribution is ARM-only through Google Play, targeting `armeabi-v7a` and `arm64-v8a`.
- Backend regression testing is required across all target platforms. The inspected baseline still has root backend-test integration commented out.
- The `Connections thread` exists but is currently unused.
- The Mock worker thread must exist only while a Mock device is connected and must remain independent of the backend command-processing loop.
- macOS release signing/notarization and desktop packaging are configured to follow the current EgoApp process; see [macOS build and release](docs/macOS_BUILD.md).
- Current macOS metadata requirement: full `CFBundleVersion` is `1.1.2613`; `CFBundleShortVersionString` must be derived as `1.2613` from `MY_PRODUCT_NUMBER` and `MY_BUILD_NUMBER`. Mobile versioning remains independent. The branch `fix/macos-appstore-version-signing` changes this property and adds a build-time verifier for the source app bundle and both staged distribution variants. The App Store signing path now signs nested code explicitly from the inside out, applies separate entitlements to `IrConverter` and the main app, and uses `--deep` only for verification, following Apple's current macOS signing guidance. The existing Developer ID/Notarization flow remains separate and unchanged. The supplied owner build log exposed an App Store signing failure in the nested QtQuickControls2 framework; the signing script and version have been corrected in the latest commit, and the updated branch still requires a Release build/package validation on the designated Mac.
- Desktop application version: `1.1.2613`. Android remains at `1.2.15`; iOS App Store metadata is configured independently as `CFBundleVersion=1.2.14` and `CFBundleShortVersionString=2.14`. The Qt 6.7.3 `.icns` workaround from EgoApp explicitly copies `pangaea.icns` into `Contents/Resources` for Debug and Release; the owner confirms the icon is present in the final package.
- macOS Task 1 acceptance is complete on the designated Apple Silicon Mac. The Release pipeline includes Qt deployment, universal/minimum-OS checks, App Store signing/package, and Developer ID + Hardened Runtime Standalone signing/package. IrConverter follows EgoApp’s WavConverter pattern as a plain executable in `Contents/MacOS`, sharing the main app’s Qt deployment. The Standalone notarization/stapling procedure is documented in [the guide](deploy_mac/Standalone/manual_notarization.md).
- Owner-reported macOS validation (2026-12-16): Debug build and launch, Release build, universal architecture and macOS 11 checks, both signed package types, signing verification, notarization (`Accepted`), stapling, package/Gatekeeper checks, installation, runtime verification, and final icon presence all passed. See [macOS build and release](docs/macOS_BUILD.md).
- Qt 6.7.3 CP100FX Mock startup compatibility fix is functionally validated by the owner: CP100FX, CP100FX-S, CP16 Legacy, CP16 Modern, and LA3 interfaces/modules work. The original `MouseArea.focusPolicy` error and cascading type-load failures are absent from the supplied log. See [Qt/QML compatibility](docs/QML_QT_COMPATIBILITY.md).
- Separate residual runtime log issues are explicitly deferred until the currently agreed tasks are completed: `ParameterDial.qml` reports `ReferenceError: module is not defined`; Qt Quick Layouts reports recursive rearrangement; CP16 Legacy reports out-of-range pen width; CP16 Modern reports missing-font/fallback messages; macOS text-services messages also remain. These are not included in the Qt 6.7.3 import fix and require separate investigation.
- Remaining Task 1 platform acceptance: Linux, Android, and iOS. macOS and Windows acceptance are owner-confirmed on their feature branches; the Windows output-layout follow-up needs a focused Release/installer recheck. Each platform still requires the documented clean-checkout validation from integrated `dev` after squash merge.
- Windows Task 1.2 clean Debug/Release builds and installer acceptance have been owner-confirmed successful on the designated Windows 10 version 1809 PC with Qt 6.12.1. The follow-up output-layout change stages application files under the selected build directory's `bin/release`, writes the installer to `deploy_windows/artifacts`, and embeds the tracked `deploy_windows/resources/vc_redist.x64.exe` directly without copying it into the disposable staging area. The new path layout still requires one owner-side Release/installer recheck. No Windows signing is required.
- Android Task 1.4: Debug uses the selected Qt Android Kit ABI; Release packages `armeabi-v7a` and `arm64-v8a`. ABI-specific OpenMP/SoX checks and linking are in place; Android OpenSSL is pinned to `b71f1470962019bd89534a2919f5925f93bc5779`; Gradle/AGP are 9.5.1/9.2.1. Added `docs/ANDROID_BUILD.md` and `deploy_android/verify_aab.sh`. The owner reports successful Debug and Release builds from Qt Creator on Windows and has inspected the generated AAB, confirming native libraries for both required ABIs. AAB signature verification and clean-checkout Debug/Release validation on the designated Ubuntu 24.04 host remain open. Honor Magic 8 Pro UI layout and touch coordinates are incorrect; edge-to-edge/insets investigation remains open.

## Completed: Qt 6.7.3 desktop QML compatibility

A CP100FX Mock-device startup failure was traced to `MouseArea.focusPolicy` being used in `ModulesFX/BaseModule.qml` while that file imported `QtQuick 2.15`. `Item.focusPolicy` was introduced in Qt 6.7, but the versioned QtQuick 2.15 import does not expose it. The import is now versionless and the focus policy is retained. Related MouseArea focus-policy uses were reviewed; Qt Quick Controls `Dial` and ComboBox focus-policy uses are separate valid cases.

A source-level search was also made for selected Qt APIs introduced after 6.7; no hits were found for `delegateModelAccess`, `safeAreaMargins`, `popupType`, `mutabilityGroup`, `font.variableAxes`, `Accessible.announce`, `accessibleIdentifier`, or `focusReason`. This is a targeted static check, not a complete qmllint or type-metadata validation.

Owner runtime verification confirms the original CP100FX Mock failure is resolved and all five tested device families listed above work. The change is ready for squash merge into `dev`. The coding agent did not run a Qt build or `qmllint`; repeat runtime verification from a clean checkout of integrated `dev` after merge.

## Integrated into dev: Task 1.5 — iOS build, device launch, and App Store export

The `feature/ios-clean-build` work was squash-merged through PR [#6](https://github.com/DIME-TILL-DEATH/PangaeaApps/pull/6). Integrated `dev` commit: `cda3fdcbd1462295f0daaf098930fc717adbc1a6`. The change contains the iOS CMake configuration, custom Info.plist, IPA verification and one-command App Store release tooling, and Qt Creator/Xcode build guide.

Owner-reported validation on the designated Apple Silicon Mac (2026-12-17): with Qt 6.12.1, Xcode 27.2 (build 27B52), and iOS SDK 27.2, CMake configuration succeeds; Debug builds, signs through the local Keychain, deploys to a physical iPhone, and launches successfully; Release compilation succeeds in Qt Creator; a signed Xcode Archive is created and the App Store IPA is exported. These results validate the deployment-target propagation fix and the current feature-branch release flow. The previously exported IPA has not been independently verified. The integrated automatic Release post-build hook described below has not yet been run on the owner's Mac; local Bash syntax, Debug no-op behavior, archive recursion-guard behavior, and propagation of a simulated packaging failure into a CMake build error have been checked. Actual Xcode archive/export and IPA verification still require owner-side execution. App Store Connect upload/processing has not been performed. A clean-checkout build from integrated `dev` has not yet been performed.

Qt Creator is the intended daily IDE for editing, configuring, building, deploying, and debugging. Xcode remains mandatory as the Apple toolchain and is needed for one-time account/device setup and release archive/export operations. The current legacy converter stack still links a platform-specific SoX archive, but iOS CMake configuration no longer inspects its existence or architecture. iOS Task 1 acceptance targets a physical device; Simulator support is deferred, and no separate SoX Simulator archive will be prepared. After all five platform build tasks are complete, Task 2 in the roadmap replaces SoX and the standalone converter components with an in-app Qt-based converter. The iOS deployment target is inherited from the selected Qt iOS toolchain rather than pinned by the project. Root CMake distinguishes iOS before `project()` using the selected `CMAKE_OSX_SYSROOT`, then propagates the Qt-provided deployment target to generated Xcode targets after the toolchain initializes.

The first owner log after enabling the hook showed that the pipeline failed before `xcodebuild archive` because the script only looked for the project-specific `PANGAEA_IOS_DEVELOPMENT_TEAM` cache entry. The Qt Creator kit already supplies `CMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM`; the release pipeline now reuses that standard Xcode attribute directly, including as a fallback when reading `CMakeCache.txt`. No second Team ID entry is required.

The iOS application target's CMake `POST_BUILD` hook makes the normal Qt Creator **Release > Build** operation produce the distribution artifact automatically. It checks the actual Xcode configuration (Debug is unaffected), runs the archive/export/IPA verification pipeline, and fails the Release build if any stage fails. The archive uses a temporary DerivedData root outside the Qt Creator build tree and overrides only `CONFIGURATION_BUILD_DIR` and `CONFIGURATION_TEMP_DIR`; `SYMROOT` and `OBJROOT` remain under Xcode's control because recent Xcode archive actions require their standard DerivedData layout for `ArchiveIntermediates/.../BuildProductsPath`. An environment guard prevents recursive hook execution. The owner reproduced the previous missing-`BuildProductsPath` error after the app had linked, been signed, and validated. The log shows the app product is now isolated under temporary DerivedData, so the former outer-product symlink collision is no longer visible. The explicit `SYMROOT`/`OBJROOT` overrides were the suspected cause of the remaining archive-finalization failure and have now been removed. Owner-side Release validation is still required. `deploy_ios/release_ipa.sh` is the implementation called by the hook; `deploy_ios/verify_ipa.sh` remains an independent diagnostic. Team ID is reused from Qt Creator's standard `CMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM` CMake setting; the legacy `PANGAEA_IOS_DEVELOPMENT_TEAM` override remains supported. Signing assets stay in Keychain/Xcode.

The warning-cleanup pass also addresses the project-owned Release diagnostics from the supplied log. Container indexing now uses `qsizetype`, transfer counters remain 64-bit end-to-end, and fixed-width serialized fields are range-checked before conversion. Preset/state hex payloads and Mock preset-file reads are length-validated before `memcpy`; decoded HEX length is checked at the Mock CP16 Modern call site, and the fixed 32-byte UTF-8 preset-name field is bounded by bytes before copying. No serialized structure layout or byte order was intentionally changed. The first owner-side Release rebuild exposed a declaration/definition mismatch for `PresetLegacy::writePresetChunk`; the header declaration has been corrected in the follow-up commit. Rebuild Debug/Release again before treating this pass as compile-validated. Raw binary-format compatibility and device/preset regression checks remain pending.

See [iOS build and release](docs/IOS_BUILD.md). Next action: repeat clean-checkout Debug/Release validation from integrated `dev`. The consolidated release script automates archive, export, and local IPA verification; App Store Connect upload/processing remains manual.

## Previous priority: Task 1.3 — Linux clean-checkout builds

Owner-reported Linux validation on Ubuntu 24.04 with Qt 6.12.1: Debug and Release builds both complete successfully. Release CQtDeployer deployment completes, and both existing package outputs are generated in the expected `deploy_linux/artifacts/` directory. Disposable deployment and Debian staging remain under the build directory. After the latest CMake changes, the earlier QTP0001/QTP0004 and missing `Qt6::Bluetooth` / `Qt6::SerialPort` configure warnings are no longer reported; only QML type-metadata (`.qmltypes`) warnings remain. These warnings have not yet been diagnosed and should be tracked separately from the successful build/deployment result.

Linux acceptance is not yet complete: Debug application launch/usability, archive contents and extraction/launch, Debian metadata and installation, desktop-entry launch, and IR Converter runtime behavior still need owner verification. The successful Release build confirms package generation, not package installation or runtime correctness. See [Linux build and release](docs/LINUX_BUILD.md).

## Current priority: Task 1 — clean-checkout builds on all five platforms

See [docs/ROADMAP.md](docs/ROADMAP.md) for the complete task breakdown and acceptance criteria.

The agreed workflow is to work on each platform in its own short-lived branch created from `dev`. After the platform passes its Debug and Release acceptance checks, merge it into `dev` and repeat the validation from a fresh checkout of the integrated `dev`. The overall task is complete only when this is true for all five platforms.

| Platform | Build environment | Qt | Required Release result |
|---|---|---:|---|
| macOS | Apple Silicon Mac | 6.7.3 | Universal arm64 + x86_64 app and bundled dynamic libraries; inspect every Mach-O; Developer ID, Hardened Runtime, notarization, stapling, and EgoApp-equivalent packages |
| Windows | Windows 10 1809 PC | 6.12.1 | x64 EgoApp-equivalent deployment and Inno Setup installer; tracked VC++ redistributable in `deploy_windows/resources`; no signing |
| Linux | Ubuntu 24.04 PC | 6.12.1 | EgoApp-equivalent dependency preparation and all current package formats; no signing |
| Android | Ubuntu 24.04 PC | 6.12.1 | One signed AAB containing armeabi-v7a and arm64-v8a; no separate APKs |
| iOS | Same Apple Silicon Mac with Xcode | 6.12.1 | Signed Xcode Archive, exported distribution package, and Markdown App Store Connect upload instructions |

Debug means compile, launch, and verify that the application is usable for debugging. Release means compile, complete required signing, produce the agreed package/archive, and verify the resulting artifact. Debug signing and distribution packaging are not required.

### Scope boundaries

- CI implementation is not part of this task.
- Automated upload/publication to Google Play or App Store Connect is not part of this task.
- Android's agreed endpoint is the verified signed AAB, ready for the existing manual release process.
- iOS's agreed endpoint is the verified signed archive/export and a Markdown guide for the manual App Store Connect upload.
- Signing credentials, certificates' private keys, provisioning secrets, and tokens must remain local and must never be committed.

## Other known refactoring work

1. Inspect and improve the Mock worker connect/disconnect/shutdown lifecycle while preserving independent execution.
2. Restore backend test integration and establish a practical cross-platform backend test matrix.
3. Review whether the unused `Connections thread` should be removed or assigned a justified responsibility.

Unresolved owner decisions and investigations remain tracked in [OPEN_QUESTIONS.md](docs/OPEN_QUESTIONS.md).
