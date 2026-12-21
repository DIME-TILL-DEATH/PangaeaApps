# Engineering handoff

> Owner platform and engineering constraints are recorded in `AGENTS.md` and `docs/`. This file describes the current work status and next action.

**Updated:** 2026-12-21  
**Integration branch:** `dev`  
**Active topic branch:** `refactor/in-app-audio-converter`  
**Latest integration:** iOS clean-build/release support merged by squash PR [#6](https://github.com/DIME-TILL-DEATH/PangaeaApps/pull/6) as `cda3fdcbd1462295f0daaf098930fc717adbc1a6`.

## Current status

- Audio converter focused CI: the initial run [#50266955155](https://github.com/DIME-TILL-DEATH/PangaeaApps/actions/runs/50266955155) exposed a `qBound<qint64>` compile ambiguity, fixed in commit `3da00ed`. Follow-up run [#50268795535](https://github.com/DIME-TILL-DEATH/PangaeaApps/actions/runs/50268795535) passed on Ubuntu 22.04 / Qt 6.12.1, Windows Server 2022 / Qt 6.12.1, and macOS 15 Intel / Qt 6.7.3. The focused tests cover stereo PCM WAV conversion to mono 48 kHz signed 24-bit WAV and rejection of non-WAV input only; this is not mobile validation or a full-app build.

- Owner-confirmed product targets: macOS, Windows, Linux, Android, and iOS.
- macOS 11 is required; Qt 6.7.3 compatibility is preferred where small localized code differences suffice.
- Qt 6.12.1 is the current baseline on platforms other than macOS; mobile Qt versions may be raised to meet store requirements.
- Android distribution is ARM-only through Google Play, targeting `armeabi-v7a` and `arm64-v8a`.
- Backend regression testing is required across all target platforms. The inspected baseline still has root backend-test integration commented out.
- The `Connections thread` exists but is currently unused.
- The Mock worker thread must exist only while a Mock device is connected and must remain independent of the backend command-processing loop.
- macOS release signing/notarization and desktop packaging are configured to follow the current EgoApp process; see [macOS build and release](docs/macOS_BUILD.md).
- Desktop application version: `1.1.2612` (mobile version unchanged). The Qt 6.7.3 `.icns` workaround from EgoApp explicitly copies `pangaea.icns` into `Contents/Resources` for Debug and Release; the owner confirms the icon is present in the final package.
- macOS Task 1 acceptance is complete on the designated Apple Silicon Mac. The Release pipeline includes Qt deployment, universal/minimum-OS checks, App Store signing/package, and Developer ID + Hardened Runtime Standalone signing/package. IrConverter follows EgoApp’s WavConverter pattern as a plain executable in `Contents/MacOS`, sharing the main app’s Qt deployment. The Standalone notarization/stapling procedure is documented in [the guide](deploy_mac/Standalone/manual_notarization.md).
- Owner-reported macOS validation (2026-12-16): Debug build and launch, Release build, universal architecture and macOS 11 checks, both signed package types, signing verification, notarization (`Accepted`), stapling, package/Gatekeeper checks, installation, runtime verification, and final icon presence all passed. See [macOS build and release](docs/macOS_BUILD.md).
- Qt 6.7.3 CP100FX Mock startup compatibility fix is functionally validated by the owner: CP100FX, CP100FX-S, CP16 Legacy, CP16 Modern, and LA3 interfaces/modules work. The original `MouseArea.focusPolicy` error and cascading type-load failures are absent from the supplied log. See [Qt/QML compatibility](docs/QML_QT_COMPATIBILITY.md).
- Separate residual runtime log issues are explicitly deferred until the currently agreed tasks are completed: `ParameterDial.qml` reports `ReferenceError: module is not defined`; Qt Quick Layouts reports recursive rearrangement; CP16 Legacy reports out-of-range pen width; CP16 Modern reports missing-font/fallback messages; macOS text-services messages also remain. These are not included in the Qt 6.7.3 import fix and require separate investigation.
- Task 1 platform acceptance is intentionally paused. Historical owner-reported platform results remain useful evidence, but final clean-checkout validation across all five platforms will be repeated only after Task 2 removes the legacy converter projects and SoX dependency.
- Windows Task 1.2 clean Debug/Release builds and installer acceptance have been owner-confirmed successful on the designated Windows 10 version 1809 PC with Qt 6.12.1. The follow-up output-layout change stages application files under the selected build directory's `bin/release`, writes the installer to `deploy_windows/artifacts`, and embeds the tracked `deploy_windows/resources/vc_redist.x64.exe` directly without copying it into the disposable staging area. The new path layout still requires one owner-side Release/installer recheck. No Windows signing is required.
- Android Task 1.4: Debug uses the selected Qt Android Kit ABI; Release packages `armeabi-v7a` and `arm64-v8a`. ABI-specific OpenMP/SoX checks and linking are in place; Android OpenSSL is pinned to `b71f1470962019bd89534a2919f5925f93bc5779`; Gradle/AGP are 9.5.1/9.2.1. Added `docs/ANDROID_BUILD.md` and `deploy_android/verify_aab.sh`. The owner reports successful Debug and Release builds from Qt Creator on Windows and has inspected the generated AAB, confirming native libraries for both required ABIs. AAB signature verification and clean-checkout Debug/Release validation on the designated Ubuntu 24.04 host remain open. Honor Magic 8 Pro UI layout and touch coordinates are incorrect; edge-to-edge/insets investigation remains open.

## Completed: Qt 6.7.3 desktop QML compatibility

A CP100FX Mock-device startup failure was traced to `MouseArea.focusPolicy` being used in `ModulesFX/BaseModule.qml` while that file imported `QtQuick 2.15`. `Item.focusPolicy` was introduced in Qt 6.7, but the versioned QtQuick 2.15 import does not expose it. The import is now versionless and the focus policy is retained. Related MouseArea focus-policy uses were reviewed; Qt Quick Controls `Dial` and ComboBox focus-policy uses are separate valid cases.

A source-level search was also made for selected Qt APIs introduced after 6.7; no hits were found for `delegateModelAccess`, `safeAreaMargins`, `popupType`, `mutabilityGroup`, `font.variableAxes`, `Accessible.announce`, `accessibleIdentifier`, or `focusReason`. This is a targeted static check, not a complete qmllint or type-metadata validation.

Owner runtime verification confirms the original CP100FX Mock failure is resolved and all five tested device families listed above work. The change is ready for squash merge into `dev`. The coding agent did not run a Qt build or `qmllint`; repeat runtime verification from a clean checkout of integrated `dev` after merge.

## Integrated into dev: Task 1.5 — iOS build, device launch, and App Store export

The `feature/ios-clean-build` work was squash-merged through PR [#6](https://github.com/DIME-TILL-DEATH/PangaeaApps/pull/6). Integrated `dev` commit: `cda3fdcbd1462295f0daaf098930fc717adbc1a6`. The change contains the iOS CMake configuration, custom Info.plist, IPA verification/export scripts, and Qt Creator/Xcode build guide.

Owner-reported validation on the designated Apple Silicon Mac (2026-12-17): with Qt 6.12.1, Xcode 27.2 (build 27B52), and iOS SDK 27.2, CMake configuration succeeds; Debug builds, signs through the local Keychain, deploys to a physical iPhone, and launches successfully; Release compilation succeeds in Qt Creator; a signed Xcode Archive is created and the App Store IPA is exported. These results validate the deployment-target propagation fix and the current feature-branch release flow. Independent IPA verification with `deploy_ios/verify_ipa.sh` is intentionally deferred by the owner; App Store Connect upload/processing has not been performed. A clean-checkout build from integrated `dev` has not yet been performed.

Qt Creator is the intended daily IDE for editing, configuring, building, deploying, and debugging. Xcode remains mandatory as the Apple toolchain and is needed for one-time account/device setup and release archive/export operations. The current legacy converter stack still links a platform-specific SoX archive, but iOS CMake configuration no longer inspects its existence or architecture. iOS Task 1 acceptance targets a physical device; Simulator support is deferred, and no separate SoX Simulator archive will be prepared. After all five platform build tasks are complete, Task 2 in the roadmap replaces SoX and the standalone converter components with an in-app Qt-based converter. The iOS deployment target is inherited from the selected Qt iOS toolchain rather than pinned by the project. Root CMake distinguishes iOS before `project()` using the selected `CMAKE_OSX_SYSROOT`, then propagates the Qt-provided deployment target to generated Xcode targets after the toolchain initializes.

The Release handoff is an Xcode Archive followed by `deploy_ios/export_ipa.sh`, which exports and verifies exactly one App Store IPA using a temporary ExportOptions plist. The separate `deploy_ios/verify_ipa.sh` remains available for checking an existing IPA. Team ID is supplied locally; signing assets stay in Keychain/Xcode.

The warning-cleanup pass also addresses the project-owned Release diagnostics from the supplied log. Container indexing now uses `qsizetype`, transfer counters remain 64-bit end-to-end, and fixed-width serialized fields are range-checked before conversion. Preset/state hex payloads and Mock preset-file reads are length-validated before `memcpy`; decoded HEX length is checked at the Mock CP16 Modern call site, and the fixed 32-byte UTF-8 preset-name field is bounded by bytes before copying. No serialized structure layout or byte order was intentionally changed. The first owner-side Release rebuild exposed a declaration/definition mismatch for `PresetLegacy::writePresetChunk`; the header declaration has been corrected in the follow-up commit. Rebuild Debug/Release again before treating this pass as compile-validated. Raw binary-format compatibility and device/preset regression checks remain pending.

See [iOS build and release](docs/IOS_BUILD.md). Next action: repeat clean-checkout Debug/Release validation from integrated `dev`. The owner will independently verify the exported IPA later; App Store Connect upload remains a manual step.

## Previous priority: Task 1.3 — Linux clean-checkout builds

Owner-reported Linux validation on Ubuntu 24.04 with Qt 6.12.1: Debug and Release builds both complete successfully. Release CQtDeployer deployment completes, and both existing package outputs are generated in the expected `deploy_linux/artifacts/` directory. Disposable deployment and Debian staging remain under the build directory. After the latest CMake changes, the earlier QTP0001/QTP0004 and missing `Qt6::Bluetooth` / `Qt6::SerialPort` configure warnings are no longer reported; only QML type-metadata (`.qmltypes`) warnings remain. These warnings have not yet been diagnosed and should be tracked separately from the successful build/deployment result.

Linux acceptance is not yet complete: Debug application launch/usability, archive contents and extraction/launch, Debian metadata and installation, desktop-entry launch, and IR Converter runtime behavior still need owner verification. The successful Release build confirms package generation, not package installation or runtime correctness. See [Linux build and release](docs/LINUX_BUILD.md).

## Current priority: Task 2 — replace the legacy converter stack

The agreed sequence is Task 2 first (in-app Qt converter, removal of SoX and obsolete converter targets/deployment), then Task 1 (fresh clean-checkout Debug/Release validation on all five platforms). The earlier platform results are historical and are not final acceptance evidence for the post-removal build graph. See [docs/ROADMAP.md](docs/ROADMAP.md) for the detailed checklist and source inventory.

Once Task 2 is merged, work on each platform in its own short-lived branch created from `dev`. After Debug and Release acceptance, merge into `dev` and repeat validation from a fresh integrated checkout. The overall Task 1 is complete only when this is true for all five platforms.

| Platform | Build environment | Qt | Required Release result |
|---|---|---:|---|
| macOS | Apple Silicon Mac | 6.7.3 | Universal arm64 + x86_64 app and bundled dynamic libraries; inspect every Mach-O; Developer ID, Hardened Runtime, notarization, stapling, and EgoApp-equivalent packages |
| Windows | Windows 10 1809 PC | 6.12.1 | x64 EgoApp-equivalent deployment and Inno Setup installer; tracked VC++ redistributable in `deploy_windows/resources`; no signing |
| Linux | Ubuntu 24.04 PC | 6.12.1 | EgoApp-equivalent dependency preparation and all current package formats; no signing |
| Android | Ubuntu 24.04 PC | 6.12.1 | One signed AAB containing armeabi-v7a and arm64-v8a; no separate APKs |
| iOS | Same Apple Silicon Mac with Xcode | 6.12.1 | Signed Xcode Archive, exported distribution package, and Markdown App Store Connect upload instructions |

Debug means compile, launch, and verify that the application is usable for debugging. Release means compile, complete required signing, produce the agreed package/archive, and verify the resulting artifact. Debug signing and distribution packaging are not required.

### Scope boundaries

- Focused desktop CI for the converter test target is included in Task 2. It does not replace Android/iOS runtime validation or the later five-platform clean-checkout acceptance.
- Automated upload/publication to Google Play or App Store Connect is not part of this task.
- Android's agreed endpoint is the verified signed AAB, ready for the existing manual release process.
- iOS's agreed endpoint is the verified signed archive/export and a Markdown guide for the manual App Store Connect upload.
- Signing credentials, certificates' private keys, provisioning secrets, and tokens must remain local and must never be committed.

## Initial legacy converter inventory (2026-12-17)

Source review on integrated `dev` confirms two separate user flows: (1) the desktop-only standalone `IrConverter` batch UI launched from the desktop start layout and main menu, and (2) automatic WAV-to-IR conversion used by `IRWorker::convertWav()` before device upload on desktop and mobile. Both currently depend on `WavConverterLib`/`Resampler` and SoX; replacing only the standalone UI would therefore leave SoX in mobile and backend builds.

The current `Resampler` default is mono/48 kHz/signed 24-bit with a 30,000-byte output cap. SoX performs rate/channel conversion; the code then writes a PCM WAV header and truncates sample data. The batch UI's visible controls include multi-file WAV selection, destination, prefix/suffix, progress/final counts; additional format controls are currently hidden by `lightVer: true`, though persisted and passed to the core. The legacy implementation has correctness risks requiring explicit regression coverage: static SoX file pointers, input-derived/fixed temporary filenames, weak propagation of SoX/output errors, `IRWorker::convertWav()` ignoring copy/conversion failures, and the batch worker's raw `Core*` lifetime across `QtConcurrent::run`. The current converter's WAV parser assumes a `data` marker within the first 1,024 bytes and uses a 44-byte size calculation; frame alignment and odd-sized WAV chunks need fixture coverage. Full behavior and codec support still require fixture-based testing. Automatic conversion is also triggered by device code in `CPModern` and `Cp100fx` for non-48 kHz/mono/24-bit input, while the `auto_convert_wav` setting (default false) gates the frontend's automatic path. `IRWorker::decodeWav()` is a separate parser/decoder and remains a downstream dependency. The source inventory also found that the Windows Inno Setup template creates a Start Menu shortcut to the standalone executable, while macOS signs that child process with `deploy_mac/entitlements_converter.xml`; both must be removed with the helper. Current macOS standalone package metadata only lists the outer Pangaea bundle. The main desktop UI has separate Start Layout and Main Menu entry points, and localized strings exist for both. The owner has confirmed WAV-only input, full-length conversion by default, and device-specific trim only after explicit confirmation; all generic size caps must be removed. Source review also found two further legacy caps beyond the converter's 30,000-byte default: `IRWorker::decodeWav()` reads only `44 + 32000` bytes and `IRWorker::formFileData()` truncates to 32,000 bytes. Both must be removed from normal processing. The existing `auto_trim_wav` “Always trim” checkbox is persisted only from the trim-confirmation dialog (default false), so an enabled preference represents prior explicit consent. EgoApp's `MainApplication/media/wavimportqueue.cpp` uses `QAudioDecoder::setAudioFormat()` to convert decoded WAV/MP3 buffers to stereo 44.1 kHz Int16 and writes WAV itself. EgoApp's CI includes Qt 6.7.3 on macOS, matching the required baseline. Caveat: EgoApp's separate `WavConverterLib/Resampler` still uses SoX, so this is a proven Qt decoder pattern, not an already completed SoX replacement. Pangaea's target is mono 48 kHz signed 24-bit; because Qt's `QAudioFormat` has no packed 24-bit format, the implementation will need a tested Int32/Float-to-packed-24-bit step. The full inventory, device limits, and remaining checklist are in [docs/ROADMAP.md](docs/ROADMAP.md).

## Other known refactoring work

1. Inspect and improve the Mock worker connect/disconnect/shutdown lifecycle while preserving independent execution.
2. Restore backend test integration and establish a practical cross-platform backend test matrix.
3. Review whether the unused `Connections thread` should be removed or assigned a justified responsibility.

Unresolved owner decisions and investigations remain tracked in [OPEN_QUESTIONS.md](docs/OPEN_QUESTIONS.md).


## Immediate next action: validate Qt Multimedia on Android and iOS

The owner approved mobile runtime validation as the first blocking gate within Task 2. The current converter cannot replace SoX unless both mobile platforms work; if either platform fails, retain SoX for that platform.

The source now:
- selects QT_MEDIA_BACKEND=ffmpeg before QGuiApplication on Android and iOS;
- enables Qt plugin-loader diagnostics before QGuiApplication construction on Android and iOS;
- runs the converter smoke scenario automatically on every mobile Debug app launch (the test is not run in Release builds), generating a temporary stereo 16 kHz/16-bit WAV and verifying mono 48 kHz signed 24-bit output and expected duration;
- embeds iOS FFmpeg frameworks through qt_add_ios_ffmpeg_libraries(), with an iOS-only CMake 3.28+ requirement and required Multimedia usage-description keys in the custom Info.plist.

The owner-provided Android log confirms that the FFmpeg multimedia plugin and its native libraries load on the physical device, but it contains no converter smoke-test output and the application continued through normal startup. The smoke scenario has now been made unconditional for mobile builds, removing the CMake option and launch-argument dependency. **The updated Android build and the iOS physical-device smoke test are not yet validated.** Next, rebuild/install/run Android Debug and inspect its output, then perform the iOS Debug device test and inspect embedded/signed FFmpeg frameworks and the Release Archive. See [Android build](docs/ANDROID_BUILD.md), [iOS build](docs/IOS_BUILD.md), [platform support](docs/PLATFORM_SUPPORT.md), and the mobile gate in [the roadmap](docs/ROADMAP.md).

## Latest mobile validation and next migration plan (2026-12-21)

The owner has now confirmed successful converter smoke tests on physical Android and iOS devices:

- **Android:** FFmpeg backend initialized; `QAudioDecoder::isSupported() == true`; decoded buffers were 48 kHz mono Int32; stereo 16 kHz/16-bit WAV converted successfully to mono 48 kHz signed 24-bit PCM WAV. The smoke test passed. A SIGBUS occurred after `main() returned 0`; the owner explicitly deferred this separate shutdown/lifecycle issue for later application-lifecycle refactoring. Do not treat it as a converter failure or claim it is fixed.
- **iOS:** physical iPad log confirms FFmpeg 9.0.2, supported QAudioDecoder, actual 48 kHz mono Int32 decoded buffers, and successful conversion to mono 48 kHz signed 24-bit PCM WAV (4,752 output frames; 14,300 output bytes). The smoke test passed. Static-build messages about ignored dynamic plugins do not contradict the successful FFmpeg decode.

Both mobile runtime gates have passed on the tested device configurations. This does not prove every OS version/device. **The next action is to wait for the owner's physical Android 10 smoke-test result, planned for 2026-12-22.** Record that result before beginning the migration. A pass establishes Android 10 on that tested device/configuration; distinguish the declared support range from individually runtime-tested versions.

### Execution plan after Android 10 test

Proceed with one coherent migration change set, not many tiny commits:

1. Re-read `AGENTS.md`, `docs/ROADMAP.md`, relevant platform build/deployment guides, and inspect the current branch head/worktree. Re-audit all legacy converter references and temporary smoke-test artifacts against the live tree.
2. Migrate every call site to `AudioIrConverter`: desktop batch conversion and automatic WAV conversion before upload on desktop/mobile, including device-specific paths. Preserve WAV-only input, mono/48 kHz/signed-24-bit output, full-duration default, and trimming only after explicit user consent. Remove generic 30 KB/32 KB caps; retain only verified device-specific limits and the existing confirmation flow. Ensure errors propagate and temporary files have safe unique lifetimes/names.
3. Remove the obsolete stack completely: `WavConverterLib`/SoX, `WavConverterShell`, standalone `IrConverter`, obsolete headers/sources/targets, frontend/backend/test links, SoX binaries/archives, runtime deployment, packaging/signing references, installer shortcuts, and related CMake/configuration. Audit Windows/Inno Setup, Linux/CQtDeployer, macOS signing/deployment, Android ABIs, and iOS device archives.
4. Remove the temporary mobile smoke-test mechanism completely: invocation and test-only code, temporary build/configuration or platform settings, and temporary-only docs. Leave no dormant switches, launch arguments, manifest/Xcode scheme settings, resources, scripts, or explanatory documentation. Preserve the reusable converter and appropriate permanent automated tests.
5. Update documentation in the same change set: roadmap, platform support, and affected platform build/release guides. Remove obsolete SoX and temporary smoke-test instructions; document final converter behavior and verified device constraints. Update this handoff with implementation and remaining validation.
6. Run focused converter CI and inspect the full diff for missed SoX references, stale docs, unrelated platform changes, and temporary test leftovers. Focused desktop CI alone is not platform acceptance.
7. Owner then repeats clean-checkout Debug/Release builds and runtime/package checks on all five platforms. Specifically verify iOS Release Archive/export and FFmpeg framework embedding/signing; verify the Android signed AAB contains both required ABIs. Historical pre-migration results do not replace post-migration validation.

Do not merge into `dev` unless the owner explicitly requests it. Preferred merge strategy is squash.

**Temporary-test cleanup is mandatory:** no test-only code, CMake options, launch arguments, Manifest/Xcode Scheme settings, resources, scripts, or documentation may remain after the mobile validation mechanism is retired.

## Current work: Qt WAV-to-IR converter prototype

The active branch is `refactor/in-app-audio-converter`. A first isolated prototype has been added under `PangaeaBackend/utils/audioirconverter.*`: it asks `QAudioDecoder` for mono/48 kHz/Int32 decoded buffers, packs them to signed little-endian 24-bit PCM, and writes a finalized WAV through `QSaveFile`. It preserves the full decoded duration and only enforces the RIFF 32-bit container-size limit (not a product/device IR cap). Input is WAV-only.

A focused test fixture and opt-in root build target are under `tests/AudioConverter`; enable with `-DPANGAEA_BUILD_AUDIO_CONVERTER_TESTS=ON`. A dedicated GitHub Actions workflow (`.github/workflows/audio-converter-ci.yml`) configures this test directory as a standalone CMake project and builds/runs it on Ubuntu 22.04 / Qt 6.12.1, Windows Server 2022 / Qt 6.12.1, and macOS 15 Intel / Qt 6.7.3. The successful run [#50268795535](https://github.com/DIME-TILL-DEATH/PangaeaApps/actions/runs/50268795535) confirms only the isolated desktop test target; it does not validate the full app, mobile packages, physical-device runtime, or actual mobile backend selection. Android/iOS are now the first acceptance gate. The legacy SoX converter and all existing call sites remain unchanged until the required evidence is available.
