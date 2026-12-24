# Automated testing and CI

## CI triggers

The `Project CI` workflow runs the complete registered CTest suite on the desktop matrix:

- **Push:** every push to `refactoring/**`.
- **Pull request:** PRs targeting `dev` from branches outside `refactoring/**`.
- **Refactoring PRs:** their source branches are checked by the push trigger; the PR event is skipped to avoid duplicate runs.
- **Manual:** `workflow_dispatch` remains available in GitHub Actions.

The workflow matrix is Ubuntu 22.04 with Qt 6.12.1, macOS 15 Intel with Qt 6.7.3, and Windows Server 2022 with Qt 6.12.1. The macOS version preserves the project's Qt 6.7.3 compatibility requirement.

## What CI builds and runs

CI configures the root project with `BUILD_BACKEND_TESTS=ON` and `PANGAEA_BUILD_AUDIO_CONVERTER_TESTS=ON`, builds the application and test targets, then runs `ctest --output-on-failure --verbose`.

The backend CTest registration includes these maintained suites:

| Area | CTest targets |
|---|---|
| Core and interfaces | `TestInterfaceManager`, `TestCore`, `TestOfflineInterface` |
| Device | `TestDeviceParameter` |
| Modules | `TestAbstractModule` |
| Models | `TestPresetListModel`, `TestDevicesListModel`, `TestModulesListModel`, `TestFileBrowserModel` |
| Utilities | `TestParser`, `TestLogger` |
| Audio conversion | `TestAudioIrConverter` |

The workflow uploads configure, build, and test logs for each platform. A successful configure or build is not a test pass; the CTest result is the test evidence.

## Platform scope and limitations

This workflow currently validates desktop CI environments (Linux, macOS, Windows). Android and iOS backend test execution remain subject to the platform-matrix investigation tracked by Q-06 in `OPEN_QUESTIONS.md`. Mock-device tests do not validate physical transport, firmware, or hardware behavior.

Some legacy test source files in `tests/Backend/device` remain commented out in that directory's CMake configuration; they are not registered with CTest and are therefore not represented as executed by this workflow.
