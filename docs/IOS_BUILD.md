# iOS build and App Store export

This guide describes the iOS build path from a clean checkout on the designated Apple Silicon Mac. A successful CMake/Xcode build is not, by itself, evidence that the app launches on a device or that the exported IPA is correctly signed. Record those checks in [the roadmap](ROADMAP.md).

## Prerequisites

- macOS on the designated Apple Silicon Mac.
- Xcode with the iOS platform and command-line tools installed; accept the Xcode license.
- Qt 6.12.1 with the **iOS** kit installed, plus the matching macOS host Qt kit required by Qt's host tools.
- CMake 3.21.1 or newer (the Qt kit's qt-cmake wrapper), and Xcode command-line tools (xcodebuild, xcrun, codesign, lipo, plutil).
- Apple Developer account access, an Apple Development identity for device Debug, and an Apple Distribution identity plus App Store provisioning for Release export. Signing assets remain in the local Keychain/Xcode account and must not be committed.
- The repository's iOS SoX archive at sox_lib/lib.ios/libsox.a. CMake checks that it exists and contains each configured iOS architecture before compiling.

Check the local toolchain before configuring:

~~~bash
xcodebuild -version
xcode-select -p
xcrun --sdk iphoneos --show-sdk-version
cmake --version
~~~

The current source default for the iOS deployment target is **17.0**, preserving the value previously present in Info.plist. The officially supported minimum iOS version and device range are still awaiting owner confirmation (Q-03 in [OPEN_QUESTIONS.md](OPEN_QUESTIONS.md)). Override the CMake cache value only after that policy is confirmed.

## Clean checkout and local signing setup

~~~bash
git clone https://github.com/DIME-TILL-DEATH/PangaeaApps.git
cd PangaeaApps
git checkout feature/ios-clean-build
~~~

The Team ID is not a secret. Set it to the Apple Developer team that owns the existing app identifier:

~~~bash
export PANGAEA_IOS_TEAM_ID="YOUR_TEAM_ID"
export QT_IOS_KIT="$HOME/Qt/6.12.1/ios"
~~~

In Xcode, sign in to the correct Apple Developer account and ensure the required development/distribution certificates and provisioning capabilities are available. The project enables automatic signing; the Team ID is passed to CMake as a local cache value. Do not copy certificates, private keys, provisioning profiles, or passwords into the repository.

## Debug build and device run

Use a fresh build directory and the iOS device Qt kit. The supported build path uses the Xcode generator; CMake rejects other generators for iOS so that the same generated project can be used for device deployment and Archive.

~~~bash
"$QT_IOS_KIT/bin/qt-cmake" \
    -S . -B build-ios-debug -G Xcode \
    -DCMAKE_OSX_SYSROOT=iphoneos \
    -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=17.0 \
    -DPANGAEA_IOS_DEVELOPMENT_TEAM="$PANGAEA_IOS_TEAM_ID"

cmake --build build-ios-debug --config Debug --target Pangaea-mobile --parallel
~~~

Connect an iPhone/iPad with Developer Mode enabled and trust the Mac. Open the generated project in Xcode:

~~~bash
open build-ios-debug/PangaeaApp.xcodeproj
~~~

Select the Pangaea-mobile scheme and the connected device, confirm the signing team if Xcode requests it, then Run from Xcode. Verify startup, the main mobile UI, BLE permission prompt, and the workflows needed for debugging. Record the device model, iOS version, Xcode version, Qt kit, and result. A simulator-only build or compile-only result does not satisfy the agreed device Debug acceptance.

If the generated project or scheme name differs in the installed CMake/Xcode version, inspect it rather than guessing:

~~~bash
xcodebuild -list -project build-ios-debug/PangaeaApp.xcodeproj
~~~

## Release archive

Configure a separate clean Release directory with the same iOS kit and target settings:

~~~bash
"$QT_IOS_KIT/bin/qt-cmake" \
    -S . -B build-ios-release -G Xcode \
    -DCMAKE_OSX_SYSROOT=iphoneos \
    -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=17.0 \
    -DPANGAEA_IOS_DEVELOPMENT_TEAM="$PANGAEA_IOS_TEAM_ID"

xcodebuild \
    -project build-ios-release/PangaeaApp.xcodeproj \
    -scheme Pangaea-mobile \
    -configuration Release \
    -destination 'generic/platform=iOS' \
    -archivePath "$PWD/build-ios-release/Pangaea-mobile.xcarchive" \
    -allowProvisioningUpdates \
    archive
~~~

The archive command uses Xcode's Release configuration and automatic signing. It may ask Xcode to create or update provisioning profiles for the selected team. Resolve signing/capability errors in the local Apple Developer account; never add a profile or signing key to Git.

Check the archive exists and inspect it in Xcode Organizer before export:

~~~bash
test -d build-ios-release/Pangaea-mobile.xcarchive
open build-ios-release/Pangaea-mobile.xcarchive
~~~

## Export and verify the App Store IPA

Create a local ExportOptions file in the ignored build directory. Replace the Team ID with the value configured above:

~~~bash
cat > build-ios-release/ExportOptions.plist <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>method</key>
    <string>app-store-connect</string>
    <key>destination</key>
    <string>export</string>
    <key>signingStyle</key>
    <string>automatic</string>
    <key>teamID</key>
    <string>$PANGAEA_IOS_TEAM_ID</string>
    <key>stripSwiftSymbols</key>
    <true/>
    <key>uploadSymbols</key>
    <true/>
</dict>
</plist>
EOF

xcodebuild \
    -exportArchive \
    -archivePath "$PWD/build-ios-release/Pangaea-mobile.xcarchive" \
    -exportOptionsPlist "$PWD/build-ios-release/ExportOptions.plist" \
    -exportPath "$PWD/build-ios-release/export" \
    -allowProvisioningUpdates

find build-ios-release/export -maxdepth 1 -name '*.ipa' -print
~~~

Verify the exact exported artifact:

~~~bash
bash deploy_ios/verify_ipa.sh build-ios-release/export/Pangaea-mobile.ipa
~~~

The verifier checks the IPA structure, bundle identifier, executable, arm64 device architecture, and code signature. It does not submit the app to Apple or guarantee App Store review acceptance.

## Manual App Store Connect upload

1. Sign in to [App Store Connect](https://appstoreconnect.apple.com/) using the account authorized for the app.
2. Open the Pangaea app record and confirm the target version/build and required store metadata are ready.
3. Upload the exported IPA using Apple's Transporter app, or use Xcode Organizer's Distribute App flow for the same archive.
4. Wait for App Store Connect processing to finish. Review any processing or validation errors and resolve them in the project or signing configuration.
5. Select the processed build for the intended version in App Store Connect. Complete the remaining metadata, compliance, and review submission steps manually.

Uploading, publishing, and automating App Store Connect interaction are outside this build task. Do not store App Store Connect credentials or API keys in the repository.

## Acceptance record

Record in [the roadmap](ROADMAP.md) and [the engineering handoff](../HANDOFF.md):

- branch and exact dev base commit;
- macOS, Xcode, iOS SDK, Qt iOS kit, CMake, and compiler versions;
- exact clean Debug and Release configure/build commands;
- Debug device model/iOS version and launch/debugging result;
- archive path and Xcode Organizer validation result;
- IPA path, verify_ipa.sh output, bundle identifier, architecture, and Team ID;
- any remaining manual signing or export steps.

Do not mark iOS complete until both Debug device usability and the signed Release archive/export have been checked on the designated Mac.
