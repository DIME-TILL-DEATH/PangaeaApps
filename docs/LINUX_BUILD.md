# Linux build and release

This guide describes the agreed clean-checkout build on Ubuntu 24.04 with Qt 6.12.1. A successful configure or compile is not sufficient for platform acceptance; launch, packaging, installation, and artifact checks are required and must be recorded in [the roadmap](ROADMAP.md).

## Build environment

The root CMake configuration loads both Qt Core and Qt Qml before checking and enabling QTP0001 and QTP0004. Loading Qt Core alone does not define the QML policy availability variables, so the policy checks would be skipped and Qt would continue to emit policy warnings. QTP0001 places QML module resources under the standard `:/qt/qml/` prefix; QTP0004 generates redirecting `qmldir` files for module subdirectories containing QML files. Both policies are enabled only when supported by the selected Qt version. Linux also discovers the Bluetooth and SerialPort imported targets at the root CMake scope so they are visible during frontend dependency finalization.

After the latest owner-side configure run on Ubuntu 24.04 / Qt 6.12.1, the earlier QTP0001/QTP0004 and missing Qt Bluetooth/SerialPort imported-target warnings are no longer reported; only QML type-metadata (`.qmltypes`) warnings remain. The owner also confirms successful Debug and Release builds and successful generation of both Release package files in `deploy_linux/artifacts`. The exact remaining `.qmltypes` diagnostics have not yet been provided or diagnosed, so this guide does not classify them as harmless. Qt Creator can report missing generated type metadata when its QML Language Server is pointed at a build configuration whose generated metadata is absent or stale; verify the exact diagnostic and configured import paths before changing CMake or suppressing it.

- Host: Ubuntu 24.04 x86_64.
- Qt: 6.12.1, Desktop GCC kit matching the host architecture (the example path below uses the GCC 64-bit kit).
- Compiler: the Ubuntu GCC toolchain.
- CMake: 3.21.1 or newer.
- Ninja, Git, tar, dpkg, and dpkg-deb.
- CQtDeployer available as the `cqtdeployer` command.
- Qt modules used by the project: Core, Gui, Qml, Quick, QuickControls2, Svg, Network, Positioning, Bluetooth, SerialPort, Concurrent, and LinguistTools. Install the matching Qt 6.12.1 desktop modules and QML runtime modules through the Qt Maintenance Tool.

Install the build and packaging tools:

```bash
sudo apt update
sudo apt install build-essential cmake ninja-build git pkg-config dpkg-dev tar snapd
```

Install CQtDeployer using its supported Ubuntu distribution method. For the Snap package:

```bash
sudo snap install cqtdeployer
sudo snap connect cqtdeployer:process-control
sudo snap connect cqtdeployer:removable-media
sudo snap connect cqtdeployer:system-backup
```

