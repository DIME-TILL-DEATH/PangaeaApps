# Project roadmap

This roadmap tracks agreed implementation work. Completion requires recorded evidence; a configured build path or a successful build on a feature branch alone is not sufficient.

## Task 1 — Reproducible clean-checkout builds on all target platforms

**Status:** Deferred until Task 2 is complete. Earlier platform build results remain historical evidence, but final clean-checkout acceptance will be repeated only after the legacy converter projects and SoX dependency have been removed from the build and deployment graph. This prevents old converter binaries/libraries from contaminating the verification that retired dependencies are absent. iOS changes are squash-merged into `dev` via PR #6 (`cda3fdcbd1462295f0daaf098930fc717adbc1a6`); post-converter clean-checkout validation remains required.

**Integration target:** `dev`  
**Release source:** `main`  
**Scope:** macOS, Windows, Linux, Android, and iOS

The goal remains to make Debug and Release builds reproducible from a clean checkout on each designated build host, with the Release output signed and packaged as specified below. Execution is deliberately postponed until Task 2 removes the legacy converter stack. Then each platform is handled in its own short-lived working branch created from `dev`; after acceptance, merge into `dev` and repeat validation from a fresh integrated checkout. Do not use the historical pre-Task-2 builds as final acceptance evidence.

### Common workflow and acceptance criteria

For each platform:

