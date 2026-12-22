# Physical-device and platform acceptance checklist

Use this checklist for final acceptance of the in-app Qt Multimedia converter migration. Check an item only after testing the migration branch (or the final integrated `dev` checkout where stated) and recording the device/host, OS version, Qt version, build configuration, result, and relevant log/artifact.

Android 10 converter smoke test is already reported as passed on a physical device using the preserved control branch `refactor/in-app-audio-converter`. It is recorded as a successful device/configuration-specific smoke test; it does not replace the post-migration package and application checks below.

## Common converter scenarios

Run on at least one representative physical device for each applicable platform, using real application workflows rather than only the removed temporary harness.

- [ ] Connect a supported physical device and confirm normal discovery, connection, and UI operation.
- [ ] Import a valid WAV with a different source format (e.g. stereo, 16 kHz, 16-bit) and confirm conversion to mono / 48 kHz / signed 24-bit PCM WAV.
- [ ] Import a WAV already in the target format and confirm it is handled correctly.
- [ ] Use a WAV larger than the former 32 KB threshold; confirm the full audio duration/data is preserved (subject only to the RIFF 32-bit size limit).
- [ ] Reject a non-WAV file and malformed/truncated WAV cleanly, with a useful error and no crash or device-side partial update.
- [ ] Exercise Preview and upload-time conversion on device families that support those flows.
- [ ] Upload a valid converted IR and verify the device accepts it and the resulting IR behaves as expected.
- [ ] Exercise the device-specific trim warning/confirmation. Confirm trimming occurs only after explicit consent or saved “Always trim” consent; decline must preserve the full file.
- [ ] Verify converted audio is frame-aligned (3 bytes per mono 24-bit sample), with valid RIFF/data sizes and no partial sample at the end.
- [ ] Repeat conversion/upload with two files sharing the same basename and with repeated conversions; confirm temporary paths do not collide and one conversion does not overwrite another.
- [ ] Close/reopen the application after conversion; confirm temporary upload intermediates are cleaned up on normal shutdown and user-owned batch outputs remain.
- [ ] Disconnect/reconnect the device during or between operations; confirm no stale-device upload, hang, crash, or corrupted result.
- [ ] Check application logs for decoder/backend errors and record any unrelated known diagnostics separately.

## macOS — physical Mac

Host baseline: Apple Silicon Mac, Qt 6.7.3; deployment target macOS 11. Test both Debug and Release from a clean checkout of the migration branch.

- [ ] Clean-checkout Debug configure/build succeeds; launch the Debug app.
- [ ] Connect a supported physical device and run the common converter scenarios.
- [ ] Clean-checkout Release configure/build and deployment succeed.
- [ ] Verify the app executable and every bundled Mach-O dependency contain both `arm64` and `x86_64`.
- [ ] Verify the deployment target is macOS 11.0 and the app launches on the designated supported macOS environment.
- [ ] Produce the App Store package and verify its contents/signing.
- [ ] Produce the Developer ID Standalone package; verify signatures and Hardened Runtime.
- [ ] Complete notarization and stapling; verify Apple's Accepted result and the stapled ticket.
- [ ] Install and launch the Standalone package; run the common converter scenarios from the installed app.
- [ ] Verify Gatekeeper acceptance and that no legacy SoX/converter helper binaries or libraries are bundled.

## Windows — physical PC

Host baseline: dedicated Windows 10 version 1809 PC, Qt 6.12.1, x64.

- [ ] Clean-checkout Debug configure/build succeeds; launch the Debug app.
- [ ] Connect a supported physical device and run the common converter scenarios.
- [ ] Clean-checkout Release configure/build and deployment succeed.
- [ ] Verify Release staging contains all required Qt, multimedia, FFmpeg/backend, and runtime dependencies and no legacy converter files.
- [ ] Build the Inno Setup installer and inspect its contents.
- [ ] Test installation on a clean environment with the VC++ runtime already installed.
- [ ] Test installation when the VC++ runtime is absent; verify the bundled redistributable is installed as expected.
- [ ] Launch the installed application and run the common converter scenarios.
- [ ] Verify uninstall behavior and that user-owned IR files are not unexpectedly removed.
- [ ] Confirm no signing step is expected for this installer.

## Linux — physical PC

