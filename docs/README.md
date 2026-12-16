# Documentation index

Keep each topic in one primary document. Link to it rather than duplicating detailed claims.

| Document | Responsibility |
|---|---|
| [AGENTS.md](../AGENTS.md) | Mandatory engineering, threading, testing, documentation, and Git rules |
| [HANDOFF.md](../HANDOFF.md) | Current branch baseline, evidence, risks, and next action |
| [AI_CONTEXT.md](AI_CONTEXT.md) | Short entry point and non-negotiable project context |
| [ARCHITECTURE.md](ARCHITECTURE.md) | High-level source layout, startup, and execution boundaries |
| [PLATFORM_SUPPORT.md](PLATFORM_SUPPORT.md) | Source-observed platform settings and unresolved support policy |
| [WINDOWS_BUILD.md](WINDOWS_BUILD.md) | Windows 10 1809 / Qt 6.12.1 clean Debug and Release build, deployment, and installer procedure |
| [LINUX_BUILD.md](LINUX_BUILD.md) | Ubuntu 24.04 / Qt 6.12.1 clean Debug and Release build, dependency deployment, tar.gz and Debian packages |
| [ANDROID_BUILD.md](ANDROID_BUILD.md) | Ubuntu 24.04 / Qt 6.12.1 Android ARM multi-ABI Debug build, signed AAB generation, and verification |\n| [IOS_BUILD.md](IOS_BUILD.md) | macOS / Qt 6.12.1 iOS Device build and debugging in Qt Creator, Xcode Archive, IPA export, and Simulator dependency status |
| [QML_QT_COMPATIBILITY.md](QML_QT_COMPATIBILITY.md) | Qt 6.7.3 QML import/API compatibility notes and validation status |
| [OPEN_QUESTIONS.md](OPEN_QUESTIONS.md) | Decisions requiring developer confirmation |
| [ROADMAP.md](ROADMAP.md) | Agreed implementation tasks, platform breakdown, and acceptance criteria |

## Ownership rule

- Current work status belongs in `HANDOFF.md`.
- Durable agent instructions belong in `AGENTS.md`.
- Architecture claims belong in `ARCHITECTURE.md`.
- Platform support claims belong in `PLATFORM_SUPPORT.md`.
- Unconfirmed facts and owner decisions belong in `OPEN_QUESTIONS.md`.
- Agreed future work and its completion criteria belong in `ROADMAP.md`.
- Completed implementation history belongs in Git commits and pull requests, not in active architecture notes.
