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
- [ ] Simulator build/run validation is deferred until Task 2 removes the platform-specific SoX archive dependency; reassess Simulator support against the in-app converter.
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

### Task 2 mobile platform gate — Qt Multimedia runtime validation

**Priority:** first implementation and acceptance gate within Task 2. Do not expand converter coverage, migrate production call sites, or remove SoX until both Android and iOS pass.

The prototype requires QAudioDecoder::setAudioFormat() to obtain mono 48 kHz Int32 buffers. Qt 6.12 documents that this operation is unsupported by the legacy Android backend; Android must run the FFmpeg backend. iOS requires the Qt Online Installer's FFmpeg frameworks to be embedded in the app bundle with qt_add_ios_ffmpeg_libraries() (CMake 3.28+). The mobile Debug application currently runs the converter smoke test automatically at startup; this temporary test-only behavior has no CMake option or launch argument and must be removed completely after mobile validation.

- [ ] Android Debug APK builds and automatically runs the converter smoke test on launch.
- [ ] On a physical Android device, plugin-loader logs prove the FFmpeg multimedia plugin is loaded; QAudioDecoder::isSupported() is true.
- [ ] Android reports actual Int32 / mono / 48 kHz decoded buffers and the smoke test passes, producing mono 48 kHz signed 24-bit PCM WAV with the expected duration.
- [ ] Android Release AAB contains the FFmpeg multimedia plugin and all required native runtime dependencies for both armeabi-v7a and arm64-v8a; inspect the package rather than relying on CMake target linkage.
- [ ] iOS Debug configures with CMake 3.28+, and the Qt FFmpeg embedding helper is available and executes.
- [ ] The iOS .app embeds the FFmpeg frameworks; embedded code and the outer application are signed correctly.
- [ ] On a physical iPhone/iPad, plugin-loader logs prove the FFmpeg multimedia plugin is loaded; QAudioDecoder::isSupported() is true.
- [ ] iOS reports actual Int32 / mono / 48 kHz decoded buffers and the smoke test passes with the same output format/duration checks.
- [ ] iOS Release Archive/export retains the FFmpeg frameworks and valid signatures.
- [ ] Record device model, OS version, Qt/CMake/Xcode versions, plugin-loader evidence, actual buffer format, smoke-test output, and package inspection in the platform guides and handoff.

**Decision:** if either mobile platform cannot use this backend reliably, keep SoX for that platform. Do not proceed to full call-site migration or legacy dependency removal until the owner has reviewed the evidence from both devices.

## Task 2 — Replace the legacy audio converter stack with an in-app Qt converter

**Status:** Active — this is the current priority and must be completed before restarting Task 1 platform clean-checkout acceptance.

