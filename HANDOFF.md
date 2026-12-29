# Engineering handoff

> Durable engineering rules are in [AGENTS.md](AGENTS.md). This file records only the current project phase and owner-confirmed status.

**Updated:** 2026-12-23  
**Working branch:** `refactoring/multithread`  
**Current baseline:** see branch HEAD

## Current phase

The previous audio converter migration is closed. The active task is the threading, asynchronous transport, and Offline Mock isolation refactor. The implementation is in progress; source changes and verification evidence are recorded in the working branch and its reports.

## Testing direction

- Add focused automated tests alongside refactoring changes.
- After refactoring, perform a comprehensive test campaign across all practical target platforms.
- Prefer C++ integration tests and faithful Offline/Mock Device scenarios for device-facing workflows.
- Keep manual checks focused on visual correspondence and real hardware behavior not covered by Mock devices.
- Do not treat Mock-device success as proof of physical transport or firmware compatibility.

## Pending project questions

See [docs/OPEN_QUESTIONS.md](docs/OPEN_QUESTIONS.md). Do not duplicate the open-question list here.
