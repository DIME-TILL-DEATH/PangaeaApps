# Platform support

This page records owner-confirmed product targets and durable compatibility constraints. It is not a build guide or a record of completed platform acceptance.

| Platform | Product target | Confirmed constraints |
|---|---|---|
| macOS | Yes | macOS 11 minimum; prefer Qt 6.7.3 compatibility where feasible with small, localized changes. |
| Windows | Yes | Desktop target. Minimum supported end-user Windows version and architecture remain to be confirmed. |
| Linux | Yes | Desktop target. Supported distributions, versions, and architectures remain to be confirmed. |
| Android | Yes | Minimum SDK 28. Google Play Release packages contain `armeabi-v7a` and `arm64-v8a`; Debug uses the selected Qt Android Kit ABI. |
| iOS | Yes | Deployment target is inherited from the selected Qt iOS toolchain. |

## Qt policy

- Qt 6.12.1 is the current baseline on platforms other than macOS.
- Retain macOS compatibility with Qt 6.7.3 where feasible through small, localized source differences.
- Mobile Qt versions may be raised to satisfy Google Play and App Store requirements.
- Raise compatibility trade-offs for explicit owner decisions rather than spreading broad workarounds through the codebase.

## Validation policy

A configured CMake branch, successful compile, or deployment script is not proof of runtime support. Record build, automated-test, and physical-device evidence separately when validation is undertaken.

Automated tests are the primary verification method and should cover all practical target platforms. Maximize meaningful integration coverage through faithful Mock devices. Manual hardware checks are reserved for transport, firmware, or device behavior that Mock devices cannot represent. Visual correspondence remains a manual check.

The exact Android/iOS backend test execution matrix remains an open implementation question; see [OPEN_QUESTIONS.md](OPEN_QUESTIONS.md).