CQtDeployer is a third-party deployment utility, not an official Qt tool. Its Snap confinement may prevent access to system libraries until the required interfaces are connected. See the [CQtDeployer documentation](https://wiki.qt.io/CQtDeployer).

Install Qt 6.12.1 Desktop GCC 64-bit with the Qt Maintenance Tool. Adjust `QT_ROOT` below to the actual installation path; do not assume that the Qt installer used the default directory.

## Clean Debug build

Start with a fresh checkout of the working branch:

```bash
git clone https://github.com/DIME-TILL-DEATH/PangaeaApps.git
cd PangaeaApps
git checkout feature/linux-clean-build

QT_ROOT="$HOME/Qt/6.12.1/gcc_64"
test -x "$QT_ROOT/bin/qt-cmake"
test -x "$QT_ROOT/bin/qmake"

"$QT_ROOT/bin/qt-cmake" \
    -S . -B build-linux-debug -GNinja \
    -DCMAKE_BUILD_TYPE=Debug

cmake --build build-linux-debug --parallel
```

Launch the Debug executable from the build tree:

```bash
./build-linux-debug/PangaeaFrontend/Pangaea-desktop
```

Verify that the UI starts and is usable for debugging on Ubuntu. Check the relevant device/USB access on the designated host; a successful compile alone does not satisfy Debug acceptance.

## Clean Release build and packages

Configure a separate clean Release tree. Release packaging is enabled by default and requires CQtDeployer, qmake from the selected Qt installation, `tar`, and `dpkg-deb`.

```bash
"$QT_ROOT/bin/qt-cmake" \
    -S . -B build-linux-release -GNinja \
    -DCMAKE_BUILD_TYPE=Release \
    -DPANGAEA_ENABLE_LINUX_RELEASE_PACKAGING:BOOL=ON

cmake --build build-linux-release --parallel
```

The Linux root configuration also makes the Qt Bluetooth and SerialPort imported targets visible to the frontend finalizer. These are required backend dependencies, not optional warnings to suppress.

The current pre-Task-2 Release post-build step deploys `Pangaea-desktop` and `IrConverter` in two CQtDeployer passes, following the current EgoApp Linux deployment pattern. Task 2 removes the standalone converter, converter library, and SoX runtime files; the final package must contain none of them. CQtDeployer generates the main application's `Pangaea-desktop.sh` launcher by default; do not pass `-runScript Pangaea-desktop.sh`, because `-runScript` selects a custom script source file rather than the generated launcher's name. The converter is deployed without creating a second launcher or shortcut. Both passes use the Qt 6.12.1 kit selected for the build. The converter library, Linux SoX library, and staged `libxcb-cursor.so.0` are included in the application library directory.

All disposable staging remains under the selected build directory: `linux-deploy/` contains the deployed application and Debian package assembly, while `linux-deploy-control/` contains the configured Debian control file. Only the two final distributables are written to the source-side `deploy_linux/artifacts/` directory. This keeps `deploy_linux` limited to tracked deployment resources plus the dedicated final-artifact folder. The artifacts directory is created automatically by the Release build.

The build produces both existing distribution formats under `deploy_linux/artifacts/`:

- `AMT_PANGAEA_DESK_APP_(LINUX)_(1.1.2612).tar.gz`
- `AMT_PANGAEA_DESK_APP_(LINUX)_(1.1.2612).deb`

The version in the filenames follows the current desktop project version. The Debian package architecture is derived from `CMAKE_SYSTEM_PROCESSOR`: `x86_64` maps to `amd64`, and `aarch64` maps to `arm64`. Other processor architectures fail configuration rather than receiving a misleading package label. This reflects the current packaging implementation, not a declaration of the product's complete Linux support policy.

To compile Release without creating distribution packages, configure with `-DPANGAEA_ENABLE_LINUX_RELEASE_PACKAGING:BOOL=OFF`. This is useful for local build diagnosis but does not satisfy Release packaging acceptance.

## Artifact checks and installation

Inspect both package formats before installation:

```bash
tar -tzf deploy_linux/artifacts/AMT_PANGAEA_DESK_APP_\(LINUX\)_\(1.1.2612\).tar.gz | head
dpkg-deb --info deploy_linux/artifacts/AMT_PANGAEA_DESK_APP_\(LINUX\)_\(1.1.2612\).deb
dpkg-deb --contents deploy_linux/artifacts/AMT_PANGAEA_DESK_APP_\(LINUX\)_\(1.1.2612\).deb
```

Install the Debian package and launch the installed application:

```bash
sudo apt install ./deploy_linux/artifacts/AMT_PANGAEA_DESK_APP_\(LINUX\)_\(1.1.2612\).deb
```

For historical pre-Task-2 builds, the converter launch check used `IrConverter`. After Task 2, verify in-app conversion from the installed package and explicitly inspect that no `IrConverter`, converter library, or SoX files are packaged. Also verify the tar.gz by extracting it to a temporary directory and launching its generated application launcher.

For USB serial-port access, the existing package readme instructs users to join the `dialout` group:

```bash
sudo usermod -aG dialout "$USER"
```

A new login session is required for the group membership to take effect.

## Acceptance record

Record the following in [the roadmap](ROADMAP.md) and [the handoff](../HANDOFF.md) after the designated Ubuntu 24.04 run:

- exact integrated/feature branch and commit SHA;
- Ubuntu release and architecture;
- Qt 6.12.1 kit path, GCC, CMake, and Ninja versions;
- CQtDeployer version and Snap interface connections (if Snap is used);
- exact configure/build commands and complete Debug/Release logs;
- Debug launch and basic UI/device-debug usability result;
- tar.gz contents and extraction/launch result;
- Debian package metadata, architecture, contents, installation, desktop-entry launch, and IR converter launch result.

Linux signing is not required. Do not mark the platform complete until both clean Debug and Release builds, runtime checks, both package formats, and installation/launch checks pass on the designated Ubuntu host. Supported end-user Linux distributions and minimum runtime dependencies remain a separate owner clarification in [OPEN_QUESTIONS.md](OPEN_QUESTIONS.md).
