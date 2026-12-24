# Automated testing and CI

## CI triggers
The Project CI workflow runs the complete registered CTest suite on the desktop matrix:

- **Push:** every push to `refactoring/**`.
- **Pull request:** PRs targeting `dev` from branches outside `refactoring/**`.
- **Refactoring PRs:** their source branches are checked by the push trigger; the PR event is skipped to avoid duplicate runs.
- **Manual:** `workflow_dispatch` remains available in GitHub Actions.

The workflow matrix is Ubuntu 22.04 with Qt 6.12.1, macOS 15 Intel with Qt 6.7.3, and Windows Server 2022 with Qt 6.12.1. The macOS version preserves the project's Qt 6.7.3 compatibility requirement.

## What CI builds and runs
CI configures the root project with `BUILD_BACKEND_TESTS=ON` and `PANGAEA_BUILD_AUDIO_CONVERTER_TESTS=ON`, builds the application and test targets, then runs `ctest --output-on-failure --verbose`.

The model and utility test targets link the production `PangaeaBackend` library, inheriting its public include paths and Qt dependencies instead of compiling duplicate source copies. Model tests exercise the current model APIs and verify row counts, role exposure, data retrieval, list updates, and invalid-index handling.

Utility regression tests exercise the production parser and logger. Masked-parser fixtures must describe a complete mask, including the byte following an `X` marker. The logger restores the previously installed Qt message handler when its active instance is destroyed, preventing the global handler from retaining a dangling object pointer between tests.

The active CTest suites are:

| Area | CTest targets |
|---|---|
| Core and interfaces | `TestInterfaceManager`, `TestCore`, `TestOfflineInterface` |
| Modules | `TestAbstractModule` |
| Models | `TestPresetListModel`, `TestDevicesListModel`, `TestModulesListModel`, `TestFileBrowserModel` |
| Utilities | `TestParser`, `TestLogger` |
| Audio conversion | `TestAudioIrConverter` |

The obsolete `tests/Backend/device` suite has been removed. Its active DeviceParameter test contained vacuous assertions (for example, checking that a boolean is either true or false), while the other legacy device test sources were disabled or relied on placeholder assertions. They did not provide meaningful regression coverage and are not represented as executed tests.

The workflow uploads configure, build, and test logs for each platform. A successful configure or build is not a test pass; the CTest result is the test evidence.

## Platform scope and limitations
This workflow currently validates desktop CI environments (Linux, macOS, Windows). Android and iOS backend test execution remain subject to the platform-matrix investigation tracked by Q-06 in `OPEN_QUESTIONS.md`. Mock-device tests do not validate physical transport, firmware, or hardware behavior.
