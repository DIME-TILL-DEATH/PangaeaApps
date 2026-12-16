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

The VC++ redistributable is a local build prerequisite, not a tracked repository binary. Copy it from the corresponding EgoApp local deployment payload or obtain the matching x64 installer separately, then place it at `resources/vc_redist.x64.exe`. The Inno Setup script embeds it directly from this persistent resource location; it is never copied into the generated application staging directory. Alternatively, pass its absolute path through `PANGAEA_VC_REDIST_PATH`; the file must still be named `vc_redist.x64.exe`.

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
Copy-Item "C:/path/to/vc_redist.x64.exe" "resources/vc_redist.x64.exe"
```

The generated application payload and installer are kept under `build/bin`. To discard only those generated artifacts without touching local resources or CMake's intermediate build files, remove that directory before rebuilding:

```powershell
Remove-Item -Recurse -Force "build/bin" -ErrorAction SilentlyContinue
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
- `IrConverter.exe` and its Qt/QML runtime dependencies.
- `WavConverterLib.dll`.
- Application documentation.
- The x64 VC++ redistributable is read directly from `resources/vc_redist.x64.exe` and embedded as an Inno Setup temporary file; it is not copied into `build/bin/release`.

The build runs `windeployqt` for both executables and invokes Inno Setup to create the installer under `build/bin`. The installer checks the installed VC++ runtime and installs the bundled redistributable only when the required runtime is missing. It does not install a second copy when a sufficiently recent runtime is already present.

## Validation status

The owner has confirmed that the original Windows clean Debug/Release and installer acceptance flow succeeds on the designated Windows PC. The following focused checks are required for the revised output layout before this follow-up change is merged:

- [ ] Debug configuration and launch remain successful.
- [ ] Release build stages both executables, deployed Qt/QML dependencies, the converter DLL, and documentation under `build/bin/release`.
- [ ] The generated Inno Setup script is located in `build/bin` and resolves the tracked installer artwork.
- [ ] Inno Setup produces the installer under `build/bin`.
- [ ] The installer embeds the redistributable from `resources/vc_redist.x64.exe`, without adding it to the application payload.
- [ ] Installation and application launch succeed on Windows 10 version 1809.
- [ ] Removing `build/bin` and rebuilding recreates the complete Release payload and installer without affecting `resources/vc_redist.x64.exe`.

The original Task 1.2 acceptance is owner-confirmed complete. Do not merge this output-layout follow-up until the focused checks above have passed.
