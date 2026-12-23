# AI context

This is a short entry point for coding agents, not a complete architecture manual or work log.

## Read in this order

1. [`AGENTS.md`](../AGENTS.md) — mandatory engineering and repository rules.
2. [`HANDOFF.md`](../HANDOFF.md) — current project phase and owner-confirmed status.
3. [Documentation index](README.md) — concise architecture, platform, and open-question notes.
4. Source code, tests, build files, and relevant Git history — authoritative for current implementation.

## Project summary

PangaeaApps is a Qt 6 / C++17 / QML application suite for macOS, Windows, Linux, Android, and iOS. It contains a backend for device communication and device-domain behavior, desktop and mobile frontends, and Offline/Mock Device implementations.

## Confirmed owner constraints

- Desktop targets are macOS, Windows, and Linux; mobile targets are Android and iOS.
- macOS 11 is currently required. Qt 6.7.3 compatibility is preferred on macOS when it can be maintained with small, localized changes.
- Qt 6.12.1 is the current baseline on platforms other than macOS. Mobile Qt versions may be raised to meet store requirements.
- Android Google Play Release packages contain `armeabi-v7a` and `arm64-v8a`; the minimum SDK is 28. Debug builds use the ABI of the selected Qt Android Kit.
- The iOS deployment target is supplied by the selected Qt iOS toolchain.
- The Offline/Mock Device has a dedicated worker execution context only while a Mock device is connected. It must remain independent of the backend command-processing loop.
- Firmware repositories: [CP100FX](https://github.com/DIME-TILL-DEATH/pangaea_cp100fx), [CP16](https://github.com/DIME-TILL-DEATH/CP16), [CP100 Modern](https://github.com/DIME-TILL-DEATH/CP100_modern), and [Ultima U2](https://github.com/DIME-TILL-DEATH/ultima_u2_src). Legacy firmware is not publicly available; request it from the owner when needed.

## Testing direction

Automated tests are the primary verification method. Add focused tests during refactoring and perform deep testing after the refactoring, aiming for the broadest meaningful automated coverage across platforms. Prefer C++ integration tests and faithful Mock-device scenarios. Manual checks should be limited mainly to visual correspondence and real-device behavior that Mock devices cannot cover.

## Source layout

See [ARCHITECTURE.md](ARCHITECTURE.md). Avoid copying detailed class inventories into this entry point.
