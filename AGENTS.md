# Instructions for AI Agents

Before working, read `docs/AI_CONTEXT.md`. For architecture changes, read `docs/ARCHITECTURE.md`; for build or platform changes, read `docs/PLATFORM_SUPPORT.md`; for current project status, read `HANDOFF.md`. Verify every relevant statement against the current source tree and Git history.

## Project stage

This repository is entering an active refactoring phase. Keep the documentation deliberately concise and evidence-based. Do not design or document a future architecture as if it were already implemented. When a behavior or policy cannot be established from source or owner clarification, write **"Developer clarification required."** and record the question in `docs/OPEN_QUESTIONS.md`.

## Task scope and change discipline

- Treat the task explicitly stated by the owner as the complete authorized scope. Work only on that task; do not opportunistically optimize, refactor, redesign, rename, reorganize, or otherwise alter adjacent code or workflows.
- Do not generate additional code, helper abstractions, cleanup, or "quality of life" changes unless they are necessary to complete the explicitly requested task. A change being useful, cleaner, safer, or apparently related is not sufficient authorization.
- Preserve existing application workflows, behavior, sequencing, UI interactions, protocol interactions, and platform-specific handling unless the owner explicitly asks to change them. For a component replacement, replace only that component and the strictly necessary integration points. For example, replacing an audio converter and its shell does not authorize changing the IR selection, conversion-consent, trimming, upload, acknowledgement, or multi-file queue workflow.
- If an adjacent part of the code appears optimizable, defective, fragile, or insufficiently tested, do not change it as part of the current task. Briefly report the location, observed concern, and potential benefit to the owner, and wait for explicit approval before modifying it.
- Do not infer permission to change untested behavior from the absence of tests. Missing regression coverage increases the obligation to preserve behavior; it is not permission to redesign it. If tests are absent, identify the gap and propose focused coverage, but do not silently broaden implementation scope to compensate.
- Before editing, identify the minimal files and behavior that the requested task requires. After editing, review the diff specifically for unrelated changes and revert any changes outside that scope. Keep documentation updates limited to documenting the requested change and any directly affected behavior.
- If completing the requested task appears to require changing an adjacent workflow, stop and explain the dependency and ask the owner before proceeding.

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
- The application no longer uses a dedicated BackendThread: Core and NetCore run in the application thread, with device command pacing handled by timers and transport I/O handled asynchronously. Do not reintroduce a whole-Core worker thread without profiling evidence and an explicit design decision.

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

## Testing policy

- Automated tests are the primary verification method. During refactoring, add or update focused tests with behavior changes; after the refactoring, perform a deep test campaign and maximize meaningful automated coverage.
- Backend tests must cover all practical target platforms. Desktop changes must not break mobile builds/tests, and mobile changes must not break desktop builds/tests. Inspect the current CMake/test integration before claiming a test target is enabled or executed.
- Prefer C++ integration tests that exercise real application/backend boundaries. Use the Offline/Mock Device for device-facing integration and end-to-end scenarios wherever its behavior can faithfully represent the real device.
- Keep Mock-device behavior representative of the real device contract. A Mock test does not prove physical transport, firmware, or hardware behavior.
- Manual testing should be limited primarily to visual correspondence and real-device behavior that Mock devices cannot cover. Do not duplicate automated coverage with broad manual checklists.
- Record exactly which automated tests ran, on which platform/configuration, and which hardware scenarios were verified by the owner. Never infer runtime validation from source inspection or a successful build.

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