1. Create a dedicated working branch from the current `dev` (use the repository's agreed branch prefixes; do not create `dev/*` branches).
2. Start from a clean checkout and document the exact checkout, configure, build, run, signing, and packaging commands.
3. Record the build host/OS, Qt version, compiler, SDK, relevant tool versions, build configuration, and required environment settings. Never put signing keys, passwords, provisioning secrets, or tokens in the repository.
4. **Debug:** compile successfully, launch the application on the target environment/device, and verify that it is usable for debugging. Debug does not need to be signed or packaged as a distribution installer.
5. **Release:** compile successfully, complete the platform-specific signing requirements, generate the agreed distribution package/archive, and verify the resulting artifact.
6. Record logs or other suitable evidence and update the platform documentation and handoff.
7. Merge the successful platform branch into `dev`; from a fresh checkout of the updated `dev`, repeat the platform's Debug and Release validation. Resolve any integration-only issues before considering that platform complete.

Task-wide completion requires all five platform sub-tasks to pass both configurations, all agreed Release artifacts to be produced and verified, and the integrated `dev` branch to pass the same checks. This task does not include CI implementation, automated store submission, or publishing a release to either app store.

### 1.1 macOS

**Build host:** Mac with Apple Silicon  
**Qt:** 6.7.3, retaining the project's macOS compatibility requirement (minimum macOS 11).

- [x] Clean-checkout Debug build.
- [x] Launch and verify the Debug application on macOS; confirm debugging is usable.
- [x] Clean-checkout Release build.
- [x] Produce a universal application: the main executable, all project-owned dynamic libraries, and all third-party dynamic libraries bundled with the application must contain both `arm64` and `x86_64` architectures.
- [x] Add a Release validation step that enumerates every Mach-O file inside the final application bundle and verifies both required architectures. Checking only the main executable is explicitly insufficient.
- [x] Configure the EgoApp-equivalent Release pipeline: App Store signing and installer package, Developer ID signing with Hardened Runtime and installer package, plus a manual notarization/stapling procedure. Use the same Apple Developer Team ID and Mac environment as EgoApp.
- [x] On the designated Mac, execute notarization and stapling and verify Apple's Accepted result and the stapled ticket.
- [x] Verify signatures, notarization/stapling results, package contents, and the final distributable artifacts.
- [x] Document prerequisites and repeatable commands without committing credentials or secrets.

**macOS completion record (2026-12-16):** The owner confirms all macOS acceptance items above passed on the designated Apple Silicon Mac, including Debug/Release, universal architecture and minimum-OS validation, both signed package types, Standalone notarization (`Accepted`), stapling, package/Gatekeeper checks, installation, and runtime verification. The desktop version is `1.1.2612`; the Qt 6.7.3 icon staging workaround is included. The branch is ready for squash merge into `dev`. Per the common workflow, repeat the macOS validation from a clean checkout of the updated integrated `dev` branch after merge before treating Task 1 as integrated across platforms.

### 1.2 Windows

**Build host:** Dedicated PC running Windows 10 version 1809  
**Qt:** 6.12.1  
**Release architecture:** x64; local Microsoft Visual C++ x64 Redistributable supplied from EgoApp or by the owner.

- [x] Clean-checkout Debug build.
- [x] Launch and verify the Debug application on Windows; confirm debugging is usable.
- [x] Clean-checkout Release build and deployment of required dependencies.
- [x] Reproduce the EgoApp Windows packaging flow, including Inno Setup, and generate the same installer type(s).
- [x] No code-signing or installer-signing step is required.
- [x] Verify installer contents and perform an installation/launch check.
- [x] Document prerequisites and repeatable commands.

**Owner-reported acceptance:** All Task 1.2 checks above are complete on the designated Windows PC. A later follow-up separates the generated payload under the CMake build directory's `bin/` from the local redistributable in `resources/`; that layout has its own focused recheck documented in [WINDOWS_BUILD.md](WINDOWS_BUILD.md).

### 1.3 Linux

**Build host:** Dedicated PC running Ubuntu 24.04  
**Qt:** 6.12.1

**Owner-reported build result (2026-12-16):** Debug and Release builds both complete successfully. The Release CQtDeployer deployment completes and produces both the tar.gz and Debian package in `deploy_linux/artifacts`. The previous QTP0001/QTP0004 policy and missing Qt Bluetooth/SerialPort imported-target warnings are no longer present; only QML type-metadata (`.qmltypes`) warnings remain. The remaining warnings are not yet diagnosed. Build and package generation are confirmed; installation and runtime behavior are not.

- [x] Debug build completed successfully (owner-reported on Ubuntu 24.04 with Qt 6.12.1).
- [ ] Launch and verify the Debug application on Ubuntu; confirm debugging is usable.
- [x] Release build, CQtDeployer deployment, and generation of both existing package formats completed successfully (owner-reported).
- [x] Historical pre-Task-2 build generated the Pangaea and IrConverter deployments in both tar.gz and Debian package formats. This is not the desired post-Task-2 package content; final clean-checkout acceptance must verify that no standalone converter or SoX files remain.
- [x] No cryptographic signing step is required.
- [ ] Inspect package contents and metadata; extract and launch the tar.gz; install the Debian package and verify desktop-entry launch.
- [ ] After Task 2, verify in-app IR conversion from the Linux package; no standalone `IrConverter` executable should be present.
- [ ] Diagnose the remaining QML type-metadata (`.qmltypes`) warnings, or establish that they are benign Qt Creator/QML Language Server diagnostics.
- [ ] Document exact host/tool versions, commands, and runtime/package verification evidence.

The build implementation and output layout are described in [Linux build and release](LINUX_BUILD.md). Supported end-user distributions and architecture policy remain unconfirmed.

### 1.4 Android

**Build host:** Ubuntu 24.04 Linux PC  
**Qt:** 6.12.1

**Implementation baseline:** Debug uses the selected Qt Android Kit ABI; Release explicitly packages `armeabi-v7a` and `arm64-v8a`. ABI-specific native-library checks/linking, pinned Android OpenSSL source, and Qt 6.12-compatible Gradle/AGP versions are implemented. See [Android build and release](ANDROID_BUILD.md). The owner reports successful Debug and Release builds from Qt Creator on Windows and has inspected the generated AAB, confirming native libraries for both required ABIs. Clean-checkout acceptance on the designated Ubuntu 24.04 host, signature verification, and device UI acceptance remain open.

- [x] Debug build completed successfully (owner-reported).
- [x] Release build completed successfully and a signed AAB was generated (owner-reported, Windows/Qt Creator build).
- [x] Inspect the generated AAB and confirm native libraries are present under both `base/lib/armeabi-v7a/` and `base/lib/arm64-v8a/` (owner-verified).
- [ ] Verify the generated AAB signature with `deploy_android/verify_aab.sh` against the exact artifact.
- [ ] Repeat Debug and Release from a clean checkout on the designated Ubuntu 24.04 host, recording the exact Qt kits and toolchain versions.
- [ ] Verify the Debug application UI and touch interaction on a supported ARM Android device; confirm debugging is usable.
- [ ] Separate per-ABI APKs are not required.
- [ ] The agreed endpoint is a verified signed AAB ready for the existing manual Google Play release process; store upload/publication automation is out of scope.
- [ ] Document prerequisites and repeatable commands without committing credentials or secrets.

**Follow-up: Android build-warning cleanup and Qt kit consistency:**

The owner intends to perform the clean Android build on Ubuntu 24.04. Windows-specific long-path concerns are therefore not part of the Android acceptance criteria.

- [ ] Reconfigure both Android ABI kits and investigate the missing `Qt6TaskTree` dependency reported while loading `Qt6QmlAssetDownloaderPrivate`. Determine whether the component is required by this project or is an incomplete/optional Qt installation component; do not suppress the warning without establishing that.
- [ ] Audit the Android `Qt6::CorePrivate` dependency and private-header usage. Remove it only if the Android serial implementation no longer requires private Qt APIs; otherwise document the exact Qt-version coupling and keep the warning visible.
- [ ] Review Qt Creator QML Language Server diagnostics for `QtQuick.Controls.Styles`, `Pages`, and `CppObjects`. Separate diagnostics from inactive Desktop QML files from genuine Mobile import errors; correct import paths or obsolete imports where confirmed.
- [ ] Run Android Java compilation with deprecation diagnostics enabled and identify the deprecated API call sites (including legacy system-UI flags in `MainActivity.java`); address these as part of the relevant Android compatibility work.

**Follow-up: Android edge-to-edge and device insets (after Task 1 platform build acceptance):**

- [ ] Investigate the Honor Magic 8 Pro UI overlap with the camera/status bar, white navigation-bar region, and vertically offset touch handling.
- [ ] Review `PangaeaFrontend/Mobile/android/src/MainActivity.java`: current `setDecorFitsSystemWindows(false)` setup applies only a bottom navigation inset as padding to `android.R.id.content`; verify whether this shifts Qt Quick input coordinates and leaves the top cutout/status inset unhandled.
- [ ] Implement a Qt 6.12-compatible edge-to-edge layout using correct system-bar/display-cutout insets, with Qt Quick safe-area handling where appropriate. Preserve content drawing edge-to-edge while keeping interactive controls inside safe areas.
- [ ] Verify backward-compatible behavior on Android 10 (API 29) and newer Android versions, including gesture and three-button navigation, display cutouts, status/navigation icon contrast, and touch alignment.
- [ ] Confirm Google Play target-SDK 36 edge-to-edge requirements without relying on opt-out behavior.
- [ ] Update Android build/platform documentation and record device/OS validation.

### 1.5 iOS

**Build host:** The same Apple Silicon Mac used for macOS builds, with Xcode  
**Qt:** 6.12.1  
**Minimum iOS deployment target:** inherited from the selected Qt 6.12.1 iOS toolchain; the project does not pin a separate minimum.

- [ ] Clean-checkout Debug build from Qt Creator using the iOS Device kit and Xcode generator.
- [x] Feature-branch Debug build, local signing, physical-device deployment, and launch succeeded (owner-reported, 2026-12-17).
- [ ] Confirm C++ debugging and the required mobile workflows on the physical device.
- [ ] Simulator build/run validation remains deferred; reassess Simulator support against the Qt Multimedia FFmpeg backend after converter migration.
- [x] Feature-branch Release compilation completed successfully in Qt Creator (owner-reported, 2026-12-17).
- [ ] Clean-checkout Release build from the integrated `dev` branch.
- [ ] Sign using the locally available Apple certificates and provisioning profiles for distribution.
- [x] Produce a signed Xcode Archive (owner-reported successful on the designated Mac, 2026-12-17).
- [x] Export the signed App Store IPA with `deploy_ios/export_ipa.sh` (owner-reported successful on the designated Mac, 2026-12-17).
- [ ] Independently verify the exported IPA with `deploy_ios/verify_ipa.sh` (owner intentionally deferred this check).
- [x] Add a Markdown instruction file describing Qt Creator device development, Release archive/export, and manual upload to App Store Connect. Do not include credentials or provisioning secrets.
- [x] Archive/export completed on the designated Mac; toolchain versions recorded below. Independent IPA verification and recording its output remain pending.
- [ ] The agreed endpoint is the verified archive/export plus upload instructions; store upload/publication automation is out of scope.

**Owner-reported toolchain and result (2026-12-17):** Qt 6.12.1, Xcode 27.2 (build 27B52), iOS SDK 27.2. CMake configuration, Debug build, local signing, physical-iPhone deployment and launch, Release compilation, signed Xcode Archive, and App Store IPA export succeeded on the feature branch. Independent IPA verification is intentionally deferred; App Store Connect upload/processing has not been performed. This does not yet satisfy clean-checkout acceptance from integrated `dev`.## Follow-up: device communication and state regression checks after binary-data hardening

**Scope:** Validate connected hardware and the Offline/Mock Device behavior affected by the recent state/preset payload validation changes. Preset-file import/export testing is intentionally excluded: no known-good archive of older preset files is available for reliable compatibility comparison.

- [ ] **CP16 Legacy (physical device):** connect and read the current device state; change several parameters and confirm the device receives and applies the changes; save state if supported by the existing workflow; switch between device presets using the device's normal controls and confirm state updates remain correct.
- [ ] **CP16 Modern (physical device):** connect and read the current device state; change parameters and confirm the device applies them; verify module order and reverb configuration are read and updated correctly; switch presets using the device's normal controls and confirm the displayed/applied state remains consistent.
- [ ] **CP16 Legacy Mock:** connect the Mock device; verify initial state loading, parameter changes, state updates, and preset switching through the existing application workflow. Disconnect and reconnect the Mock device and confirm communication resumes correctly.
- [ ] **CP16 Modern Mock:** repeat the state/parameter checks, including module order and reverb configuration; disconnect and reconnect and confirm state handling remains correct.
- [ ] For each physical device and Mock scenario, check application/device logs for malformed-payload warnings, failed state decoding, unexpected resets, or communication errors. Confirm that valid device responses are accepted and that invalid payloads are rejected without overwriting the current state with zero-initialized data.
- [ ] Record the tested hardware/firmware (where known), application build/commit, exact operations performed, observed results, and relevant log excerpts. Do not mark the checks complete based on successful connection alone.

**Acceptance:** The listed physical-device and Mock workflows complete without regressions, and state values remain correct across reads, parameter changes, and preset switching. This follow-up does not claim compatibility with historical preset files; that remains unverified because no known-good legacy files are available.

### Completion record

For each platform, record in the relevant documentation:

- branch and integrated `dev` commit tested;
- clean-checkout procedure;
- build host, OS, Qt, compiler, SDK, and packaging/signing tool versions;
- exact Debug and Release commands;
- Debug launch/runtime check and Release artifact checks;
- artifact names and locations (without committing generated binaries unless separately agreed);
- known limitations and any manual steps.

Do not mark a platform complete based only on a successful compile. Do not claim a package is signed, notarized, installable, or distributable until that property has been checked on the produced artifact.

### Task 2 mobile runtime evidence

The QAudioDecoder runtime gate has passed on the physical Android and iOS configurations tested by the owner before migration:

- Android: Qt Multimedia FFmpeg backend initialized; `QAudioDecoder::isSupported()` returned true; decoded buffers were mono / 48 kHz / Int32; stereo 16 kHz / 16-bit WAV converted to mono / 48 kHz / signed 24-bit PCM WAV. The smoke test passed. A SIGBUS occurred after `main() returned 0` during Qt main-loop shutdown; the owner deferred this separate application-lifecycle issue.
- iOS: physical iPad, FFmpeg 9.0.2; QAudioDecoder supported; actual decoded buffers mono / 48 kHz / Int32; the same output-format and duration test passed.
- Android 10: a separate physical-device check remains planned on the preserved control branch `refactor/in-app-audio-converter`. It validates that device/OS configuration only and does not block implementation on `refactor/audio-converter-migration`.

The temporary startup smoke-test code, invocation path, plugin diagnostics, and test-only platform configuration have been removed. The permanent focused converter tests remain under `tests/AudioConverter`.

## Task 2 — Replace the legacy audio converter stack with an in-app Qt converter

**Status:** Implementation is in place on `refactor/audio-converter-migration` (implementation commit: `7f825f0b391cd99cee1ab9baaad4711e6ef29f2f`). The branch was forked from `refactor/in-app-audio-converter` at `b2351b7134721e0072e0d8f994f704e4ce8be1d8`; the original branch remains unchanged for the owner's Android 10 test. Focused desktop converter CI passed on all three platforms; owner-side full-app and package validation remains outstanding.

**Goal:** Replace SoX, `WavConverterLib`, `WavConverterShell`, and the standalone `IrConverter` executable with application-owned Qt Multimedia conversion. No merge into `dev` without an explicit owner request.

### Confirmed conversion contract

- Input: WAV only.
- Output: mono, 48,000 Hz, signed 24-bit PCM WAV.
- Preserve full decoded duration by default. There is no generic 30 KB / 32 KB cap; only the RIFF 32-bit container limit applies.
- Trimming is a separate device-capacity operation and requires explicit confirmation. The persisted `auto_trim_wav` / “Always trim” preference defaults to false and represents prior consent only when enabled.
- Source-observed device capacities: CP16 Legacy/Modern `984 * 3 + 44` bytes; CP100FX `4096 * 3 * 2 + 44` bytes. Firmware/hardware confirmation remains open in Q-10; these source values must not be described as firmware-verified.
- Existing `auto_convert_wav` behavior and false default are retained. The desktop batch converter keeps the underscore prefix/suffix defaults and the Documents/AMT/Pangaea-desktop/convertedIR destination convention. Mobile retains upload-time conversion and does not expose the desktop batch window.
- Converted upload intermediates are stored in unique per-process/per-conversion app-local directories and removed on normal application shutdown. Batch outputs remain in the user-selected destination folder. Existing output files are atomically replaced.

### Implementation in this change set

- `AudioIrConverter` uses `QAudioDecoder` to decode/resample WAV input to mono / 48 kHz / Int32 buffers, then packs signed little-endian 24-bit PCM and writes the WAV through `QSaveFile`.
- Android and iOS select the FFmpeg multimedia backend before `QGuiApplication` construction. iOS continues to embed FFmpeg frameworks through `qt_add_ios_ffmpeg_libraries()`.
- `IRWorker` parses RIFF chunks (including ancillary and odd-sized chunks), validates canonical PCM input, preserves complete data beyond the former 32 KB cap, and rewrites valid WAV sizes after device-specific trimming.
- Desktop upload-time conversion is asynchronous and checks that the same device remains connected before continuing. Android/iOS decoding stays on the application thread, matching the physical-device FFmpeg runtime context. Desktop batch conversion is in-app, sequential, cancellable, and reports per-file success/failure.
- CPModern and CP100FX preview paths use the same WAV converter. CP16 Legacy/Modern and CP100FX upload paths use the same canonical WAV parser and consent-gated device trimming.
- Focused tests cover conversion, non-WAV/malformed rejection, ancillary and odd-sized RIFF chunks, data beyond the former cap, frame-aligned device trimming, and worker-thread decoding.

### Required completion and verification

- [x] Finish the source/build/deployment audit and remove all legacy SoX binaries/archives, OpenMP runtime files used only by SoX, converter source projects, helper executable assets, and obsolete package/signing/installer references.
- [x] Audit every application and device call site, including preview, import, upload, auto-convert, batch conversion, and failure/cancellation behavior.
- [ ] Confirm temporary converted-file cleanup and overwrite/collision behavior on each platform.
- [x] Run the focused desktop converter CI matrix (Ubuntu / Qt 6.12.1, Windows / Qt 6.12.1, macOS / Qt 6.7.3) and resolve all failures. Workflow run [#51028158559](https://github.com/DIME-TILL-DEATH/PangaeaApps/actions/runs/51028158559) passed configure, build, and tests on all three jobs. The workflow tests the converter target only, not the full application or mobile packages.
- [x] Perform a repository-wide audit for SoX, `converter-lib`, `IrConverter`, obsolete OpenMP libraries, smoke-test symbols, launch arguments, and test-only platform settings. Legacy source/assets and package references are removed; only user-facing in-app IR converter references and permanent test infrastructure remain.
- [x] Update README, architecture, platform support, roadmap, handoff, and affected platform release guides to match the final source/build graph.
- [ ] Owner repeats clean-checkout Debug/Release and runtime/package validation on macOS, Windows, Linux, Android, and iOS after this migration. In particular inspect the Android signed AAB for both ARM ABIs and verify iOS Release Archive/IPA FFmpeg framework embedding and signing.

Task 1's final five-platform acceptance remains after the migration is merged into `dev`; historical pre-migration results do not replace post-migration validation. Do not merge this branch unless the owner explicitly asks. Preferred merge strategy is squash.

### Final build-system maintenance

After Task 1 and the planned converter replacement in Task 2 are complete:

- [ ] Audit root and platform CMake files for unused, stale, duplicated, or unnecessarily global variables and cache entries.
- [ ] Consolidate platform tool discovery (`find_program`, `find_package`) into clear platform-scoped sections; each required tool should be discovered once and reused.
- [ ] Group CMake logic by purpose: toolchain/platform setup, source selection, dependencies, target configuration, deployment, packaging, and validation.
- [ ] Review custom commands, scripts, staging paths, and generated files for obsolete calls or duplicated work left by the macOS, Windows, Linux, Android, and iOS build implementations.
- [ ] Review Android toolchain warnings separately from project warnings: JDK restricted-native-access notices from `apksigner`/Gradle native-platform and Gradle's optional configuration-cache suggestion should only be acted on when the corresponding toolchain/plugin compatibility is confirmed.
- [ ] Remove only items proven unused by source/reference inspection and clean Debug/Release configure/build checks on the affected platforms.
- [ ] Keep the platform documentation and build instructions synchronized with the resulting CMake structure.
### Follow-up: startup failure reported on an older Linux installation

**Owner-reported user incident (2026-12-16):** One user running an older application version (`1.1.2609`) reported that the application aborts during startup. The report was collected from an installation under `/usr/local/Pangaea-desktop`. The user-visible log is recorded below verbatim apart from line wrapping.

```text
/usr/local/Pangaea-desktop$ ./Pangaea-desktop.sh
qt.svg: Cannot open file '/usr/local/Pangaea-desktop/qrc:/Images/AMT.svg', because: No such file or directory
"/home/vital/Документы/AMT/Pangaea-desktop/log.txt"
App version:  "1.1.2609"
Local settings file not found
Manual connection allowed: false , port:  "COM3"
Missing CAP_NET_ADMIN permission. Cannot determine whether a found address is of random or public type.
Default ranslator loaded. Locale:  QLocale::system()/* Russian, Cyrillic, Russia */
Error: QGLXContext: Failed to create dummy context
Old translator removed
Translator loaded. Language:  "ru_RU"
startScanning recieve start scanning connection type: DeviceConnectionTypeEnum::BLE
startScanning recieve start scanning connection type: DeviceConnectionTypeEnum::USB
Start USB scanning
State changed DeviceConnectionTypeEnum::USB :  Scanning
Error: dbus reply error: [ "org.freedesktop.DBus.Error.UnknownMethod" ] "Не существует интерфейса “org.freedesktop.portal.Settings” на объекте по пути /org/freedesktop/portal/desktop"
Error: dbus reply error: [ "org.freedesktop.DBus.Error.UnknownMethod" ] "Не существует интерфейса “org.freedesktop.portal.Settings” на объекте по пути /org/freedesktop/portal/desktop"
State changed DeviceConnectionTypeEnum::BLE :  Scanning
Error: QRhiGles2: Failed to create temporary context
Error: QRhiGles2: Failed to create context
Error: Failed to create RHI (backend 2)
Fatal: Failed to initialize graphics backend for OpenGL.
(:0, )

Aborted
```

**Observed outcome:** startup terminates with `Fatal: Failed to initialize graphics backend for OpenGL`, followed by `Aborted`. The same log also contains an unresolved SVG resource path, missing `org.freedesktop.portal.Settings` interface, and a `CAP_NET_ADMIN` permission warning. Their relationship to the fatal graphics initialization failure has not been established.

- [ ] Reproduce the startup failure on the affected user's Linux environment and record distribution/version, desktop session, GPU, driver, and OpenGL/EGL details.
- [ ] Investigate why the SVG URL is being resolved as a filesystem path (`.../qrc:/Images/AMT.svg`) in the deployed application.
- [ ] Diagnose the fatal Qt Quick graphics initialization failure (`QGLXContext` / `QRhiGles2`); establish whether it is caused by the graphics driver/context, runtime libraries, Qt deployment, or application configuration.
- [ ] Determine whether the missing desktop portal interface and `CAP_NET_ADMIN` warning are independent non-fatal environment diagnostics or contribute to startup failure.
- [ ] Verify the fix on the affected environment and on the current Linux Release package; document any minimum graphics/runtime requirements or fallback behavior.

This incident is separate from the successful Ubuntu 24.04 / Qt 6.12.1 build and package-generation report above. Do not infer that the current package has the same failure until it is tested on the affected environment.
