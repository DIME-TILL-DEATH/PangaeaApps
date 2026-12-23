# PangaeaApps

PangaeaApps is a Qt 6 / C++17 and QML application suite for AMT Pangaea device families. It contains desktop and mobile frontends, device-domain logic, communication interfaces, and Offline/Mock Device implementations.

The product targets macOS, Windows, Linux, Android, and iOS. Android and iOS are distributed through their respective stores. The repository is entering an active refactoring phase; current source code and confirmed owner constraints are authoritative.

## Source layout

- `PangaeaBackend/` — device/domain logic, protocol handling, transport interfaces, models, modules, utilities, mock devices, and backend threading.
- `PangaeaFrontend/` — Qt Quick/QML application, desktop and mobile presentation, UI-facing C++ facades, translations, manuals, and firmware resources.
- `tests/Backend/` — backend Qt Test sources.
- `tests/AudioConverter/` — focused audio conversion tests.
- `deploy_*/` — platform packaging inputs and deployment assets.

## Product and toolchain constraints

- **macOS:** macOS 11 is the current minimum; prefer Qt 6.7.3 compatibility where feasible with small, localized changes.
- **Windows and Linux:** desktop product targets; minimum supported end-user OS/distribution baselines remain to be confirmed.
- **Android:** minimum SDK 28; Google Play Release packages target `armeabi-v7a` and `arm64-v8a`. Debug uses the selected Qt Android Kit ABI.
- **iOS:** the deployment target is supplied by the selected Qt iOS toolchain.
- **Qt:** 6.12.1 is the current baseline except for the macOS compatibility target above.

These are product policies and source-level constraints, not claims that every target has passed a current build or runtime acceptance.

## Engineering guidance

Start with [AGENTS.md](AGENTS.md), then [docs/AI_CONTEXT.md](docs/AI_CONTEXT.md). The [documentation index](docs/README.md) links to the concise architecture, platform, and open-question notes.

Automated tests are the primary verification method. During refactoring, add focused tests with code changes; after refactoring, maximize automated coverage, including integration through faithful Mock devices. Manual checks should focus on visual correspondence and real hardware behavior that mocks cannot cover.

## License

See [LICENSE.md](LICENSE.md).