**CI evidence (2026-12-18):** The first desktop CI run configured successfully on Windows / Qt 6.12.1, macOS / Qt 6.7.3, and Linux / Qt 6.12.1, but all three builds stopped at the same ambiguous `qBound<qint64>` call in `audioirconverter.cpp:65`. The test executable was not produced and no tests ran. See [run #50266955155](https://github.com/DIME-TILL-DEATH/PangaeaApps/actions/runs/50266955155).

**Goal:** Remove the external/legacy audio-conversion application and its native SoX dependency. Implement conversion inside Pangaea through an application-owned converter class and a dedicated window integrated into the existing application UI.

This is the agreed current work direction; the legacy implementation remains in the source tree until its replacement has been validated. Product decisions: inputs are WAV files only (impulse responses, not general music/audio); converted files are full-length by default with no generic 30,000-byte cap; trimming is device-specific and may happen only after explicit user confirmation. When the connected device has a maximum IR size, offer a trim to that device's limit and preserve the existing explicit confirmation/trim flow. The exact Qt API, 24-bit PCM handling, resampling, threading model, progress reporting, cancellation, error handling, and UI interaction must still be verified.

### Verified legacy implementation inventory (source review on `dev`)

This inventory is source-observed, not a claim that every behavior is desirable or must be preserved unchanged. Any intentional behavior change must be called out and agreed rather than silently lost.

#### Components and execution paths

- `WavConverterLib/` builds the `converter-lib` library (shared on Windows/macOS/Linux/Android; static on iOS). It contains `Resampler`, SoX integration, and WAV header utilities. The root `CMakeLists.txt` unconditionally adds this project.
- `WavConverterShell/` builds the desktop-only `IrConverter` executable (Windows, macOS, Linux). It owns a separate Qt Quick/QML application and is launched by `UiCore::runIrConvertor()` from both the desktop start layout and main menu. Android/iOS do not build this shell, but still link the conversion library because the in-app IR upload path uses it.
- `PangaeaBackend/utils/irworker.cpp` uses `Resampler` from `IRWorker::convertWav()`. It is reached from `UiCore::uploadIr()` when the persisted `auto_convert_wav` setting is enabled and the input is not already mono/48 kHz/24-bit; `UiCore::convertAndUploadIr()` also calls it directly. Device-side paths in `CPModern` and `Cp100fx` independently call `IRWorker::convertWav()` when the selected WAV header does not match that target format. This path is distinct from the desktop batch-converter window and must remain functional on mobile as well as desktop.
- `PangaeaFrontend/CMakeLists.txt`, root `CMakeLists.txt`, `PangaeaBackend/CMakeLists.txt`, and `PangaeaFrontend/Mobile/CMakeLists.txt` contain converter include/link, packaging, or SoX references. `PangaeaFrontend` links `converter-lib`; `PangaeaBackend` exposes the legacy converter include directory; several backend test target CMake files also link `converter-lib`. The desktop release flows stage/deploy the helper: Linux copies the converter executable/library and SoX runtime files, Windows stages both executables and the converter DLL, and macOS bundles/signs the helper executable. Android adds the ABI-specific SoX library to `QT_ANDROID_EXTRA_LIBS` (alongside OpenMP, whose independent use must be checked). iOS links the device SoX static archive; Simulator currently has a separate legacy archive path.
- Additional references exist in `deploy_windows/template_script.iss` (it creates a Start Menu shortcut to `IrConverter.exe`), `deploy_mac/entitlements_converter.xml` (child-process sandbox inheritance), macOS CMake signing/package steps, desktop translations, and converter QML/resources. `deploy_mac/Standalone/pkg.plist` on current `dev` only lists the outer Pangaea bundle; an old nested-app package path must not be reintroduced. Search all repository paths, not only the CMake files, before deletion.

#### Current conversion behavior

- `Resampler` defaults to mono, 48,000 Hz, signed 24-bit PCM, and a maximum output file size of 30,000 bytes. Owner decision: remove this generic size cap entirely. Normal conversion preserves the full IR; only device-specific trimming is permitted, and only after explicit user confirmation.
- SoX currently opens input files and applies sample-rate/channel conversion. Owner decision narrows the supported input contract to WAV only; no MP3/FLAC/general codec support is required. The replacement must handle the WAV encodings actually needed by IR files and reject malformed/unsupported WAVs clearly.
- The batch UI selects multiple WAV files, selects an existing destination directory, and supports filename prefix/suffix (default `_` for each). The QML currently defaults to 48 kHz, mono, 24-bit, and 30,000 bytes. Owner decision removes the size field/control from the new UI and conversion API; do not retain a hidden generic cap. Device upload may offer a separate, device-aware trim operation after confirmation.
- The UI remembers source/destination folders, prefix/suffix, max size, sample rate, channel count, bit depth, and window geometry through `QtCore.Settings`. It displays per-file completion count and a final converted/not-converted summary.
- The batch worker uses `QtConcurrent::run`, processes files sequentially, and emits a success signal only when `Resampler::convertFile` returns true. It does not currently emit progress for each failed file beyond the final count, does not expose cancellation, and has no robust single-operation guard. The worker calls a member function using a raw `Core*`; closing/destroying the shell while work is running needs a lifetime/shutdown audit. Configuration and destination members are read by the worker without an explicit immutable job snapshot.
- `IRWorker::convertWav()` copies the source into a fixed `tmp.wav` in the converted-IR folder, calls a default-constructed `Resampler`, removes the temporary copy, and returns the output path without checking the copy or conversion result. This creates a potential collision for concurrent calls and must be replaced with unique temporary storage and explicit error propagation. `IRWorker::decodeWav()` is a separate hand-written WAV reader used after conversion and must be reviewed/tested as a consumer, not accidentally removed with `Resampler`.
- `Resampler::convertFile()` currently uses static SoX input/output pointers, writes through a temporary WAV whose name is derived from the input filename, locates the first literal `data` marker within the first 1,024 bytes, truncates sample data according to `maxFileSize - 44`, and writes a new PCM WAV header. It returns `true` even when the temporary file cannot be opened or the final output cannot be created; several SoX effect/flow return values are ignored or only logged. It also assumes a conventional 44-byte output header for the size cap and does not explicitly align truncation to complete frames. The static pointers and temporary naming need concurrency/collision review.
- The desktop UI exposes only WAV in its file picker filter. Do not interpret that picker filter as proof that SoX accepts only WAV, or infer a broader supported format matrix without testing.
- The batch converter creates its default converted-IR folder under the user's Documents location (macOS uses a hard-coded Documents path); the device-upload conversion uses platform-specific Documents/GenericData locations. Cleanup currently removes the entire converted-IR folder in `UiCore` destruction on some platform paths; preserve or deliberately redesign file lifecycle and user-data expectations.

#### Required follow-up inventory before implementation/removal

- [x] Inspect `WavConverterShell/main.qml`, `qml.qrc`, `core.h/.cpp`, `resampler.h/.cpp`, `wavutils.h/.cpp`, `IRWorker`, desktop launch points, upload conversion call sites, converter-related translation entries, `deploy_windows/template_script.iss`, and macOS converter entitlements. Record the current UI settings, launch points, and build/deploy graph in this inventory.
- [ ] Finish the broader audit of every macOS/Linux/Windows deployment script and package input, and verify all tracked SoX binaries/archive artifacts and their license/notice obligations before deletion.
- [ ] Build a representative WAV fixture matrix and establish accepted WAV encodings (PCM integer widths, IEEE float if required), channel counts, sample rates, malformed/truncated input behavior, and exact output semantics on each relevant platform. Non-WAV codecs are out of scope.
- [ ] Record expected output byte layout, WAV chunk handling (including non-44-byte headers), PCM signedness/endianness, resampling/channel-mix behavior, clipping/rounding, and device-specific trim semantics. Normal conversion and IR parsing must process the complete file. Trim must preserve complete PCM frames and produce a valid RIFF/WAVE file within the selected device's limit.
- [ ] Trace every QML/UI entry point (`StartLayout.qml`, `MainMenu.qml`), persisted setting (`auto_convert_wav`), and backend/device upload path (`UiCore::uploadIr()`, `UiCore::convertAndUploadIr()`, `CPModern`, `Cp100fx`, and Mock/device test paths). Confirm when conversion is automatic versus user-triggered and whether each path can run concurrently.
- [ ] Determine whether the legacy `maxFileSize` limit is a strict total-file-size limit (including WAV header) and whether output truncation must align to complete sample frames.
- [ ] Confirm destination collision/overwrite policy, duplicate source handling, prefix/suffix edge cases, permissions, storage paths, and cleanup behavior.
- [ ] Check the actual SoX build/license notices and all tracked binary artifacts before removal; preserve required third-party notices if any source/license material remains.
- [ ] Audit every platform-specific SoX artifact family before deletion: Android ABI `.so`, Linux `.so`/symlinks, Windows `.lib` archives (including bundled codec libraries), macOS `.a`, iOS device `.a`, and iOS Simulator `.a`. Verify no unrelated target consumes any of them.

#### EgoApp implementation review and Qt API feasibility

- Qt Multimedia's `QAudioDecoder` is a decode-to-memory API, not a complete file-to-file transcoder/encoder. It can expose decoded buffers; the application still needs to perform any remaining sample conversion and write the target WAV itself. See [Qt 6.12 Audio Overview](https://doc.qt.io/qt-6.12/audiooverview.html) and [QAudioDecoder](https://doc.qt.io/qt-6.12/qaudiodecoder.html).
- The repository's EgoApp implementation uses `QAudioDecoder::setAudioFormat()` and its CI includes Qt 6.7.3 on macOS; the owner also confirms that this path worked with Qt 6.7.3. This is stronger project-specific evidence than relying on the current Qt documentation status label alone. It does not prove that every decoder backend/platform combination behaves identically; the Pangaea prototype must still be exercised on each selected Qt kit.
- Qt's `QAudioFormat` sample formats are UInt8, Int16, Int32, and Float; there is no 24-bit sample format. The existing target output is signed 24-bit PCM, so any decoder-based design must implement and test the final Int32/Float-to-packed-24-bit conversion itself. See [QAudioFormat](https://doc.qt.io/qt-6.12/qaudioformat.html).
- The Qt documentation warns that codec/container support depends on the active backend and may vary by platform. Qt 6.12 defaults to its FFmpeg backend on most target platforms; the packaged FFmpeg libraries are dynamically linked, Qt deployment tools do not automatically deploy them for Linux/X11, and iOS builds using the FFmpeg-enabled Qt Multimedia package require explicit FFmpeg linking (for example `qt_add_ios_ffmpeg_libraries()`). See [Qt Multimedia overview](https://doc.qt.io/qt-6.12/qtmultimedia-index.html) and [Qt for iOS Multimedia notes](https://doc.qt.io/qt-6/qtmultimedia-apple.html).
- `QAudioDecoder::setAudioFormat()` is not supported by the Android native backend, although it works with the default FFmpeg backend. This makes backend selection and packaged plugin availability part of the compatibility contract, not an implementation detail. See [QAudioDecoder](https://doc.qt.io/qt-6.12/qaudiodecoder.html).
- WAV-only input is confirmed by the owner. The prototype now evaluates `QAudioDecoder` as the decode/resample stage, with application-owned packing and WAV writing. Backend selection, decoder plugin availability, and FFmpeg/runtime packaging remain explicit validation items; no cross-platform runtime claim is made yet.

### Scope

- [ ] Complete the required follow-up inventory above and attach fixture-based evidence for supported input/output formats, conversion parameters, error cases, and every call site before removing the old implementation.
- [x] Inspect EgoApp's existing `QAudioDecoder` WAV pipeline and Qt Multimedia CMake/CI integration. It provides a concrete Qt 6.7.3-compatible implementation pattern, but does not replace EgoApp's separate SoX resampler.
- [x] Add an isolated `AudioIrConverter` prototype using `QAudioDecoder::setAudioFormat()` for mono/48 kHz Int32 output and application-owned signed packed-24-bit WAV writing. Add a focused Qt Test fixture and an opt-in CMake test target; implementation is not yet build- or runtime-validated.
- [ ] Run the prototype through the desktop GitHub Actions matrix (macOS Qt 6.7.3; Windows/Linux Qt 6.12.1) and resolve build/runtime failures. Separately validate decoder backend/plugin behavior on Android and iOS; desktop CI does not establish mobile compatibility. Then review its synchronous event-loop API and move long-running conversion into a worker with progress, cancellation, and error reporting before production integration.
- [ ] Add a dedicated conversion window to the Pangaea application and integrate its entry point into the appropriate desktop/mobile UI without creating a separate converter application.
- [x] Add a focused desktop GitHub Actions workflow that builds and runs `TestAudioIrConverter` on Ubuntu 22.04 / Qt 6.12.1, Windows Server 2022 / Qt 6.12.1, and macOS 15 Intel / Qt 6.7.3. It uses the FFmpeg multimedia backend, retains configure/build/test logs, and runs for `refactor/*` pushes and PRs targeting `dev`. The first workflow run is still pending.
- [ ] Expand automated fixtures for supported WAV encodings, invalid/corrupt input, output failures, cancellation, and relevant boundary cases. Use representative fixtures and compare output behavior with the legacy converter where applicable.
- [ ] Migrate every existing WAV/IR conversion workflow to the in-app converter and verify that no user-facing path still launches or depends on the standalone converter.
- [ ] Remove the SoX source/binaries and dependency wiring, `WavConverterLib`, `WavConverterShell`, the `IrConverter` executable/target, and obsolete converter-specific deployment, packaging, resource, and documentation references after their responsibilities have been migrated.
- [ ] Remove obsolete CMake options, platform-specific SoX libraries, scripts, and generated/package staging rules. Confirm that no target platform still references the retired components.
- [ ] Remove stale converter/SoX references from platform build guides and packaging docs, then rebuild and run focused Debug/Release checks on every affected target as part of this task. Full clean-checkout acceptance on all five platforms remains Task 1 and happens after this task is merged into `dev`. Include physical-device validation for mobile and reassess iOS/Android Simulator/emulator support against the new implementation.
- [ ] Update architecture, platform, build, and user documentation; remove stale references to the retired converter stack.

**Completion criteria:** Pangaea performs the required user-facing and automatic IR conversions through application-owned Qt code on all supported target platforms; conversion tests pass; no build graph, executable, package, installer, app bundle, or runtime dependency contains/references SoX or the retired converter projects/executable; the repository-wide reference audit is clean apart from explicitly retained historical documentation. After merge to `dev`, restart Task 1 and complete its five-platform clean-checkout Debug/Release acceptance.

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