Host baseline: Ubuntu 24.04, Qt 6.12.1. Also test any additional end-user distributions that are explicitly supported.

- [ ] Clean-checkout Debug configure/build succeeds; launch the Debug app.
- [ ] Connect a supported physical device and run the common converter scenarios.
- [ ] Clean-checkout Release configure/build succeeds.
- [ ] Generate the tar.gz and Debian packages.
- [ ] Extract the tar.gz into a clean directory and launch the application.
- [ ] Install the Debian package on a clean system and launch from the desktop entry and terminal.
- [ ] Verify Qt Multimedia FFmpeg/backend runtime dependencies are present and decoder initialization succeeds in the packaged app.
- [ ] Run the common converter scenarios from both deployed package formats.
- [ ] Check application behavior on the intended desktop session/GPU environment; record graphics/runtime dependencies and unresolved QML warnings.
- [ ] Verify no legacy SoX/converter helper binaries or libraries are deployed.

## Android — physical phones/tablets

Release requirements: signed AAB containing both `armeabi-v7a` and `arm64-v8a`; minimum SDK 28. Android 10 physical-device converter smoke test: **passed** on the preserved control branch; repeat full app/package checks on the migration branch.

- [ ] On the Android 10 test device, install the migration-branch Debug build and verify startup, connection, conversion, Preview (where available), and upload.
- [ ] On a modern Android device (including the current Honor device used for UI/insets validation), install the migration-branch Debug build and run the common converter scenarios.
- [ ] Verify application startup and shutdown. Record the previously observed SIGBUS after `main() returned 0` separately if it reproduces; it was deferred as an application-lifecycle issue and is not evidence of converter failure.
- [ ] Check screen insets, navigation/status bars, orientation, keyboard, dialogs, file picker, and batch converter UI where applicable.
- [ ] Build the signed Release AAB from a clean checkout.
- [ ] Inspect the AAB and confirm both `armeabi-v7a` and `arm64-v8a` native libraries are included.
- [ ] Verify AAB signing with the appropriate Android build tools.
- [ ] Install the generated Release package on physical ARM devices (or install ABI-specific APKs generated from the AAB for each ABI) and run the common converter scenarios.
- [ ] Confirm FFmpeg backend initialization and `QAudioDecoder` support in the packaged Release build, not only Debug.
- [ ] Verify app-local temporary-file cleanup, storage permissions/file selection, and behavior after process recreation.
- [ ] Confirm no SoX/OpenMP converter libraries or standalone converter executable are packaged.

## iOS — physical iPhone/iPad

Use the Xcode generator and the deployment target supplied by the selected Qt iOS toolchain.

- [ ] Clean-checkout Debug configure/build succeeds; deploy and launch on a physical iPhone or iPad.
- [ ] Connect a supported physical device and run the common converter scenarios.
- [ ] Verify FFmpeg backend initialization and `QAudioDecoder` support in Debug.
- [ ] Build the Release configuration and create an Xcode Archive.
- [ ] Export the App Store IPA using the intended signing/provisioning configuration.
- [ ] Inspect the Archive/IPA and confirm required Qt FFmpeg frameworks are embedded.
- [ ] Verify embedded frameworks and application are signed correctly.
- [ ] Install/run the exported build on a physical device and run the common converter scenarios.
- [ ] Verify file import, app sandbox paths, temporary-file cleanup, background/foreground transitions, and application shutdown.
- [ ] Run `deploy_ios/verify_ipa.sh` if its prerequisites are available; record any deferred independent IPA verification explicitly.
- [ ] Confirm no legacy SoX/converter helper binaries or libraries are embedded.

## Device capacity and data-integrity checks

These values are source-observed, not yet confirmed against all hardware/firmware revisions. Do not mark the capacity checks complete solely because the application trims to these values.

- [ ] CP16 Legacy: verify the actual accepted IR capacity against the source-observed `984 * 3 + 44` bytes.
- [ ] CP16 Modern: verify the actual accepted IR capacity against the source-observed `984 * 3 + 44` bytes.
- [ ] CP100FX: verify the actual accepted IR capacity against the source-observed `4096 * 3 * 2 + 44` bytes.
- [ ] Confirm firmware/hardware revision for each tested device and record results against the open question Q-10.
