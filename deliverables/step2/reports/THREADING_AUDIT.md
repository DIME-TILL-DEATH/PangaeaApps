# Threading and QObject audit — baseline

**Scope:** source-level audit for the threading, asynchronous transport, QObject ownership, and Offline Mock Device refactor.  
**Baseline:** `dev` at `766da7861e2190ba7ed0bdb65008701aaa63c13d`; working branch `refactoring/multithread`.  
**Evidence type:** source inspection and repository search. No build, automated test, UI timing measurement, or physical hardware run is claimed here.

## 1. Current execution map

| Object / subsystem | Construction and parent | Current affinity / access | Ownership and observed concern |
|---|---|---|---|
| `QGuiApplication`, QML engine, UI facades | Constructed in `PangaeaFrontend/main.cpp`, main thread | Main thread; QML-facing | Main-thread lifetime. |
| `InterfaceManager` | Constructed in `main.cpp`, no parent | Main thread | Owns USB, BLE, and Offline interfaces as children. |
| `UsbInterface` / `QSerialPort` / scan timer | USB interface constructed as InterfaceManager child; port and timer parented to interface | Main thread | Async `readyRead` exists; writes ignore the return value and `bytesWritten`; no application-level write queue. |
| `BleInterface` / discovery agent / controller / service / RSSI timer | BLE interface is InterfaceManager child; discovery agent is created without a parent; controller is created with BLE interface as parent; timer is parented | Main thread by construction | Discovery-agent deletion is connected to interface destruction; BLE write behavior differs by platform. iOS has a queue but also sleeps synchronously in `write()`; other platforms write immediately without the same queue. |
| `OfflineInterface` | InterfaceManager child | Main thread | Creates and starts MockThread in its constructor, so the thread exists even when no Mock device is connected. |
| Mock device QObject | Created by OfflineInterface::connect without a parent, then moved to MockThread | MockThread after move | Worker is sent a parameterless notification and reads a shared UART buffer protected by a shared mutex. Disconnect schedules worker deletion but does not stop or destroy MockThread. |
| `Core` and its timer | Core constructed in main.cpp; timer parented to Core | Core moved to BackendThread; timer follows Core | BackendThread isolates Core's sleeps from GUI, but also makes its current device inaccessible safely from QML as currently wired. |
| `currentDevice` / `AbstractDevice` and child models | Created with `Core` as QObject parent in `Core::parseInputData()` | Remains in BackendThread because a parented QObject cannot be moved independently | `slDeviceInstanciated()` attempts `moveToThread(main)`; this cannot move a child away from Core. The pointer is then emitted to UiCore/QML. This is an actual affinity/ownership defect, not merely a missing explicit connection type. |
| `NetCore` / `QNetworkAccessManager` | Both created in main.cpp / NetCore constructor; manager parented to NetCore | Both move together to BackendThread | Network requests use QNetworkAccessManager's asynchronous API; no evidence that a dedicated thread is required for networking itself. |
| `ThreadController` | Stack object in main.cpp; owns the QThread objects after this change | Controller and QThread wrappers in main thread; backend event loop separate | BackendThread retained provisionally. The unused Connections thread was removed after repository-wide code search found no consumers. |

## 2. Confirmed blocking and shared-state sites

