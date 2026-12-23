# Engineering handoff

> Durable engineering rules are in [AGENTS.md](AGENTS.md). This file records only the current project phase and owner-confirmed status.

**Updated:** 2026-12-23  
**Working branch:** `refactor/audio-converter-migration`  
**Current baseline:** see branch HEAD

## Current phase

The transition to the in-app audio converter is complete. The owner has confirmed the relevant Android CP16 Modern upload/streaming scenario and the Windows CP16 Modern duplicate-trim-dialog fix. Detailed implementation history and intermediate debugging notes are intentionally not maintained here; Git history is the record of that work.

The next major activity is application refactoring. Deep testing is planned after the refactoring, with automated coverage maximized before relying on manual checks.

## Testing direction

- Add focused automated tests alongside refactoring changes.
- After refactoring, perform a comprehensive test campaign across all practical target platforms.
- Prefer C++ integration tests and faithful Offline/Mock Device scenarios for device-facing workflows.
- Keep manual checks focused on visual correspondence and real hardware behavior not covered by Mock devices.
- Do not treat Mock-device success as proof of physical transport or firmware compatibility.

## Pending project questions

See [docs/OPEN_QUESTIONS.md](docs/OPEN_QUESTIONS.md). Do not duplicate the open-question list here.
