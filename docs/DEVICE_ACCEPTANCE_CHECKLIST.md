# Audio converter migration — minimum platform acceptance

This checklist answers one question: **does the in-app converter work on each target platform, and does the Release configuration still build?** It is not a general application, device-compatibility, installer, or public-release acceptance plan.

Run functional checks in **Debug only**. Release is a build-integrity check only; do not repeat functional scenarios in Release. The desktop converter CI already covers the converter's focused unit/integration suite, so this checklist covers the real application entry points and platform runtime.

Do not test device discovery, connecting/disconnecting different device families, Preview, general trim/capacity policy, unrelated UI, packaging, signing, notarization, installers, or store submission here. The targeted Windows CP16 Modern duplicate-trim regression below is the sole exception.

## macOS

- [ ] Clean Debug configure/build succeeds and the application launches.
- [ ] In the standalone IR converter, select and convert two non-canonical WAV files sequentially; confirm both are added and both conversions complete.
- [ ] Check one output WAV: mono, 48 kHz, signed 24-bit PCM; audio duration is preserved.
- [ ] Try one malformed or non-WAV input; it must fail cleanly, and a subsequent valid conversion must still start and finish.
- [ ] Release configure/build succeeds. No Release runtime test is required.

## Windows

- [ ] Clean Debug configure/build succeeds and the application launches.
- [ ] In the standalone IR converter, select and convert two non-canonical WAV files sequentially; confirm both are added and both conversions complete.
- [ ] Check one output WAV: mono, 48 kHz, signed 24-bit PCM; audio duration is preserved.
- [ ] Try one malformed or non-WAV input; it must fail cleanly, and a subsequent valid conversion must still start and finish. Specifically confirm the second conversion does not report that a conversion is already running.
- [ ] In CP16 Modern, upload a non-canonical WAV whose converted output exceeds device capacity; confirm format-conversion consent is followed by only one trim-consent prompt.
- [ ] Release configure/build succeeds. No Release runtime test is required.

## Linux

- [ ] Clean Debug configure/build succeeds and the application launches.
- [ ] In the standalone IR converter, select and convert two non-canonical WAV files sequentially; confirm both are added and both conversions complete.
- [ ] Check one output WAV: mono, 48 kHz, signed 24-bit PCM; audio duration is preserved.
- [ ] Try one malformed or non-WAV input; it must fail cleanly, and a subsequent valid conversion must still start and finish.
- [ ] Release configure/build succeeds. No Release runtime test is required.

## Android

- [ ] Migration-branch Debug build succeeds, installs, and launches on the modern physical Android device.
- [ ] Using the normal IR upload flow, select a non-canonical WAV that requires conversion; confirm the decoder opens it, conversion completes, and the upload flow proceeds.
- [ ] Repeat with a second non-canonical WAV after the first operation has completed; confirm the converter is no longer marked busy and the second conversion starts.
- [ ] Try one malformed or non-WAV input; it must fail cleanly, and a subsequent valid conversion must still start and finish.
- [ ] Release configure/build succeeds. No Release runtime test is required.

## iOS

- [ ] Migration-branch Debug build succeeds, installs, and launches on a physical iPhone or iPad.
- [ ] Using the normal IR upload flow, select a non-canonical WAV that requires conversion; confirm the decoder opens it, conversion completes, and the upload flow proceeds.
- [ ] Repeat with a second non-canonical WAV after the first operation has completed; confirm the second conversion starts normally.
- [ ] Try one malformed or non-WAV input; it must fail cleanly, and a subsequent valid conversion must still start and finish.
- [ ] Release configure/build succeeds. No Release runtime test is required.

## Previously recorded evidence

- Android 10 physical-device smoke test: reported passed on the preserved control branch `refactor/in-app-audio-converter`. It is historical evidence for that device/configuration, not a migration-branch pass.
- Android modern-device and iOS physical-device smoke tests passed in the earlier smoke-test harness. The modern Android upload-time failure reported on 2026-12-22 means the migration-branch Android application path is currently **not accepted** until the failure is diagnosed and retested.
- Desktop converter CI passed on Ubuntu 22.04 / Qt 6.12.1, Windows Server 2022 / Qt 6.12.1, and macOS 15 Intel / Qt 6.7.3. It does not replace the standalone UI checks above or the full-application build checks.

Record only the host/device, OS version, Qt version, Debug/Release build result, and a short pass/fail note for each item. Keep unrelated application issues outside this checklist.
