# Engineering handoff

> Owner platform and engineering constraints are recorded in `AGENTS.md` and `docs/`. This file describes the current work status and next action.

**Updated:** 2026-12-16  
**Integration branch:** `dev`  
**Active topic branch:** `feature/macos-clean-build`  
**Base:** `dev` at `2b21fe54291f521f8a1ca00d49de5f0f5977f983`

## Current status

- Owner-confirmed product targets: macOS, Windows, Linux, Android, and iOS.
- macOS 11 is required; Qt 6.7.3 compatibility is preferred where small localized code differences suffice.
- Qt 6.12.1 is the current baseline on platforms other than macOS; mobile Qt versions may be raised to meet store requirements.
- Android distribution is ARM-only through Google Play, targeting `armeabi-v7a` and `arm64-v8a`.
- Backend regression testing is required across all target platforms. The inspected baseline still has root backend-test integration commented out.
- The `Connections thread` exists but is currently unused.
- The Mock worker thread must exist only while a Mock device is connected and must remain independent of the backend command-processing loop.
- macOS release signing/notarization and desktop packaging are configured to follow the current EgoApp process; see [macOS build and release](docs/macOS_BUILD.md).
- The desktop version is now `1.1.2612` (mobile version unchanged). The macOS `.icns` workaround from EgoApp is configured: CMake explicitly copies `pangaea.icns` into `Contents/Resources` for Debug and Release. This source change still needs confirmation in the next owner-side Mac build; see [macOS build and release](docs/macOS_BUILD.md).
- macOS Task 1 source preparation is in progress on `feature/macos-clean-build`. The Release pipeline configures Qt deployment, universal/minimum-OS checks, App Store signing/package, and Developer ID + Hardened Runtime Standalone signing/package. IrConverter follows EgoApp’s WavConverter pattern as a plain executable in `Contents/MacOS`, sharing the main app’s Qt deployment. Manual notarization/stapling instructions are documented in [the Standalone notarization guide](deploy_mac/Standalone/manual_notarization.md).
- Owner-reported macOS validation (2026-12-16): Debug succeeded. Release completed the configured packaging pipeline, including universal-architecture and macOS 11 compatibility checks and creation of both App Store and Developer ID Standalone signed packages. The previous helper signing/check failures were corrected before this successful Release report. Manual Standalone notarization, stapling, package installation, Gatekeeper assessment, and runtime verification remain outstanding. Qt Mimer SQL plugin dependency messages also remain under investigation; ODBC/PostgreSQL plugins are skipped in App Store mode.
- No successful notarization, stapling, package installation, Gatekeeper validation, or runtime verification is established. Other platform builds remain unvalidated.

## Current priority: Task 1 — clean-checkout builds on all five platforms

See [docs/ROADMAP.md](docs/ROADMAP.md) for the complete task breakdown and acceptance criteria.

The agreed workflow is to work on each platform in its own short-lived branch created from `dev`. After the platform passes its Debug and Release acceptance checks, merge it into `dev` and repeat the validation from a fresh checkout of the integrated `dev`. The overall task is complete only when this is true for all five platforms.

| Platform | Build environment | Qt | Required Release result |
|---|---|---:|---|
| macOS | Apple Silicon Mac | 6.7.3 | Universal arm64 + x86_64 app and bundled dynamic libraries; inspect every Mach-O; Developer ID, Hardened Runtime, notarization, stapling, and EgoApp-equivalent packages |
| Windows | Windows 10 1809 PC | 6.12.1 | EgoApp-equivalent deployment and Inno Setup installer; no signing |
| Linux | Ubuntu 24.04 PC | 6.12.1 | EgoApp-equivalent dependency preparation and all current package formats; no signing |
| Android | Ubuntu 24.04 PC | 6.12.1 | One signed AAB containing armeabi-v7a and arm64-v8a; no separate APKs |
| iOS | Same Apple Silicon Mac with Xcode | 6.12.1 | Signed Xcode Archive, exported distribution package, and Markdown App Store Connect upload instructions |

Debug means compile, launch, and verify that the application is usable for debugging. Release means compile, complete required signing, produce the agreed package/archive, and verify the resulting artifact. Debug signing and distribution packaging are not required.

### Scope boundaries

- CI implementation is not part of this task.
- Automated upload/publication to Google Play or App Store Connect is not part of this task.
- Android's agreed endpoint is the verified signed AAB, ready for the existing manual release process.
- iOS's agreed endpoint is the verified signed archive/export and a Markdown guide for the manual App Store Connect upload.
- Signing credentials, certificates' private keys, provisioning secrets, and tokens must remain local and must never be committed.

## Other known refactoring work

1. Inspect and improve the Mock worker connect/disconnect/shutdown lifecycle while preserving independent execution.
2. Restore backend test integration and establish a practical cross-platform backend test matrix.
3. Review whether the unused `Connections thread` should be removed or assigned a justified responsibility.

Unresolved owner decisions and investigations remain tracked in [OPEN_QUESTIONS.md](docs/OPEN_QUESTIONS.md).

## Validation status

The owner reports successful macOS Debug and Release builds on the designated Mac. Release produced the configured signed App Store and Developer ID Standalone packages after passing universal-architecture and macOS 11 compatibility checks. The Standalone notarization/stapling workflow and subsequent install, Gatekeeper, and runtime checks remain outstanding. Windows, Linux, Android, and iOS clean-checkout acceptance remain outstanding.
