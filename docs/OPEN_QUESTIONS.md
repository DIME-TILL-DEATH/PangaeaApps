# Open questions for the developer

This list tracks only decisions or implementation details that remain unresolved after owner clarification. Confirmed policy is recorded in the owning documents.

| ID | Topic | Remaining clarification / investigation | Documentation to update |
|---|---|---|---|
| Q-01 | Windows support baseline | Windows 10 version 1809 is the agreed build host for the clean-checkout build task. Confirm the minimum Windows version and architecture officially supported for end users; do not infer this from the build host. | `README.md`, `docs/PLATFORM_SUPPORT.md`, `AGENTS.md` |
| Q-02 | Linux support baseline | Ubuntu 24.04 is the agreed build host for the clean-checkout build task. Confirm supported end-user distributions/versions, architectures, and dependency baseline; do not infer these from the build host. | `README.md`, `docs/PLATFORM_SUPPORT.md`, `AGENTS.md` |
| Q-04 | Connections thread disposition | The owner confirms the thread is currently unused. Should it be removed during refactoring, or is there a planned future responsibility that justifies retaining it? | `docs/ARCHITECTURE.md`, `AGENTS.md` |
| Q-05 | Mock worker failure semantics | What should the application do if the mock worker fails to start or exits unexpectedly? Disconnect only, retry, or surface an explicit error? | `docs/ARCHITECTURE.md`, `AGENTS.md` |
| Q-06 | Backend test matrix | Which concrete test subsets can run on Android and iOS, and what device or simulator environments are available? The requirement is cross-platform backend coverage; execution details need design. CI implementation remains out of scope until separately agreed. | `AGENTS.md`, `docs/PLATFORM_SUPPORT.md`, root `CMakeLists.txt` |
| Q-07 | Store submission automation | The current build task ends with a signed Android AAB and, for iOS, a signed Xcode Archive/export plus upload instructions. Automated upload/publication is explicitly out of scope. Any future request to automate store submission should define credentials, approval gates, and exact desired steps. | `docs/PLATFORM_SUPPORT.md`, `HANDOFF.md` |
| Q-09 | Firmware revisions | Which firmware tags/branches and hardware revisions should be treated as release-validation baselines for each device family? Legacy firmware can be supplied by the owner when needed. | `AGENTS.md`, `docs/AI_CONTEXT.md` |
| Q-10 | Device IR capacity verification | Confirm source-observed trim limits against device firmware/hardware: CP16 Legacy/Modern `984 * 3 + 44` bytes and CP100FX `4096 * 3 * 2 + 44` bytes. The application uses these only after explicit user consent; source inspection alone is not firmware verification. | `docs/ROADMAP.md`, `HANDOFF.md` |

## Confirmed firmware source repositories

- [CP100FX](https://github.com/DIME-TILL-DEATH/pangaea_cp100fx)
- [CP16](https://github.com/DIME-TILL-DEATH/CP16)
- [CP100 Modern](https://github.com/DIME-TILL-DEATH/CP100_modern)
- [Ultima U2](https://github.com/DIME-TILL-DEATH/ultima_u2_src)

Firmware for legacy devices is not publicly available. Ask the owner to provide it if a refactoring task requires inspection or behavior verification.

## Closed questions

- **Converter product behavior (closed):** WAV-only input; mono / 48 kHz / signed-24-bit PCM output; full duration by default; no generic size cap; device-specific trim only after explicit confirmation; `auto_trim_wav` defaults false and persists only from the confirmation dialog. `auto_convert_wav` remains false by default. Desktop batch conversion retains underscore prefix/suffix defaults and the Documents destination convention; mobile keeps upload-time conversion only. Batch outputs remain user-owned; upload intermediates are app-local temporary files cleaned up on normal shutdown.

- **Q-03 — iOS support baseline (closed):** use the minimum deployment target supplied by the selected Qt iOS toolchain. The project does not impose a separate fixed minimum; device compatibility follows the installed Qt version and requires runtime validation.

- **Q-08 — macOS release pipeline:** confirmed to follow the current EgoApp process one-for-one, including Developer ID, Hardened Runtime, notarization, stapling, the same package types, the same Team ID, and the same Mac environment. Inspect EgoApp's current implementation before porting it.
- **Desktop packaging/signing:** Windows uses the EgoApp Inno Setup flow and does not require signatures; Linux follows EgoApp's dependency/package flow and does not require signatures.
- **Android release artifact:** one signed AAB containing `armeabi-v7a` and `arm64-v8a`; separate ABI APKs are not required.
- **iOS release handoff:** signed Xcode Archive/export plus a Markdown guide for manual App Store Connect upload; automated upload is not part of the current task.

## Editing checklist

When an open question is answered:

1. Update the owning document(s).
2. Replace uncertainty with the confirmed policy; do not leave contradictory wording elsewhere.
3. If the answer changes implementation constraints, update `AGENTS.md`.
4. Record validation evidence in `HANDOFF.md` or the relevant platform page, distinguishing source inspection, automated tests, manual tests, and release validation.
