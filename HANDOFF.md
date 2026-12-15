# Engineering handoff

> Owner platform and engineering constraints have been incorporated into the initial agent documentation. Permanent rules live in `AGENTS.md`; concise project context and architecture live in `docs/`.

**Updated:** 2026-12-15  
**Branch:** `dev` (integration); `main` is the default release branch  
**Previous documentation commit:** `a6597c2d43ef2c02c3ff7d2f0ead99467da2ef45`

## Current status

- Owner-confirmed product targets: macOS, Windows, Linux, Android, and iOS.
- macOS 11 is required; Qt 6.7.3 compatibility is preferred where small localized code differences suffice.
- Qt 6.12.1 is the current baseline elsewhere; mobile Qt versions may be raised to meet store requirements.
- Android distribution is ARM-only through Google Play; iOS distribution is through the App Store.
- Backend regression testing is required across all target platforms. The inspected baseline still has root backend-test integration commented out.
- The `Connections thread` exists but is currently unused.
- The Mock worker thread must exist only while a Mock device is connected and must remain independent of the backend command-processing loop.
- Owner-provided firmware repositories and the legacy-firmware availability constraint are recorded in `AGENTS.md` and `docs/OPEN_QUESTIONS.md`.
- macOS packaging/notarization should be aligned with EgoApp. Android/iOS release flows currently include manual final steps.

## Remaining decisions and implementation investigations

See [OPEN_QUESTIONS.md](docs/OPEN_QUESTIONS.md). The main remaining items are desktop OS baselines, iOS minimum OS/device range, unused connections-thread disposition, mock-worker failure semantics, practical cross-platform backend test execution, and release automation details.

## Recommended first refactoring milestones

1. Inspect EgoApp's current macOS build/signing/notarization/package workflow and port/adapt it as a coherent release-pipeline change.
2. Design and implement safe Mock worker connect/disconnect/shutdown lifecycle while preserving independent execution.
3. Restore backend test integration and establish a cross-platform test matrix, including desktop/mobile regression gates.
4. Review whether the unused `Connections thread` should be removed or assigned a justified responsibility.

## Validation status

This documentation update is based on owner clarification and review of the existing documentation baseline. No source code was changed. No builds, automated tests, package generation, signing, notarization, store upload, or runtime validation were performed.
