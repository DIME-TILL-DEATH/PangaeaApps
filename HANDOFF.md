# Engineering handoff

> Engineering rules and owner constraints are in `AGENTS.md`; this file records current work and evidence.

**Updated:** 2026-12-22  
**Integration branch:** `dev`  
**Android 10 control branch:** `refactor/in-app-audio-converter`  
**Active migration branch:** `refactor/audio-converter-migration`  
**Migration base:** `b2351b7134721e0072e0d8f994f704e4ce8be1d8`
**Current migration commit before this documentation update:** `5013a81970897a3fdd249ae773eba9352a1d15fb`

## Current priority

Task 2 — replace the legacy SoX converter stack with the in-app Qt Multimedia converter. Work is grouped into one coherent change set; avoid one-commit-per-file or one-commit-per-step. The original `refactor/in-app-audio-converter` branch was used for the separate Android 10 physical-device test and remains the preserved control branch.

No merge into `dev` is authorized. Preferred eventual integration is a squash merge after review and owner validation.

## Mobile Qt Multimedia evidence

Physical-device smoke tests completed before the temporary harness was removed:

- **Android (modern Honor/Huawei device):** FFmpeg backend initialized; `QAudioDecoder::isSupported()` returned true; actual decoded buffers were mono / 48 kHz / Int32; stereo 16 kHz / 16-bit WAV converted to mono / 48 kHz / signed 24-bit PCM WAV. Smoke test passed.
- **Android shutdown observation:** after `main() returned 0`, the process received SIGBUS in the Qt main-loop thread. The owner explicitly deferred this unrelated lifecycle issue for later application-lifecycle refactoring. Do not claim it is fixed or treat it as a converter test failure.
- **iOS (physical iPad):** FFmpeg 9.0.2 initialized; QAudioDecoder supported; actual decoded buffers were mono / 48 kHz / Int32; the same conversion scenario passed with 4,752 output frames and 14,300 output bytes.
- **Android 10 (physical device):** owner reports the smoke test passed on the preserved control branch `refactor/in-app-audio-converter`. Record this as a successful test of that Android 10 device/configuration; it is not evidence for every Android 10 device or for the post-migration signed AAB.

The Debug-only mobile smoke-test harness and its temporary invocation, plugin diagnostics, platform settings, and documentation have been removed. Permanent focused converter tests remain.

## Migration implementation complete — owner validation pending

The migration branch has replaced:

- `WavConverterLib` / SoX and all platform SoX archives/shared libraries;
- `WavConverterShell` and the standalone `IrConverter` executable;
- the old process-launch UI and platform packaging/signing/installer references.

The in-app implementation uses `QAudioDecoder`, writes mono / 48 kHz / signed 24-bit PCM WAV, preserves full duration, and applies no generic product-size cap. Device-specific trimming is only allowed after confirmation or previously saved “Always trim” consent. Source-observed capacity values are CP16 Legacy/Modern: `984 * 3 + 44`; CP100FX: `4096 * 3 * 2 + 44`. Firmware confirmation is still open; see Q-10.

Desktop batch conversion is now available in Pangaea's desktop UI. Desktop upload-time conversion is asynchronous; Android/iOS decoding stays on the application thread to match the tested FFmpeg runtime context. Preview conversion is shared by CPModern and CP100FX. Converted upload intermediates use unique app-local per-process/per-conversion paths; batch output is user-owned in the selected destination folder.

The focused test suite covers RIFF ancillary/odd-sized chunks and malformed chunk boundaries, complete data beyond the former 32 KB cap, malformed/non-WAV rejection, canonical frame alignment, device-specific frame-aligned trimming, and worker-thread decoding. CI run [#51032596526](https://github.com/DIME-TILL-DEATH/PangaeaApps/actions/runs/51032596526) passed configure, build, and tests on Ubuntu 22.04 / Qt 6.12.1, Windows Server 2022 / Qt 6.12.1, and macOS 15 Intel / Qt 6.7.3. It does not prove full-app packaging or mobile runtime behavior.

## Remaining work

1. Owner completes the physical-device/platform acceptance checklist in [`docs/DEVICE_ACCEPTANCE_CHECKLIST.md`](docs/DEVICE_ACCEPTANCE_CHECKLIST.md): post-migration Debug/Release runtime and package validation on macOS, Windows, Linux, Android, and iOS. Android 10 converter smoke test is already passed; signed AAB inspection and post-migration package validation remain open. Verify iOS Release Archive/IPA FFmpeg embedding and signing.
2. Confirm converted-file lifecycle, overwrite/collision behavior, and device-specific trim limits on the actual device workflows. The source-observed trim values remain open for firmware/hardware confirmation in Q-10.

## Other owner-confirmed constraints and deferred issues

- Product targets: macOS, Windows, Linux, Android, and iOS. macOS 11 is required; Qt 6.7.3 compatibility is preferred on macOS. Qt 6.12.1 is the baseline elsewhere.
- Android Release AAB must contain `armeabi-v7a` and `arm64-v8a`; minimum SDK is 28.
- iOS deployment target is inherited from the selected Qt toolchain; use the Xcode generator.
- The Mock worker thread exists only while a Mock device is connected and must remain independent of the backend command-processing loop.
- The `Connections thread` is currently unused; do not assign it new responsibilities without a design decision.
- Known deferred runtime diagnostics: `ParameterDial.qml` `ReferenceError: module is not defined`; Qt Quick Layouts recursive rearrangement; CP16 Legacy out-of-range pen width; CP16 Modern font fallback; macOS text-services messages.
- Linux runtime/install/package verification remains open. Windows Release output-layout and installer recheck remains open. Android AAB signature verification and device UI/insets checks remain open. iOS Release Archive/export and FFmpeg embedding/signing must be repeated after migration.

