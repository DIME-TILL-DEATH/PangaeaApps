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

## Confirmed firmware source repositories

- [CP100FX](https://github.com/DIME-TILL-DEATH/pangaea_cp100fx)
- [CP16](https://github.com/DIME-TILL-DEATH/CP16)
- [CP100 Modern](https://github.com/DIME-TILL-DEATH/CP100_modern)
- [Ultima U2](https://github.com/DIME-TILL-DEATH/ultima_u2_src)

Firmware for legacy devices is not publicly available. Ask the owner to provide it if a refactoring task requires inspection or behavior verification.

## Closed questions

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

## Converter replacement — developer clarification required

The source inventory for Task 2 identifies behavior that cannot be treated as an owner-approved product contract without confirmation. Keep these questions open until fixture-based evidence and owner decisions are recorded:

- **Developer clarification required — input format compatibility:** Which legacy SoX-supported input formats/codecs must remain supported? The desktop picker advertises WAV, while mobile file pickers accept `audio/*`; source alone does not establish the intended compatibility matrix. Establish actual legacy support with fixtures before deciding the new Qt implementation's scope.
- **Developer clarification required — output size semantics:** Is `maxFileSize` a strict total WAV file-size limit including the header, and should truncation always end on a complete sample-frame boundary? Current code reads at most `maxFileSize - 44` bytes but does not validate frame alignment.
- **Developer clarification required — naming and overwrite behavior:** Should the in-app batch converter preserve the current default prefix/suffix (`_` + filename + `_`), destination defaults, and overwrite/duplicate handling, or should the new UX change them?
- **Developer clarification required — mobile conversion UX:** Should mobile expose the same multi-file conversion window as desktop, or should mobile retain only the automatic conversion flow used during IR upload? The current standalone shell is desktop-only, while backend conversion is shared by mobile.
- **Developer clarification required — generated-file lifecycle:** Should converted files remain available to users after upload/application exit? Current code uses platform-specific converted-IR folders and `UiCore` removes the folder recursively during destruction on several platforms; this behavior should not be preserved or changed accidentally.
- **Developer clarification required — auto-convert policy:** Keep the existing `auto_convert_wav` setting and default (false), including its current device/upload prompts, or replace it with a different user-facing policy? Source shows the current behavior but does not establish the desired future UX.
