# PangaeaApps Windows build and release

Windows clean-checkout validation is performed by the owner on a dedicated PC running **Windows 10 version 1809** with **Qt 6.12.1**. The current Release installer target is x64. The build host version is not a declaration of the minimum supported Windows version for end users.

The Windows deployment and installer flow follows the current EgoApp implementation. No executable or installer signing is required.

## Prerequisites

- Windows 10 version 1809 (designated build host).
- Qt 6.12.1 MSVC kit and a matching MSVC compiler environment, including the Qt components required by PangaeaApps.
- CMake 3.21.1 or newer and Ninja (or another generator supported by the selected MSVC toolchain).
- Inno Setup 6, with `ISCC.exe` available on `PATH`.
- Qt's `windeployqt.exe`, available in the selected Qt kit's `bin` directory.
- Microsoft Visual C++ x64 Redistributable installer (`vc_redist.x64.exe`).

Use the Qt kit directory and compiler environment actually installed on the build PC; the path above is an example. Run CMake from the matching x64 MSVC developer environment. The build files also support Visual Studio multi-configuration generators; in that case build with `--config Debug` / `--config Release` and omit `CMAKE_BUILD_TYPE`.

The VC++ redistributable is a local build prerequisite, not a required tracked repository binary. It can be copied from the corresponding EgoApp local deployment payload or supplied separately. Place it at `deploy_windows/release/vc_redist.x64.exe`, or pass its absolute path through `PANGAEA_VC_REDIST_PATH` when configuring the Release build. Use the x64 redistributable matching the application architecture.

## Clean Debug build

From a clean checkout of the working branch:

```powershell
cmake -S . -B build-windows-debug -G Ninja `
  -DCMAKE_BUILD_TYPE=Debug `
  -DCMAKE_PREFIX_PATH="C:/Qt/6.12.1/msvc2022_64" `
  -DPANGAEA_ENABLE_WINDOWS_RELEASE_PACKAGING=OFF

cmake --build build-windows-debug --parallel
```

Launch `build-windows-debug/PangaeaFrontend/Pangaea-desktop.exe` (adjust only if the selected generator places the executable elsewhere). Verify that the application starts, can connect to the available test/mock interface, and is usable under the debugger. Debug builds do not run deployment or create an installer.

## Clean Release build and installer

Make sure the VC++ redistributable is available before configuring. For example:

```powershell
New-Item -ItemType Directory -Force "deploy_windows/release" | Out-Null
Copy-Item "C:/path/to/vc_redist.x64.exe" "deploy_windows/release/vc_redist.x64.exe"
```

Configure and build:

```powershell
cmake -S . -B build-windows-release -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_PREFIX_PATH="C:/Qt/6.12.1/msvc2022_64" `
  -DPANGAEA_ENABLE_WINDOWS_RELEASE_PACKAGING=ON

cmake --build build-windows-release --parallel
```

Alternatively, provide the redistributable from another location:

```powershell
cmake -S . -B build-windows-release -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_PREFIX_PATH="C:/Qt/6.12.1/msvc2022_64" `
  -DPANGAEA_ENABLE_WINDOWS_RELEASE_PACKAGING=ON `
  -DPANGAEA_VC_REDIST_PATH="C:/path/to/vc_redist.x64.exe"
```

The Release build stages these files in `deploy_windows/release`:

- `Pangaea-desktop.exe` and its Qt/QML runtime dependencies.
- `IrConverter.exe` and its Qt/QML runtime dependencies.
- `WavConverterLib.dll`.
- Application documentation.
- The x64 VC++ redistributable, excluded from the installed application payload and embedded as an Inno Setup temporary file.

The build runs `windeployqt` for both executables and invokes Inno Setup to create the installer under `deploy_windows/bin`. The installer checks the installed VC++ runtime and installs the bundled redistributable only when the required runtime is missing. It does not install a second copy when a sufficiently recent runtime is already present.

## Validation checklist

Record the actual tool versions and results in `HANDOFF.md` after the owner-side run.

- [ ] Clean checkout and configure Debug with the documented Qt kit.
- [ ] Debug build succeeds.
- [ ] Debug application launches and is usable under the debugger.
- [ ] Clean checkout and configure Release with the documented Qt kit.
- [ ] Release build succeeds.
- [ ] Both executables have their required Qt/QML dependencies deployed.
- [ ] `WavConverterLib.dll` is present in the Release staging directory.
- [ ] Inno Setup completes and produces an installer in `deploy_windows/bin`.
- [ ] Installer contents include Pangaea, IrConverter, deployed dependencies, and documentation; the VC++ redistributable is embedded for prerequisite installation rather than copied into the app directory.
- [ ] Installation succeeds on Windows 10 version 1809.
- [ ] Installed Pangaea application launches and the IrConverter workflow starts successfully.
- [ ] No signing step is performed or required.

Do not mark Task 1.2 complete until Debug runtime, Release deployment, installer contents, installation, and launch have all been verified on the designated Windows PC.
