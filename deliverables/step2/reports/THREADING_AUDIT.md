# Threading and QObject audit — refactoring/multithread

**Scope:** source-level audit of the threading, asynchronous transport, QObject ownership, and Offline Mock Device refactor.  
**Base:** initial `refactoring/multithread` HEAD before this task: `8c29046e020b99e78edc52a1ab67f5534e4f9a59`.  
**Working branch:** `refactoring/multithread`.  
**Evidence:** repository source inspection and new test sources. No build, test execution, GUI timing measurement, or physical hardware run is claimed.

## 1. Current execution map

| Object / subsystem | Construction and parent | Current affinity / access | Ownership and notes |
|---|---|---|---|
| QGuiApplication, QML engine, UI facades | `PangaeaFrontend/main.cpp`, main thread | Main | UI event loop. |
| Core | Created with `&app` parent | Main | Owns current AbstractDevice and Core timers. No BackendThread. |
| currentDevice / AbstractDevice / models | Created with Core as QObject parent | Main, same as Core and QML | The invalid attempt to move a parented device has been removed. Core emits `nullptr` to UiCore before deleting/replacing the old device; the same-thread signal is direct. |
| NetCore / QNetworkAccessManager | NetCore created with `&app`; manager parented to NetCore | Main | Uses asynchronous QNetworkAccessManager operations. |
| InterfaceManager | Created with `&app` parent | Main | Owns USB, BLE, and Offline interfaces. |
| UsbInterface / QSerialPort / scan timer | InterfaceManager child; port and timer parented to interface | Main | Writes use a bounded queue and account for partial acceptance and `bytesWritten`. |
| BleInterface / discovery agent / controller / service / RSSI timer | InterfaceManager child; controller and timer parented; discovery agent is cleaned up with the interface | Main | Writes use a bounded queue and one WriteWithResponse operation in flight, advanced by `characteristicWritten`. |
| OfflineInterface | InterfaceManager child | Main | Creates the Mock worker/thread lazily on connect. Normal disconnect requests quit and returns without waiting; finished threads are retired asynchronously. Destructor joins remaining retiring threads. |
| Mock device QObject | Constructed by MockWorkerHost after QThread::started, parented to the host | MockThread from construction | Constructors and filesystem/preset initialization now run in MockThread. All protocol slots are reached through explicit queued QByteArray value messages. Parser, firmware state, and incremental IR receive state are worker-owned. |
| MockThread | QThread object parented to OfflineInterface | Event loop independent from Main | Exists only while a Mock connection is active or while a just-disconnected thread is retiring. Worker is deleted on thread finish; stale replies are filtered by a session generation. |
| ThreadController / BackendThread / ConnectionsThread | Removed from production and legacy test integration | — | No application-level backend or unused connections thread remains. |

## 2. Thread boundaries and message flow

The only active cross-thread data boundary is OfflineInterface ↔ MockThread:

- Main → MockThread: `OfflineInterface::sgWriteToMock(const QByteArray&)`, explicit `Qt::QueuedConnection`.
- MockThread → Main: worker `answerReady(const QByteArray&)` to a session-checked lambda, explicit `Qt::QueuedConnection`, then `AbstractInterface::sgNewData`.
- No raw pointer to Mock internals, shared mutable QByteArray, shared UART mutex, or direct worker method call is used.
- Worker affinity is checked in each Mock `writeToDevice()` with `Q_ASSERT(QThread::currentThread() == thread())`.
- On disconnect, OfflineInterface increments the session generation, disconnects the command path, calls `quit()`, and returns. A `finished` callback removes and schedules deletion of the QThread object. The destructor waits for any still-retiring threads so none outlives its owner.

## 3. Asynchronous command and transport behavior