- `Core::processCommands()` originally sent long commands in chunks with `QThread::msleep(50/150)`. The first async-transport patch replaces this loop with a single-shot QTimer-driven chunk state machine, preserving the existing USB/default (512 bytes / 50 ms) and BLE (120 bytes / 150 ms) pacing without blocking BackendThread. The delay remains a protocol-compatibility throttle pending transport-completion queues.
- `Core::slDeviceInstanciated()` originally contained two Offline-path `msleep(100)` calls as UI-startup workarounds. The current patch removes both; the existing parameter-buffering flag is released once after device instantiation, without tying Mock progress to UI startup.
- `BleInterface::write()` originally called `QThread::msleep(150)` on iOS and wrote immediately on other platforms. The current patch replaces this split behavior with a bounded 1 MiB queue, one WriteWithResponse operation in flight, and `characteristicWritten`-driven progression on all platforms. Service errors and disconnects clear the queue and surface an interface error.
- `MockCP16Modern` and `MockCP100fx` contain IR-upload loops waiting for shared UART-buffer length and sleeping. These loops block MockThread and rely on the shared buffer/mutex protocol. Legacy/Modern Mock receive paths also read and clear that shared buffer.
- `OfflineInterface::write()` appends to the shared buffer under a mutex and emits a parameterless queued notification. The worker does not receive an immutable byte message.
- `UsbInterface::write()` originally discarded pending input with `readAll()` and ignored the result of `QSerialPort::write()`. The current patch adds a bounded 1 MiB queue, tracks partial write acceptance and outstanding `bytesWritten` bytes, serializes active payloads, and clears pending state on disconnect or serial error.
- `Core::updateProgressBar()` originally divided by `symbolsToSend + symbolsToRecieve` without guarding a zero denominator. The first implementation patch now reports 0 progress when the total symbol count is zero.
- `ControlValue::delayedSend` is a global static bool changed by Core during device initialization; its buffering/timer behavior is not scoped to a device instance.

## 3. Architectural decision at this stage

**Do not remove BackendThread yet.** The current command sender still performs blocking inter-fragment delays, so moving Core to Main thread before replacing that sender would transfer the freeze to the UI. NetCore's QNetworkAccessManager is asynchronous and is not, by itself, a reason to retain BackendThread. The intended decision gate is:

1. Core's blocking chunk loop has been replaced with a timer/event-driven chunk state machine. Add queue bounds and tie pacing to transport completion where supported.
2. USB now uses a bounded 1 MiB queue and accounts for partial write acceptance and `bytesWritten` completion. Verify behavior on each supported QSerialPort implementation, especially Android.
3. BLE writes now serialize on `characteristicWritten` on all platforms, use a 1 MiB pending-data bound, and clear/report failures on service error or disconnect. Validate payload/MTU and platform signal behavior on physical hardware.
4. Isolate Mock parsing and protocol state behind queued QByteArray messages; eliminate shared UART storage, mutex, sleeps, and polling.
5. Resolve device/QML affinity by moving Core and its QML-facing device tree together to Main thread only after Core operations are non-blocking, or by introducing a complete value-based facade if a backend thread remains necessary.
6. Reassess BackendThread after the above and test evidence. Do not retain or remove it for cosmetic reasons.

## 4. Offline Mock target boundary

The required boundary is:

```mermaid
flowchart LR
    subgraph Main["Main thread"]
        Core["Core"]
        IF["OfflineInterface"]
    end
    subgraph Mock["Independent MockThread event loop"]
        Worker["Mock worker + parser + device state"]
    end
    Core -->|"write(QByteArray) via interface"| IF
    IF -->|"queued command bytes (copy)"| Worker
    Worker -->|"queued answer bytes (copy)"| IF
    IF -->|"interface data signal"| Core
```

Only OfflineInterface should create, address, stop, and destroy the Mock worker/thread. Worker state and its incremental parser remain confined to MockThread. Each write is a value message; no shared mutable UART buffer or mutex crosses the boundary. The worker thread exists only while a Mock connection is active and is shut down before OfflineInterface destruction.

## 5. Next implementation sequence

1. Add focused Qt tests for worker affinity, fragmented and coalesced input, response bytes, reconnect, and shutdown.
2. Convert the mock receive contract from shared-buffer notification to queued byte payloads, then migrate IR/firmware transfer state machines to incremental processing without sleeps.
3. Add bounded transport queues and explicit completion/error handling for USB and BLE.
4. Replace Core chunk sleeps and zero-denominator progress calculation; then remove Offline initialization sleeps only after a deterministic initialization/parameter-buffering contract exists.
5. Decide Core/NetCore placement, correct currentDevice ownership, add GUI heartbeat measurement, and update the active architecture documentation with the implemented design and measured results.

## 6. Verification limitations

The current work environment provides repository-level GitHub source access, not a configured Qt build tree or physical devices. Therefore this audit does not claim compiler validation, test execution, GUI responsiveness numbers, or USB/BLE hardware acceptance. Those must be recorded when the relevant build/test and hardware environments are available.
