# Local build resources

Place the Microsoft Visual C++ x64 Redistributable installer here as:

`vc_redist.x64.exe`

The file is a local Windows Release packaging prerequisite. It is intentionally not committed to the repository; `.gitignore` excludes it. The Inno Setup installer embeds it directly from this directory, while all generated application files and the installer itself are written under the selected CMake build directory's `bin/` folder.

You may alternatively set the CMake cache variable `PANGAEA_VC_REDIST_PATH` to another absolute path, but the file must retain the name `vc_redist.x64.exe`.
