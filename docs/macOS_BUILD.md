# PangaeaApps macOS build and release

The current desktop application version is **1.1.2612** (build number `2612`). This is independent of the mobile version.

macOS builds use an Apple Silicon Mac, Qt 6.7.3, Xcode Command Line Tools, and macOS 11.0 as the deployment target. Release packaging creates both the App Store package and the Developer ID Standalone package. Standalone notarization/stapling is manual; see [manual_notarization.md](../deploy_mac/Standalone/manual_notarization.md).

## Prerequisites

- CMake 3.21.1 or newer and Ninja.
- Qt 6.7.3 macOS kit, including all project-required Qt components.
- Xcode Command Line Tools.
- For Release: `macdeployqt`, `lipo`, `codesign`, `ditto`, `productbuild`, `pkgbuild`, `pkgutil`, and AMT signing identities in the local Keychain. CMake resolves the required Apple deployment/signing tools at configure time.

The root CMake configuration sets `CMAKE_OSX_ARCHITECTURES=arm64;x86_64` and `CMAKE_OSX_DEPLOYMENT_TARGET=11.0` before compiler detection and pins Qt 6.7.3. IrConverter follows EgoApp’s WavConverter model: it is a plain executable at `Contents/MacOS/IrConverter`, not a nested `.app`. `macdeployqt` deploys the outer app and the helper executable together so they share Qt frameworks and plugins. The frontend launches the executable directly.

The app icon is `PangaeaFrontend/Desktop/icons/pangaea.icns`, and `Info.plist` refers to it as `pangaea.icns`. Qt 6.7.3 may fail to place this file in the generated bundle from `MACOSX_PACKAGE_LOCATION` alone. CMake therefore explicitly creates `Contents/Resources` and copies `pangaea.icns` into it in a target `POST_BUILD` step for both Debug and Release. This is a configured workaround matching EgoApp; verify the resulting bundle on the designated Mac with `test -f Pangaea-desktop.app/Contents/Resources/pangaea.icns` (adjust the app path to the selected build directory).

## Clean Debug build

Adjust the Qt path to the local installation:

```bash
cmake -S . -B build-macos-debug -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_PREFIX_PATH="$HOME/Qt/6.7.3/macos"
cmake --build build-macos-debug --parallel
open build-macos-debug/PangaeaFrontend/pangaea-desktop.app
```

Debug builds do not run signing, packaging, or notarization.

## Clean Release build

Release packaging is enabled by default. For an unsigned local Release compile only, pass `-DPANGAEA_ENABLE_RELEASE_PACKAGING=OFF`.

```bash
cmake -S . -B build-macos-release -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$HOME/Qt/6.7.3/macos"
cmake --build build-macos-release --parallel
```

The Release build:

1. Copies the plain IrConverter executable into `Contents/MacOS`.
2. Runs `macdeployqt` once for Pangaea, passing IrConverter through `-executable` and both QML import roots. Qt frameworks and plugins are shared in the outer bundle, matching EgoApp’s WavConverter deployment.
3. Signs the helper executable with its own bundle identifier and App Store child-process entitlements, then signs the outer app; Standalone uses Developer ID and Hardened Runtime for both executables.
4. Checks every Mach-O file in the complete bundle for both `arm64` and `x86_64`.
5. Checks Mach-O load commands for macOS 11.0 compatibility.
6. Creates the App Store bundle, signs it with Apple Distribution, and creates the signed installer using 3rd Party Mac Developer Installer.
7. Signs the Standalone bundle with Developer ID Application, Hardened Runtime, and secure timestamps; creates the installer signed with Developer ID Installer.
8. Verifies both app signatures, App Sandbox/Hardened Runtime properties, and exact installer signing identities.

The App Store helper verifier counts individual plist `<key>` tags, not matching lines, because `grep -c` can undercount when multiple tags appear on one line.

Artifacts:

- `deploy_mac/AppStore/Pangaea-desktop.pkg` — signed App Store installer for the App Store Connect handoff.
- `deploy_mac/Standalone/Pangaea-desktop.pkg` — signed Developer ID package awaiting manual notarization/stapling.
- `deploy_mac/Standalone/Pangaea-desktop-notarized.pkg` — output of the manual notarization/stapling procedure; generated after Apple accepts the submission and all final checks pass.

The four identity names and Team ID are configurable CMake cache values. Private keys and credentials remain local and must never be committed. See the [Standalone notarization guide](../deploy_mac/Standalone/manual_notarization.md) for Apple submission, ticket stapling, and Gatekeeper checks.

## Validation status

Owner-reported evidence (2026-12-16): the Debug build completed successfully. A subsequent Release build completed the configured macOS pipeline, including universal-architecture and macOS 11 compatibility checks, App Store signing/package creation, and Developer ID Standalone signing/package creation. The earlier helper signing failures were traced to the helper bundle layout, the deep re-signing order, and a verifier counting lines instead of individual plist key tags; these were corrected in source before the successful Release report.

The successful build does not establish that the Standalone package has been notarized, stapled, installed, or assessed by Gatekeeper. Those steps remain manual and must be completed using [manual_notarization.md](../deploy_mac/Standalone/manual_notarization.md). The Release log also reported unresolved Qt Mimer SQL plugin dependency messages and App Store-incompatible ODBC/PostgreSQL plugins. Their impact on required application functionality still needs investigation; do not treat the warnings as resolved merely because packaging completed.
