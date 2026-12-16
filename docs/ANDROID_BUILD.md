# Android build and release

This guide describes a clean-checkout build on the designated Ubuntu 24.04 host. Source configuration is not a substitute for recording a successful build, device run, or signed artifact check in [the roadmap](ROADMAP.md).

## Supported Android build configuration

- Host: Ubuntu 24.04 x86_64.
- Qt: 6.12.1, with both Android kits installed: `android_arm64_v8a` and `android_armv7`.
- Android ABIs: `arm64-v8a` and `armeabi-v7a` only. x86 ABIs are intentionally excluded.
- Android SDK: platform API 36 and Build Tools 36.0.0.
- Android NDK: 27.2.12479018 (use the NDK version supported by the installed Qt for Android package).
- JDK: 21.
- Gradle Wrapper: 9.5.1.
- Android Gradle Plugin: 9.2.1.
- CMake: 3.21.1 or newer; Ninja and Android platform-tools (`adb`) are required.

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
"$HOME/Qt/6.12.1/android_arm64_v8a/bin/qt-cmake" \
    -S . -B build-android-debug -GNinja \
    -DCMAKE_BUILD_TYPE=Debug \
    -DANDROID_SDK_ROOT="$ANDROID_SDK_ROOT" \
    -DANDROID_NDK_ROOT="$ANDROID_NDK_ROOT"
cmake --build build-android-debug --target apk --parallel
```

The application target configures the two supported ABIs itself; do not enable `QT_ANDROID_BUILD_ALL_ABIS`, because that would also select installed x86 kits. The Qt ARMv7 kit must be installed alongside the primary ARM64 kit.

Connect a supported ARM Android device with USB debugging enabled, verify that `adb devices` lists it, then install the generated Debug APK:

```bash
DEBUG_APK="$(find build-android-debug -type f -name '*.apk' -print -quit)"
test -n "$DEBUG_APK"
adb install -r "$DEBUG_APK"
```

Launch Pangaea on the device and verify that the application starts, renders its mobile UI, and is usable for debugging. Record the device model, Android version, build output, and runtime result. An APK compile alone does not satisfy the Debug acceptance criteria.

## Release AAB and signing

Use a locally managed Google Play upload key. Google Play App Signing is the recommended distribution model: the local key signs the upload bundle, while Google manages the app-signing key. Keep the keystore outside the checkout and never commit the keystore, passwords, signing properties, or exported secrets.

Set the signing variables in the build shell (values are examples/placeholders, not credentials):

```bash
export QT_ANDROID_KEYSTORE_PATH="/absolute/path/outside/repository/upload-key.keystore"
export QT_ANDROID_KEYSTORE_ALIAS="your-upload-key-alias"
export QT_ANDROID_KEYSTORE_STORE_PASS="read-from-your-secret-store"
export QT_ANDROID_KEYSTORE_KEY_PASS="read-from-your-secret-store"
```

Configure and build Release:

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

## Acceptance record

For each clean-checkout run, record:

- branch and exact `dev` base commit;
- Ubuntu version, Qt version and installed Android kits;
- JDK, SDK, NDK, CMake, Ninja, Gradle and AGP versions;
- exact configure/build commands and relevant non-secret environment settings;
- Debug APK path, device model/Android version, installation and launch result;
- Release AAB path, signing verification output, and ABI verification output.

The Android roadmap item remains incomplete until Debug and Release have both been built from a clean checkout, the Debug app has been run on a supported ARM device, and the signed AAB has been independently verified. Google Play upload/publication remains a manual release step.
