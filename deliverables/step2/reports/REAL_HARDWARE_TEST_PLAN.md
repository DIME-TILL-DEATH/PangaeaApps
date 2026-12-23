# Real Hardware Test Plan — PangaeaApps threading and transport refactor

> Purpose: user-executable acceptance plan for Offline, USB, and Bluetooth transports after the threading/asynchronous-I/O refactor. Record observed results; do not mark a scenario PASS from source inspection or a Mock-only test.

## 1. Test environment

| Field | Value |
|---|---|
| Application version | |
| Commit SHA | |
| Branch | |
| Operating system and version | |
| Qt version | |
| Device model / hardware revision | |
| Firmware version | |
| BLE adapter model (if applicable) | |
| USB connection type / adapter (if applicable) | |
| Test date and time zone | |
| Additional conditions (power, cable, signal, background apps) | |

## 2. Result recording

Use one result block for every scenario. Attach application logs and, where useful, OS/serial/Bluetooth diagnostics.

| Field | Entry |
|---|---|
| Test ID / scenario | |
| Expected result | |
| Actual result | |
| Status | NOT TESTED / PASS / FAIL |
| Problem description | |
| Logs / attachments | |
| Additional notes | |

A PASS requires the expected behavior to be observed on the named physical device and platform. Record intermittent failures as FAIL and describe reproduction frequency.

## 3. Offline Mock Device

Run the full set for every Offline device type listed by the application on the tested platform (including CP16 Legacy, CP16 Modern, LA3, and CP100FX mono/stereo where available).

- [ ] Offline devices are discovered and the list is not duplicated after repeated scans.
- [ ] Each supported type connects and reports the expected device identity.
- [ ] Initial state, bank, preset, and module values load correctly.
- [ ] Switching banks and presets preserves the expected state.
- [ ] Parameter edits and rapid slider movement remain responsive and produce the expected values.
- [ ] Single commands and large commands complete in the expected order.
- [ ] IR name/list operations and IR data transfer behave as expected.
- [ ] Disconnect during an active exchange returns the interface to Idle without stale replies.
- [ ] Reconnect the same type repeatedly; verify no stale state or duplicate response.
- [ ] Switch directly between different Mock device types.
- [ ] Keep a session active for at least 30 minutes; verify continued operation and stable resource use.
- [ ] Close the application while Offline is connected and while a command is being processed; shutdown must complete without a hang or thread warning.

Record one result block per device type and per failed scenario.

## 4. USB

Use each supported USB device and connection/adapter type. Confirm the application has selected the expected serial port before testing.

- [ ] Device discovery identifies the correct device.
- [ ] Connect and receive the initial device state.
- [ ] Switch presets and banks.
- [ ] Make rapid parameter changes, including slider drags.
- [ ] Send a sustained sequence of commands and at least one large command / transfer.
- [ ] Transfer IR data where supported.
- [ ] If firmware update is supported and the procedure is confirmed safe, verify the documented update flow.
- [ ] Disconnect the cable during idle, command transmission, and response reception.
- [ ] Verify a clear error/disconnect state and no silent loss of queued data.
- [ ] Reconnect after cable removal and repeat state acquisition.
- [ ] Keep the connection active for at least 30 minutes.
- [ ] Close the application while connected and during an active transfer.

Record serial adapter details, port name, baud/configuration if available, and OS logs for failures.

## 5. Bluetooth / BLE

Run on every available supported platform, including a separate iOS run when available.

- [ ] BLE scan discovers the device and reports a stable identity.
- [ ] Connect, discover services/characteristics, and receive initial state.
- [ ] Switch presets and banks.
- [ ] Make rapid parameter changes, including sustained slider movement.
- [ ] Send a sustained sequence of commands and large transfers.
- [ ] Transfer IR data where supported.
- [ ] If firmware update is supported and the procedure is confirmed safe, verify the documented update flow.
- [ ] Disconnect from the device and verify queued/in-flight data is handled explicitly.
- [ ] Reconnect repeatedly and verify no stale callbacks or duplicate responses.
- [ ] Test at progressively weaker signal strength and record RSSI / observed behavior.
- [ ] Keep the connection active for at least 30 minutes.
- [ ] On mobile, send the application to background and restore it; verify documented connection recovery behavior.
- [ ] On iOS, repeat scan, connect, transfer, disconnect, reconnect, and background/foreground cases.

Record OS, BLE adapter, device distance, signal conditions, and relevant system Bluetooth logs.

## 6. UI responsiveness (all connection modes)

While the connection is active and during the high-traffic scenarios above:

- [ ] Navigate between screens.
- [ ] Open and close device/preset/module views.
- [ ] Operate sliders and other controls continuously.
- [ ] Switch presets while data exchange is active.
- [ ] Verify there is no visible freeze or long input latency.
- [ ] Verify progress indicators advance and finish without becoming stuck.
- [ ] Trigger recoverable transport errors and verify the UI remains interactive.
- [ ] Verify disconnect/reconnect status is reflected promptly and consistently.

Record any visible pause with the action being performed, approximate duration, and corresponding application log timestamp.

## 7. Long-running soak tests

Run a soak test of at least **30 minutes for each available connection mode and device type**:

- [ ] Offline — each available Mock device type.
- [ ] USB — each available physical device / adapter combination.
- [ ] Bluetooth — each available physical device / platform combination.

During each run, periodically change presets and parameters, and include idle periods. Record unexpected disconnects, missed updates, duplicate commands, memory/resource growth, UI stalls, and recovery behavior. A short successful smoke test does not replace the soak test.

## 8. Firmware update safety warning

**Firmware update can render a device unusable if interrupted or performed with an incompatible image.** Run this scenario only when the exact update procedure and firmware image are confirmed for the hardware revision, and only on a device that can be safely recovered. Do not disconnect power or transport during an update unless the documented recovery procedure explicitly requires it. If these conditions are not met, mark the firmware-update scenario **NOT TESTED**; do not improvise.

## 9. Final report

| Item | Result / notes |
|---|---|
| Tested application commit | |
| Platforms and Qt versions covered | |
| Device models / firmware covered | |
| Offline scenarios passed / failed / not tested | |
| USB scenarios passed / failed / not tested | |
| BLE scenarios passed / failed / not tested | |
| UI responsiveness observations | |
| Soak-test duration and outcome | |
| Open defects / attached logs | |
| Tester and date | |

Do not infer physical USB/BLE correctness from automated tests or Offline Mock results. Hardware acceptance must be based on the completed records above.
