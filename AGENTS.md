# Instructions for AI Agents

Before working, read `docs/AI_CONTEXT.md`. For architecture changes, read `docs/ARCHITECTURE.md`; for build or platform changes, read `docs/PLATFORM_SUPPORT.md`; for current project status, read `HANDOFF.md`. Verify every relevant statement against the current source tree and Git history.

## Project stage

This repository is entering an active refactoring phase. Keep the documentation deliberately concise and evidence-based. Do not design or document a future architecture as if it were already implemented. When a behavior or policy cannot be established from source or owner clarification, write **"Developer clarification required."** and record the question in `docs/OPEN_QUESTIONS.md`.

## Engineering priorities

1. Preserve device communication correctness and user/device data.
2. Maintain compatibility with the actual supported hardware and firmware.
3. Preserve thread-affinity and asynchronous execution contracts.
4. Keep platform-specific behavior isolated and explicit.
5. Prefer maintainable, testable boundaries over speculative abstraction.
6. Keep backend regression coverage valid across every target platform.

## Critical mock-device execution boundary

The Offline/Mock Device interface simulates a real device. Its execution must remain independent of the application's backend command-processing loop. Treat the mock device as an independently scheduled worker, not as a synchronous helper or a backend-thread callback.

The mock worker thread must exist only while a Mock device is connected. It may be stopped and destroyed on disconnect and created again on the next Mock connection. The lifecycle implementation must safely handle queued events, QObject affinity, worker-object destruction, thread shutdown, reconnect, and application exit. Do not collapse mock processing into the backend command loop or otherwise make mock progress depend on that loop.

The UART buffer is shared between the interface and mock device and is guarded by a mutex in the current implementation. Re-check ownership and synchronization before changing this code. Preserve asynchronous cross-thread communication.

## Qt and threading

- Respect QObject thread affinity. Do not call thread-affine QObject methods directly across threads unless the API explicitly permits it.
- Use queued signal/slot delivery for cross-thread communication where required.
- Before moving or deleting a QObject, trace its parent, ownership, affinity, pending events, and thread shutdown sequence.
- Do not infer the affinity of an object from the name of its owning class; inspect construction, `moveToThread`, and connections.
- Avoid blocking the UI thread with device/network operations.
- `ThreadController` currently creates a `Connections thread`, but the owner confirms it is not currently used. Do not assign new responsibilities to it or assume objects belong to it without an explicit design decision.

## Device and protocol behavior

- Treat protocol parsing, command ordering, timeouts, retries, firmware handling, and device-specific parameter ranges as compatibility-sensitive.
- Do not invent protocol semantics from class names or UI labels. Trace implementation and, where needed, confirm behavior against device/firmware specifications with the developer.
- Keep mock behavior representative of the real device contract; do not use mocks to silently redefine that contract.
- Firmware source repositories identified by the owner:
  - CP100FX: https://github.com/DIME-TILL-DEATH/pangaea_cp100fx
  - CP16: https://github.com/DIME-TILL-DEATH/CP16
  - CP100 Modern: https://github.com/DIME-TILL-DEATH/CP100_modern
  - Ultima U2: https://github.com/DIME-TILL-DEATH/ultima_u2_src
- Legacy-device firmware is not publicly available. Ask the owner for firmware artifacts if refactoring requires verification against legacy behavior.

## Build and platform changes

- Check root and subdirectory CMake configuration before changing build behavior.
- Keep desktop/mobile source selection and platform-specific dependencies explicit.
- Product targets are macOS, Windows, Linux, Android, and iOS. Android Google Play Release packages contain `armeabi-v7a` and `arm64-v8a`. Debug builds use only the ABI of the Qt Android Kit selected by the developer; x86/x86_64 kits may be used for local debugging.
- Qt baseline is 6.12.1 except macOS, where Qt 6.7.3 compatibility should be retained when feasible through small, localized code differences. Mobile Qt versions may be raised periodically to satisfy Google Play and App Store requirements.
- macOS 11 is a required minimum at present. Do not silently raise the deployment target.
- Do not claim an OS, Qt version, architecture, or package format is runtime-validated merely because a conditional branch or deployment script exists.
- Record build/test evidence separately from source-level configuration and owner policy.

## Tests

Backend tests are required across all target platforms. The purpose is to catch cross-platform regressions: desktop changes must not break mobile builds/tests, and mobile changes must not break desktop builds/tests.

The repository contains backend Qt Test sources, but the root option and `add_subdirectory(tests/Backend)` were commented out in the inspected baseline. Do not claim these tests are currently part of the default build. Restore and maintain a practical cross-platform backend test path as part of the refactoring; document any platform-specific exclusions and their justification.

## Temporary validation harnesses

- Temporary smoke tests, diagnostics, and validation-only application modes must be isolated from production behavior and must not become permanent product features.
- Before declaring the task complete, remove temporary test code and every supporting trace: CMake options/cache variables, compile definitions, launch arguments, manifest/scheme settings, test-only resources, logging switches, scripts, and temporary documentation. Audit the repository for their names and related references; no test-only residue may remain unless the owner explicitly approves retaining it.

## Documentation maintenance

- Update documentation in the same coherent change as source, build, platform, or test changes.
- Keep `README.md`, `AGENTS.md`, `HANDOFF.md`, and the relevant `docs/` pages consistent.
- Put durable rules in this file, short agent orientation in `docs/AI_CONTEXT.md`, architecture overview in `docs/ARCHITECTURE.md`, and platform claims in `docs/PLATFORM_SUPPORT.md`.
- Keep unresolved decisions in `docs/OPEN_QUESTIONS.md`; remove or close questions when confirmed.
- Do not accumulate historical implementation details in the active architecture docs. Git history is the record of completed work.

## Git workflow

- `main` is the permanent release branch and the repository default branch. Release builds are made from `main`.
- `dev` is the permanent integration branch. Feature work is developed on short-lived branches created from `dev` and merged back through pull requests.
- Use top-level short-lived branch prefixes: `feature/*`, `refactor/*`, `fix/*`, and `docs/*`. Do not create `dev/*` branches.
- Pull requests target `dev`; use squash merges and delete the working branch after merge.
- Run CI on pull requests targeting `dev`. Verify the current branch and its HEAD before writing.
- Group related documentation or implementation changes into coherent commits; do not create one commit per file or per small step.
- Do not rewrite branch history or force-push without explicit owner approval.
- Before a change, inspect the current tree and relevant recent commits. Report the resulting commit and any checks actually performed.
