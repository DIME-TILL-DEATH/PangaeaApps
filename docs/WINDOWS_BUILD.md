# PangaeaApps Windows build and release

Windows clean-checkout validation is performed by the owner on a dedicated PC running **Windows 10 version 1809** with **Qt 6.12.1**. The current Release installer target is x64. The build host version is not a declaration of the minimum supported Windows version for end users.

The Windows deployment and installer flow follows the current EgoApp implementation. No executable or installer signing is required.

## Prerequisites

- Windows 10 version 1809 (designated build host).
- Qt 6.12.1 MSVC kit and a matching MSVC compiler environment, including the Qt components required by PangaeaApps.
- CMake 3.21.1 or newer and Ninja (or another generator supported by the selected MSVC toolchain).
- Inno Setup 6, with `ISCC.exe` available on `PATH`.
- Qt's `windeployqt.exe`, available in the selected Qt kit's `bin` directory.
- Microsoft Visual C++ x64 Redistributable installer (`deploy_windows/resources/vc_redist.x64.exe`), committed to the repository.

Use the Qt kit directory and compiler environment actually installed on the build PC; the path above is an example. Run CMake from the matching x64 MSVC developer environment. The build files also support Visual Studio multi-configuration generators; in that case build with `--config Debug` / `--config Release` and omit `CMAKE_BUILD_TYPE`.

The VC++ redistributable is a tracked installer resource at `deploy_windows/resources/vc_redist.x64.exe`. Add the x64 installer binary there before configuring a clean Release build. CMake and Inno Setup reference it directly; it is embedded into the installer and never copied into the generated application staging directory. An alternate absolute path can still be supplied through `PANGAEA_VC_REDIST_PATH`, but the repository default is the tracked file.

## Clean Debug build

From a clean checkout of the working branch:

```powershell
cmake -S . -B build-debug -G Ninja `
  -DCMAKE_BUILD_TYPE=Debug `
  -DCMAKE_PREFIX_PATH="C:/Qt/6.12.1/msvc2022_64" `
  -DPANGAEA_ENABLE_WINDOWS_RELEASE_PACKAGING=OFF

cmake --build build-debug --parallel
```

Launch `build-debug/PangaeaFrontend/Pangaea-desktop.exe` (adjust only if the selected generator places the executable elsewhere). Verify that the application starts, can connect to the available test/mock interface, and is usable under the debugger. Debug builds do not run deployment or create an installer.

## Clean Release build and installer

Make sure the VC++ redistributable is available before configuring. For example:

```powershell
# The committed installer resource must exist at:
# deploy_windows/resources/vc_redist.x64.exe
```

The generated application payload is kept under `build/bin/release`; the generated installer script is in `build/bin/installer_script.iss`, and the final installer is written to `deploy_windows/artifacts`. This directory contains the distributable installer only; intermediate application staging and the generated Inno Setup script remain under `build/bin`. To discard only the generated application payload without touching tracked installer resources or CMake's intermediate build files, remove the staging directory before rebuilding:

```powershell
Remove-Item -Recurse -Force "build/bin/release" -ErrorAction SilentlyContinue
```

Configure and build:

```powershell
cmake -S . -B build -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_PREFIX_PATH="C:/Qt/6.12.1/msvc2022_64" `
  -DPANGAEA_ENABLE_WINDOWS_RELEASE_PACKAGING=ON

cmake --build build --parallel
```

Alternatively, provide the redistributable from another location:

```powershell
cmake -S . -B build -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_PREFIX_PATH="C:/Qt/6.12.1/msvc2022_64" `
  -DPANGAEA_ENABLE_WINDOWS_RELEASE_PACKAGING=ON `
  -DPANGAEA_VC_REDIST_PATH="C:/path/to/vc_redist.x64.exe"
```

The Release build stages these files in `build/bin/release`:

- `Pangaea-desktop.exe` and its Qt/QML runtime dependencies.
- `IrConverter.exe` and its Qt/QML runtime dependencies (legacy pre-Task-2 payload; scheduled for removal).
- `WavConverterLib.dll` (legacy pre-Task-2 payload; scheduled for removal).
- Application documentation.
- The x64 VC++ redistributable is read directly from `deploy_windows/resources/vc_redist.x64.exe` and embedded as an Inno Setup temporary file; it is not copied into `build/bin/release`.

The build runs `windeployqt` for both executables and invokes Inno Setup to create the installer under `deploy_windows/artifacts`. The installer checks the installed VC++ runtime and installs the bundled redistributable only when the required runtime is missing. It does not install a second copy when a sufficiently recent runtime is already present.

## Validation status

The owner has confirmed that the original Windows clean Debug/Release and installer acceptance flow succeeds on the designated Windows PC. The following focused checks are required for the revised output layout before this follow-up change is merged:

- [ ] Debug configuration and launch remain successful.
- [ ] Release build stages both executables, deployed Qt/QML dependencies, the converter DLL, and documentation under `build/bin/release`.
- [ ] The generated Inno Setup script is located in `build/bin` and resolves the tracked installer artwork in `deploy_windows/resources`.
- [ ] Inno Setup produces the installer under `deploy_windows/artifacts`.
- [ ] The installer embeds the tracked redistributable from `deploy_windows/resources/vc_redist.x64.exe`, without adding it to the application payload.
- [ ] Installation and application launch succeed on Windows 10 version 1809.
- [ ] Removing `build/bin/release` and rebuilding recreates the complete Release payload and installer under `deploy_windows/artifacts` without affecting tracked files in `deploy_windows/resources`.

The original Task 1.2 acceptance is owner-confirmed complete. Do not merge this output-layout follow-up until the focused checks above have passed.
