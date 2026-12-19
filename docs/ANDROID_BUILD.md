# Android build and release

This guide describes a clean-checkout build on the designated Ubuntu 24.04 host. Source configuration is not a substitute for recording a successful build, device run, or signed artifact check in [the roadmap](ROADMAP.md).

## Supported Android build configuration

- Host: Ubuntu 24.04 x86_64.
- Qt: 6.12.1, with both Android kits installed: `android_arm64_v8a` and `android_armv7`.
- Debug ABI: the ABI of the Qt Android Kit selected for the build (including x86/x86_64 kits when installed).
- Release Google Play ABIs: `armeabi-v7a` and `arm64-v8a`.
- Android SDK: platform API 36 and Build Tools 36.0.0.
- Android NDK: 27.2.12479018 (use the NDK version supported by the installed Qt for Android package).
- JDK: 21.
- Gradle Wrapper: 9.5.1.
- Android Gradle Plugin: 9.2.1.
- CMake: 3.21.1 or newer; Ninja and Android platform-tools (`adb`) are required. The iOS-specific FFmpeg embedding requirement does not apply to Android.

Install the Qt Android kits and Android SDK/NDK components using the Qt Maintenance Tool / Android SDK Manager. Configure the environment for the current shell:

```bash
export ANDROID_SDK_ROOT="$HOME/Android/Sdk"
export ANDROID_NDK_ROOT="$ANDROID_SDK_ROOT/ndk/27.2.12479018"
export JAVA_HOME="/path/to/jdk-21"
export PATH="$JAVA_HOME/bin:$ANDROID_SDK_ROOT/platform-tools:$PATH"
```

Check the actual installed paths before building. The Android SDK and NDK are toolchain prerequisites and are not part of this repository.

## Debug build and device check

Start from a fresh checkout of the intended branch and use a separate out-of-source build directory:

```bash
git clone https://github.com/DIME-TILL-DEATH/PangaeaApps.git
cd PangaeaApps
git checkout feature/android-clean-checkout
# Set this to the Qt Android Kit selected for Debug (arm64, armv7, x86, or x86_64).
QT_ANDROID_KIT="$HOME/Qt/6.12.1/android_arm64_v8a"
"$QT_ANDROID_KIT/bin/qt-cmake" \
    -S . -B build-android-debug -GNinja \
    -DCMAKE_BUILD_TYPE=Debug \
    -DANDROID_SDK_ROOT="$ANDROID_SDK_ROOT" \
    -DANDROID_NDK_ROOT="$ANDROID_NDK_ROOT"
cmake --build build-android-debug --target apk --parallel
```

Debug sets the target ABI to the ABI belonging to the selected Qt Android Kit. The command above uses ARM64 only as an example; change `QT_ANDROID_KIT` to the kit selected for the Debug build. Release sets the target's `QT_ANDROID_ABIS` property to `armeabi-v7a;arm64-v8a`; both ARM Qt kits must be installed for that build. Do not enable `QT_ANDROID_BUILD_ALL_ABIS`, which would select every detected Qt Android kit.

Connect a supported ARM Android device with USB debugging enabled, verify that `adb devices` lists it, then install the generated Debug APK:

```bash
DEBUG_APK="$(find build-android-debug -type f -name '*.apk' -print -quit)"
test -n "$DEBUG_APK"
adb install -r "$DEBUG_APK"
```

Launch Pangaea on the device and verify that the application starts, renders its mobile UI, and is usable for debugging. Record the device model, Android version, build output, and runtime result. An APK compile alone does not satisfy the Debug acceptance criteria.

## Qt Multimedia on-device smoke test

Qt 6.12 uses the FFmpeg multimedia backend on Android by default. The converter depends on QAudioDecoder::setAudioFormat(), which is not implemented by the legacy native Android backend. The application therefore selects QT_MEDIA_BACKEND=ffmpeg before constructing QGuiApplication. The smoke-test mode enables Qt plugin-loader diagnostics so the runtime log can be checked for the FFmpeg plugin rather than assuming that a successful app launch proves backend selection.

Configure a dedicated Debug build with the smoke-test launch argument enabled:

```bash
"$QT_ANDROID_KIT/bin/qt-cmake" \
    -S . -B build-android-audio-smoke -GNinja \
    -DCMAKE_BUILD_TYPE=Debug \
    -DPANGAEA_AUDIO_CONVERTER_SMOKE_TEST=ON \
    -DANDROID_SDK_ROOT="$ANDROID_SDK_ROOT" \
    -DANDROID_NDK_ROOT="$ANDROID_NDK_ROOT"
cmake --build build-android-audio-smoke --target apk --parallel
```

Install the generated APK on a physical Android device and launch it. With the option enabled, Qt passes --audio-converter-smoke-test to the application; it generates a short stereo 16 kHz/16-bit WAV in the app sandbox, decodes and converts it, validates the mono 48 kHz/signed 24-bit WAV header and duration, logs the actual decoded buffer format, then exits with status 0 on success or 1 on failure.

Capture the runtime log:

```bash
adb logcat -c
# Launch the app from Qt Creator or the device launcher.
adb logcat | grep -iE "AudioIrConverter|QFactoryLoader|multimedia|ffmpeg"
```

