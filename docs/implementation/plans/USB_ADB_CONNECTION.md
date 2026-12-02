# Real USB and ADB Connection Implementation Plan

## Scope and behavior

Normal Windows startup performs real device discovery. Explicit --demo remains
available for synthetic workflows and CI. Read-only connection is enabled for
VID 0x05C6 with PID 0x901D or 0x901E; full release, log and driver approval remain
separate. No USB interface is claimed or detached and no firmware is modified.

1. Extend the device profile with the accepted PID list and a connection-only
   enable flag. Validate malformed/duplicate identifiers without requiring an
   unconfirmed ADB interface number for read-only connection.
2. Enumerate libusb descriptors on a worker and filter by the accepted IDs.
   Retrieve physical serials where available; use Windows physical USB devnodes
   to correlate serials when descriptor access is unavailable. Never infer a
   device from an unrelated ADB entry or from the completion of an animation.
3. Run bundled adb devices -l asynchronously. Require the exact physical serial
   and device status. Keep unauthorized/offline/absent/ambiguous states distinct,
   handle unplug/replug, reject network/emulator transports and stale results.
   Connection does not depend on reading the firmware version file in this step.
4. Make installed shortcuts start the real workflow. Keep demo explicit; update
   connection UI copy, PRD and implementation notes without approving log access.
5. Add descriptor/PID/configuration tests and controller tests using the explicit
   fake ADB executable. Run the host suite, review, then Windows build/deployment
   and installer checks. Hardware qualification remains separate from fixtures.

## Files

- ConfigManager and config/devices.json: connection and PID-list validation.
- UsbManager: asynchronous libusb enumeration and physical serial correlation.
- ApplicationController/AdbManager: connection transitions and bounded ADB listing.
- tests/tst_samo.cc and fake_adb.cc: connection regressions without customer USB.
- ConnectPage, installer scripts, workflow and docs: real startup and UI contract.