- Core command sending uses a single-shot QTimer state machine. Existing pacing is preserved: USB/default 512-byte chunks at 50 ms; BLE 120-byte chunks at 150 ms. This removes the old Core sleep loop.
- Core pending command memory is capped at 16 MiB. Overflow emits the existing exchange-error signal rather than accumulating indefinitely.
- USB has a 1 MiB queue. It tracks bytes accepted by QSerialPort, partial writes, and outstanding `bytesWritten` completion. The previous `readAll()` in `write()` that discarded input is removed.
- BLE has a 1 MiB queue and one WriteWithResponse operation in flight. It advances on `characteristicWritten`, clears and reports errors on service failure/disconnect, and no longer sleeps on iOS.
- NetCore uses QNetworkAccessManager in Main.
- Progress calculation returns 0 when the total symbol count is zero.
- A successful `write()` or `bytesWritten` is treated as transport acceptance/completion only, not as protocol-level device acknowledgement.

## 4. Offline Mock parser and lifecycle

- MockThread is created lazily on Offline connect and remains independent of Core, QML, and the UI event loop.
- The worker's parser already retains incremental command state. CP16Modern and CP100FX IR upload handlers now retain the expected part size and accumulated payload in worker-owned fields; incomplete payloads return to the event loop and resume on the next queued byte message.
- Sleep, polling, busy-wait, shared UART QByteArray, and shared UART mutex have been removed from the Mock implementations.
- Disconnect does not synchronously wait on the GUI thread. Application teardown waits for retiring threads after requesting quit.
- **Remaining responsiveness risk:** concrete Mock objects are currently constructed in OfflineInterface::connect before being moved to MockThread. Their constructors perform filesystem/preset initialization on Main. This should be measured and, if material, moved into worker-thread initialization.
- Physical protocol behavior for IR/firmware payload framing still requires test coverage against fixtures and real devices.

## 5. Initialization and parameter buffering

- The duplicate Offline `msleep(100)` delays in `Core::slDeviceInstanciated()` are removed. Parameter buffering is released once after device instantiation.
- The global static `ControlValue::delayedSend` flag is removed. Buffering is now per AbstractDevice via `parametersReady`; when initialization completes, each ControlValue flushes its pending frame before later changes are sent immediately.

## 6. Automated tests added

The root CMake option `BUILD_BACKEND_TESTS=ON` enables the optional backend Qt Test suite.

- `TestCore`: verifies BLE command chunk sizes/order and that a GUI-thread heartbeat continues while timer-paced chunks are sent.
- `TestOfflineInterface`: covers fragmented and coalesced commands, all supported Mock types, reconnect/session invalidation, and destruction with an active Offline connection.
- Existing legacy device test setup now runs Core and Mock on the same thread with queued signal boundaries and explicit cleanup.

These tests have been added but **have not been built or executed in this environment**.

## 7. Hardware test plan

User-facing USB/Bluetooth/Offline test instructions are in `deliverables/step2/reports/REAL_HARDWARE_TEST_PLAN.md`. Firmware update is explicitly marked as potentially destructive and must only be run with a safe recovery path.

## 8. Verification still required

1. Configure and build the application and optional backend tests with the supported Qt versions.
2. Run `TestCore`, `TestOfflineInterface`, and the existing device integration tests.
3. Add protocol fixture tests for fragmented/coalesced IR and firmware payloads, including invalid sizes, missing terminators, and disconnect mid-transfer.
4. Validate QSerialPort `bytesWritten` behavior on desktop and Android implementations.
5. Validate BLE MTU/payload sizing and `characteristicWritten` behavior on Android, desktop, and especially iOS.
6. Measure GUI heartbeat average/max delay and missed intervals under USB, BLE, and long Offline sessions; compare with the baseline if it can be built.
7. Profile Mock constructor filesystem initialization and other synchronous device/file operations on Main.
8. Test connect/disconnect/reconnect and application shutdown repeatedly, including an active Offline session.
9. Record actual results in the report; a successful compile alone is not evidence of UI responsiveness.

**No performance or hardware acceptance claim is made until those measurements and tests are recorded.**