Acceptance requires all of the following:
- the log reports QT_MEDIA_BACKEND=ffmpeg;
- Qt plugin-loader output confirms that the FFmpeg multimedia plugin was found and loaded (not merely discovered);
- QAudioDecoder::isSupported() is true;
- the actual decoded buffer is Int32, mono, and 48 kHz;
- the smoke test reports AUDIO CONVERTER SMOKE TEST PASSED;
- the application exits normally after the test.

A Debug APK runtime check proves the tested ABI/device combination only. Also build the regular Release AAB for both configured ARM ABIs and inspect the archive for the FFmpeg multimedia plugin and its native dependencies. Do not remove SoX until a physical-device runtime test passes and the Release package audit is complete.

## Release AAB and signing

Use a locally managed Google Play upload key. Google Play App Signing is the recommended distribution model: the local key signs the upload bundle, while Google manages the app-signing key. Keep the keystore outside the checkout and never commit the keystore, passwords, signing properties, or exported secrets.

Set the signing variables in the build shell (values are examples/placeholders, not credentials):

```bash
export QT_ANDROID_KEYSTORE_PATH="/absolute/path/outside/repository/upload-key.keystore"
export QT_ANDROID_KEYSTORE_ALIAS="your-upload-key-alias"
export QT_ANDROID_KEYSTORE_STORE_PASS="read-from-your-secret-store"
export QT_ANDROID_KEYSTORE_KEY_PASS="read-from-your-secret-store"
```

Configure and build Release using the ARM64 Qt kit as the primary kit. CMake sets the Release target's ABI list to both Google Play architectures:

```bash
"$HOME/Qt/6.12.1/android_arm64_v8a/bin/qt-cmake" \
    -S . -B build-android-release -GNinja \
    -DCMAKE_BUILD_TYPE=Release \
    -DANDROID_SDK_ROOT="$ANDROID_SDK_ROOT" \
    -DANDROID_NDK_ROOT="$ANDROID_NDK_ROOT" \
    -DQT_ANDROID_SIGN_AAB:BOOL=ON
cmake --build build-android-release --target aab --parallel
```

Locate the generated bundle:

```bash
find build-android-release -type f -name '*.aab' -print
```

Verify the signature and both ARM native-library sets:

```bash
deploy_android/verify_aab.sh /absolute/path/to/Pangaea-mobile-release.aab
```

The verification script requires the JDK (`jarsigner`, `jar`) and checks that the AAB has a valid JAR signature and contains native libraries for both required ABIs. It does not upload the bundle or verify Google Play Console acceptance.

## Android configure/build diagnostics

The project explicitly opts into Qt QML policies QTP0001 and QTP0004 before declaring its QML modules. The frontend also finds `Qt6::Bluetooth` in its own directory scope because the backend exposes it as a public dependency; this addresses Qt's deferred-finalization warning about a missing Bluetooth target. Reconfigure after updating the branch to confirm those project warnings are gone.

Some diagnostics are not safe to silence without further investigation:

- `Qt6QmlAssetDownloaderPrivate` reports a missing `Qt6TaskTree` dependency in the Android Qt kit. The build may continue, but compare the installed ARM kits and establish whether the private plugin dependency is needed before treating it as benign.
- The `Qt6::CorePrivate` warning is expected while the Android backend links Qt private APIs. It means compatibility is tied to the exact Qt build; audit whether the dependency can be removed, but do not hide the warning.
- QML import-resolution messages for `QtQuick.Controls.Styles`, `Pages`, and `CppObjects` may come from Qt Creator's language server scanning inactive Desktop QML files. Confirm their source and import context before changing imports or code.
- Java deprecation notes should be investigated with `-Xlint:deprecation`. Legacy system-UI flags in the custom Android activity are part of the planned edge-to-edge review.
- JDK restricted-native-access warnings originate in `apksigner`'s Conscrypt dependency and Gradle's native-platform library, not in application source. The Gradle configuration-cache line is an optional performance suggestion, not a build warning.

Do not suppress these diagnostics globally. Resolve project-owned configuration issues and track toolchain/private-API investigations separately.

## Acceptance record

For each clean-checkout run, record:

- branch and exact `dev` base commit;
- Ubuntu version, Qt version and installed Android kits;
- JDK, SDK, NDK, CMake, Ninja, Gradle and AGP versions;
- exact configure/build commands and relevant non-secret environment settings;
- Debug APK path, device model/Android version, installation and launch result;
- Release AAB path, signing verification output, and ABI verification output.

The owner reports successful Debug and Release builds from Qt Creator on Windows and successful generation of the Release AAB. The owner has inspected the AAB and confirmed that both `armeabi-v7a` and `arm64-v8a` native-library directories are present. Signature verification with `deploy_android/verify_aab.sh` remains outstanding. The designated clean-checkout build host is Ubuntu 24.04; repeat both configurations there before closing the build task. Device UI/touch acceptance remains open due to the Honor Magic 8 Pro insets issue. Google Play upload/publication remains a manual release step.

The current `MainActivity.java` enables edge-to-edge and applies a manually calculated bottom inset to the Android content view. The top display-cutout/status inset is not handled there. See the follow-up investigation in [the roadmap](ROADMAP.md); do not treat the current behavior as a completed edge-to-edge implementation.
