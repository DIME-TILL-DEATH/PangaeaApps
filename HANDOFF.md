# Engineering handoff

> Engineering rules and owner constraints are in AGENTS.md; this file records current work and evidence.

**Updated:** 2026-12-23  
**Integration branch:** refactor/audio-converter-migration  
**Android 10 control branch:** refactor/in-app-audio-converter  
**Migration base:** b2351b7134721e0072e0d8f994f704e4ce8be1d8  
**Current migration commit:** see branch HEAD

## Current priority

Task 2 — validate and stabilize the in-app Qt Multimedia converter migration. Keep the work on refactor/audio-converter-migration; the original refactor/in-app-audio-converter branch remains the preserved Android 10 control branch.

No merge into dev is authorized. Prefer one coherent change set and a squash merge after review and owner validation.

## Windows CP16 Modern duplicate trim prompt — 2026-12-23

- Owner reported that a non-canonical IR larger than device capacity prompted for trimming before the format-conversion dialog and prompted again after conversion.
- Root cause: the upload entry point checked the original source file size before identifying whether conversion would change its size; the converted output was then checked again.
- The early capacity prompt now applies only to already-canonical WAV files. Non-canonical files are converted first and checked against device capacity once, using the converted output.
- Windows runtime retest is pending.

## WAV RIFF odd-length data padding — 2026-12-23

- Fixed the converter to append the mandatory RIFF pad byte when the 24-bit PCM data chunk has an odd byte count, and include that byte in the RIFF container size without changing the data chunk size.
- Updated converter tests to distinguish the declared PCM payload size from the optional RIFF pad byte.
- This addresses the Android report where conversion produced 7,149 PCM bytes (an odd-sized data chunk), while the RIFF parser correctly rejected the missing pad byte and returned an empty format header.
- Source and tests updated; CI/build verification pending.

## IR upload conversion diagnostics — 2026-12-23

- Added application logs at IR selection/preparation, conversion start and completion, output-WAV validation, and handoff to the device upload method. Failures are logged with their error reason.
- Connected `sgIrConversionFailed` to visible error dialogs in the mobile CP16 Modern/Legacy modules and the desktop CP16 IR manager. Conversion and upload workflow sequencing is unchanged.
- Source changes are committed; platform build and runtime verification are pending.

## Existing evidence

- **Android (modern physical device, earlier smoke harness):** FFmpeg backend initialized; QAudioDecoder::isSupported() returned true; decoded buffers were mono / 48 kHz / Int32; stereo 16 kHz / 16-bit WAV converted to mono / 48 kHz / signed 24-bit PCM WAV. This earlier smoke test passed, but the owner has since reported an upload-time conversion failure on a modern Android device (see current findings).
- **Android 10 (physical device):** owner reports the smoke test passed on the preserved control branch refactor/in-app-audio-converter. This is evidence for that device/configuration only, not for the migration branch.
- **iOS (physical iPad, earlier smoke harness):** FFmpeg 9.0.2 initialized; QAudioDecoder supported; decoded buffers were mono / 48 kHz / Int32; conversion passed with 4,752 output frames and 14,300 output bytes.
- **Desktop converter CI:** [#51032596526](https://github.com/DIME-TILL-DEATH/PangaeaApps/actions/runs/51032596526) passed configure, build, and focused converter tests on Ubuntu 22.04 / Qt 6.12.1, Windows Server 2022 / Qt 6.12.1, and macOS 15 Intel / Qt 6.7.3. It does not validate the full application UI or mobile runtime.

The temporary Debug-only mobile smoke-test harness has been removed. Permanent focused converter tests remain.

## Migration implementation

The migration branch has replaced WavConverterLib / SoX, WavConverterShell, the standalone IrConverter executable, and their platform build/deployment references.

The in-app implementation uses QAudioDecoder, writes mono / 48 kHz / signed 24-bit PCM WAV, preserves decoded duration, and applies no generic product-size cap. Device-specific trimming requires confirmation or saved “Always trim” consent. Source-observed capacity values are CP16 Legacy/Modern: 984 * 3 + 44; CP100FX: 4096 * 3 * 2 + 44. Firmware confirmation remains open in Q-10.

Upload-time conversion runs synchronously on the application thread on all platforms; desktop batch conversion remains sequential on a worker thread. Converted upload intermediates use unique app-local per-process/per-conversion paths; batch output is user-owned in the selected destination folder.

## Owner-reported findings — 2026-12-22

1. **Android, modern device:** an ordinary target-format IR uploads, but an IR requiring conversion failed with “Could not open file”. The source path was an Android SAF `content://` URI. The old SoX path copied this URI through `QFile::copy()` before invoking SoX; the new decoder path had lost that local-copy step. The migration now restores the Qt copy to a unique app-private local file before format inspection/conversion. Modern-device retest is pending.
2. **Upload workflow regression under investigation:** the migration had changed the release ordering by moving the capacity check behind conversion and restricting it to canonical WAV files. The upload entry point now restores the release ordering: device-capacity handling occurs before device format validation, and when automatic conversion is disabled the original device/QML format-consent path is retained. Android SAF URI-to-local-file copying remains in place. The mobile CP16 Legacy/Modern and desktop CP16 Modern trim-rejection handlers also retain the release behavior of continuing the device upload with trimming disabled. Upload-time conversion itself remains synchronous; this is a deliberate converter integration detail, not a redesign of the device upload/acknowledgement queue. Runtime validation is pending.
3. **Desktop standalone converter:** selected files were not added; QML logged “property toLocalFile is not a function”. The standalone QML was updated to convert QML url string values explicitly rather than calling a QUrl method from JavaScript. This source fix is committed, but still requires a Windows runtime retest.

## Build issue — 2026-12-22

- **Android JNI compile compatibility:** Qt 6.10 exposes `QNativeInterface::QAndroidApplication::context()` as the non-trivial `QtJniTypes::Context` wrapper. The `JavaFile.getFileName()` variadic JNI call now passes `context().object<jobject>()` explicitly, avoiding `-Wnon-pod-varargs`. Source change only; a full Android frontend build is still required to validate it.

## Remaining work

Use docs/DEVICE_ACCEPTANCE_CHECKLIST.md as the sole minimum platform acceptance list. Run functional scenarios in Debug only. Release is a configure/build integrity check only; no Release functional retest is required. Do not spend time on device discovery, unrelated UI, packaging, installers, signing, notarization, or store submission for this milestone.

The converter is not yet accepted on all five platforms. In particular, retest Android SAF URI copying and upload conversion on a modern device, retest sequential multi-file upload on Windows, and retest the standalone QML file selection fix before marking those platforms passed.

## Other owner-confirmed constraints and deferred issues

- Product targets: macOS, Windows, Linux, Android, and iOS. macOS 11 is required; Qt 6.7.3 compatibility is preferred on macOS. Qt 6.12.1 is the baseline elsewhere.
- Android Release AAB policy requires armeabi-v7a and arm64-v8a; minimum SDK is 28. Store packaging is outside the current converter-validation milestone.
- iOS deployment target is inherited from the selected Qt toolchain; use the Xcode generator.
- The Mock worker thread exists only while a Mock device is connected and must remain independent of the backend command-processing loop.
- The Connections thread is currently unused; do not assign it new responsibilities without a design decision.
- Known deferred diagnostics include ParameterDial.qml ReferenceError: module is not defined, Qt Quick Layouts recursive rearrangement, CP16 Legacy out-of-range pen width, CP16 Modern font fallback, and macOS text-services messages.
- The SIGBUS observed after main() returned 0 is a deferred application-shutdown issue, not currently classified as a converter defect.
