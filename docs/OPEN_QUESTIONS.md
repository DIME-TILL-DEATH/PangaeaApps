# Open questions for the developer

This list tracks only decisions or implementation details that remain unresolved after owner clarification. Confirmed policy is recorded in the owning documents.

| ID | Topic | Remaining clarification / investigation | Documentation to update |
|---|---|---|---|
| Q-01 | Windows baseline | What is the minimum supported Windows version and architecture policy? | `README.md`, `docs/PLATFORM_SUPPORT.md`, `AGENTS.md` |
| Q-02 | Linux baseline | Which Linux distributions/versions and architectures are officially supported? What is the dependency baseline? | `README.md`, `docs/PLATFORM_SUPPORT.md`, `AGENTS.md` |
| Q-03 | iOS baseline | What minimum iOS version and device range should be supported? | `docs/PLATFORM_SUPPORT.md` |
| Q-04 | Connections thread disposition | The owner confirms the thread is currently unused. Should it be removed during refactoring, or is there a planned future responsibility that justifies retaining it? | `docs/ARCHITECTURE.md`, `AGENTS.md` |
| Q-05 | Mock worker failure semantics | What should the application do if the mock worker fails to start or exits unexpectedly? Disconnect only, retry, or surface an explicit error? | `docs/ARCHITECTURE.md`, `AGENTS.md` |
| Q-06 | Backend test matrix | Which concrete test subsets can run on Android and iOS, and what CI runners/device or simulator environments are available? The requirement is cross-platform backend coverage; execution details need design. | `AGENTS.md`, `docs/PLATFORM_SUPPORT.md`, root `CMakeLists.txt`, CI configuration |
| Q-07 | Store/release automation | Which Android signing/package steps and iOS archive/export/Xcode handoff steps should be automated? Which steps intentionally remain manual? | `docs/PLATFORM_SUPPORT.md`, `HANDOFF.md` |
| Q-08 | macOS release pipeline | Which current EgoApp scripts/configuration are the authoritative template, and which PangaeaApps-specific differences are required? Inspect EgoApp before implementation. | `docs/PLATFORM_SUPPORT.md`, `HANDOFF.md` |
| Q-09 | Firmware revisions | Which firmware tags/branches and hardware revisions should be treated as release-validation baselines for each device family? Legacy firmware can be supplied by the owner when needed. | `AGENTS.md`, `docs/AI_CONTEXT.md` |

## Confirmed firmware source repositories

- [CP100FX](https://github.com/DIME-TILL-DEATH/pangaea_cp100fx)
- [CP16](https://github.com/DIME-TILL-DEATH/CP16)
- [CP100 Modern](https://github.com/DIME-TILL-DEATH/CP100_modern)
- [Ultima U2](https://github.com/DIME-TILL-DEATH/ultima_u2_src)

Firmware for legacy devices is not publicly available. Ask the owner to provide it if a refactoring task requires inspection or behavior verification.

## Editing checklist

When an open question is answered:

1. Update the owning document(s).
2. Replace uncertainty with the confirmed policy; do not leave contradictory wording elsewhere.
3. If the answer changes implementation constraints, update `AGENTS.md`.
4. Record validation evidence in `HANDOFF.md` or the relevant platform page, distinguishing source inspection, automated tests, manual tests, and release validation.
