# PangaeaApps macOS build and release

macOS builds use an Apple Silicon Mac, Qt 6.7.3, Xcode Command Line Tools, and macOS 11.0 as the deployment target. Release packaging creates both the App Store package and the Developer ID Standalone package. Standalone notarization/stapling is manual; see [manual_notarization.md](../deploy_mac/Standalone/manual_notarization.md).

## Prerequisites

- CMake 3.21.1 or newer and Ninja.
- Qt 6.7.3 macOS kit, including all project-required Qt components.
- Xcode Command Line Tools.
- For Release: `macdeployqt`, `lipo`, `codesign`, `ditto`, `productbuild`, `pkgbuild`, `pkgutil`, and AMT signing identities in the local Keychain. CMake resolves the required Apple deployment/signing tools at configure time.

The root CMake configuration sets `CMAKE_OSX_ARCHITECTURES=arm64;x86_64` and `CMAKE_OSX_DEPLOYMENT_TARGET=11.0` before compiler detection and pins Qt 6.7.3. The converter helper is bundled as `Contents/Helpers/IrConverter.app`; the frontend launches it through Launch Services. Both app bundles declare macOS 11.0 as their minimum.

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

1. Deploys Qt dependencies for Pangaea and IrConverter using `macdeployqt`.
2. Assembles the outer Pangaea app with the nested IrConverter app under `Contents/Helpers`, then signs the helper before signing the outer app.
3. Checks every Mach-O file in the complete bundle for both `arm64` and `x86_64`.
4. Checks nested app metadata and Mach-O load commands for macOS 11.0 compatibility.
5. Creates the App Store bundle, signs it with Apple Distribution, and creates the signed installer using 3rd Party Mac Developer Installer.
6. Signs the Standalone bundle with Developer ID Application, Hardened Runtime, and secure timestamps; creates the installer signed with Developer ID Installer.
7. Verifies both app signatures, App Sandbox/Hardened Runtime properties, and exact installer signing identities.

Artifacts:

- `deploy_mac/AppStore/Pangaea-desktop.pkg` — signed App Store installer for the App Store Connect handoff.
- `deploy_mac/Standalone/Pangaea-desktop.pkg` — signed Developer ID package awaiting manual notarization/stapling.

The four identity names and Team ID are configurable CMake cache values. Private keys and credentials remain local and must never be committed. See the [Standalone notarization guide](../deploy_mac/Standalone/manual_notarization.md) for Apple submission, ticket stapling, and Gatekeeper checks.

## Validation status

Owner-reported evidence (2026-12-16): the Debug build completed successfully. The Release build completed universal-architecture and macOS 11 compatibility checks, then failed during App Store signing because the nested helper app was located under `Contents/MacOS` and `codesign` reported an ambiguous bundle format. The source now places the helper under `Contents/Helpers` and signs it before the outer app; this correction still requires a fresh Release build and signing verification on the designated Mac.

The Release log also reported unresolved Qt Mimer SQL plugin dependencies and App Store-incompatible ODBC/PostgreSQL plugins. Those messages did not stop the reported build before the signing failure, but the deployed SQL plugin set still needs inspection. No successful Release package, installation, notarization, stapling, or Gatekeeper assessment is claimed.
