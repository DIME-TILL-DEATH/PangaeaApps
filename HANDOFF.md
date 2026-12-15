# Engineering handoff

> Owner platform and engineering constraints are recorded in `AGENTS.md` and `docs/`. This file describes the current work status and next action.

**Updated:** 2026-12-16  
**Integration branch:** `dev`  
**Active topic branch:** `fix/qt67-qml-compatibility`  
**Base:** `dev` at `dd9d102c34970861835ece65abbe705a7f78a9d4`

## Current status

- Owner-confirmed product targets: macOS, Windows, Linux, Android, and iOS.
- macOS 11 is required; Qt 6.7.3 compatibility is preferred where small localized code differences suffice.
- Qt 6.12.1 is the current baseline on platforms other than macOS; mobile Qt versions may be raised to meet store requirements.
- Android distribution is ARM-only through Google Play, targeting `armeabi-v7a` and `arm64-v8a`.
- Backend regression testing is required across all target platforms. The inspected baseline still has root backend-test integration commented out.
- The `Connections thread` exists but is currently unused.
- The Mock worker thread must exist only while a Mock device is connected and must remain independent of the backend command-processing loop.
- macOS release signing/notarization and desktop packaging are configured to follow the current EgoApp process; see [macOS build and release](docs/macOS_BUILD.md).
- Desktop application version: `1.1.2612` (mobile version unchanged). The Qt 6.7.3 `.icns` workaround from EgoApp explicitly copies `pangaea.icns` into `Contents/Resources` for Debug and Release; the owner confirms the icon is present in the final package.
- macOS Task 1 acceptance is complete on the designated Apple Silicon Mac. The Release pipeline includes Qt deployment, universal/minimum-OS checks, App Store signing/package, and Developer ID + Hardened Runtime Standalone signing/package. IrConverter follows EgoApp’s WavConverter pattern as a plain executable in `Contents/MacOS`, sharing the main app’s Qt deployment. The Standalone notarization/stapling procedure is documented in [the guide](deploy_mac/Standalone/manual_notarization.md).
- Owner-reported macOS validation (2026-12-16): Debug build and launch, Release build, universal architecture and macOS 11 checks, both signed package types, signing verification, notarization (`Accepted`), stapling, package/Gatekeeper checks, installation, runtime verification, and final icon presence all passed. See [macOS build and release](docs/macOS_BUILD.md).
- Remaining Task 1 platforms: Windows, Linux, Android, and iOS. macOS must be revalidated from a clean checkout of integrated `dev` after this branch is squash-merged.

## Current priority: Qt 6.7.3 desktop QML compatibility

A CP100FX Mock-device startup failure was traced to `MouseArea.focusPolicy` being used in `ModulesFX/BaseModule.qml` while that file imported `QtQuick 2.15`. `Item.focusPolicy` was introduced in Qt 6.7, but the versioned QtQuick 2.15 import does not expose it. The import is now versionless and the focus policy is retained. Related MouseArea focus-policy uses were reviewed; QtQuick Controls `Dial` and ComboBox focus-policy uses are separate valid cases. See [Qt/QML compatibility](docs/QML_QT_COMPATIBILITY.md).

A source-level search was also made for selected Qt APIs introduced after 6.7; no hits were found for `delegateModelAccess`, `safeAreaMargins`, `popupType`, `mutabilityGroup`, `font.variableAxes`, `Accessible.announce`, `accessibleIdentifier`, or `focusReason`. This is a targeted static check, not a complete qmllint or runtime validation. Build with Qt 6.7.3, run qmllint, and retest CP100FX Mock before merging.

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

The owner confirms complete macOS Debug/Release and distribution acceptance on the designated Mac, including notarization, stapling, package/Gatekeeper checks, installation, runtime verification, and icon presence. The feature branch is ready for squash merge into `dev`; repeat macOS validation from a clean checkout of integrated `dev` after merge. Windows, Linux, Android, and iOS clean-checkout acceptance remain outstanding.
