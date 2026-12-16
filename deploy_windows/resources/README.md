# Windows installer resources

This directory contains resources used by the Inno Setup installer.

The x64 Microsoft Visual C++ Redistributable must be committed here as `vc_redist.x64.exe`.

CMake and the Inno Setup template reference this file directly. It is embedded in the installer as a temporary file and is not copied into the application's Release staging directory.

Installer artwork, including `pangaea_amt.ico` and `logo.bmp`, also lives in this directory.
