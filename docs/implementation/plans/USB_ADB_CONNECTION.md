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
   Do not open interfaces or require physical serial/PnP correlation.
3. Run bundled adb devices -l asynchronously. With a matching USB candidate,
   require one online device entry and retain its ADB serial. USB/PnP serial
   equality, usb: devpaths and product labels are not connection requirements.
   Keep unauthorized/offline/absent/multiple-online states distinct,
   handle unplug/replug, reject network/emulator transports and stale results.
   Connection does not depend on reading the firmware version file in this step.
4. Make installed shortcuts start the real workflow. Keep demo explicit; update
   connection UI copy, PRD and implementation notes without approving log access.
5. Add descriptor/PID/configuration tests and controller tests using the explicit
   fake ADB executable. Run the host suite, review, then Windows build/deployment
   and installer checks. Hardware qualification remains separate from fixtures.

## Files

- ConfigManager and config/devices.json: connection and PID-list validation.
- UsbManager: asynchronous libusb VID/PID enumeration.
- ApplicationController/AdbManager: connection transitions and bounded ADB listing.
- tests/tst_samo.cc and fake_adb.cc: connection regressions without customer USB.
- ConnectPage, installer scripts, workflow and docs: real startup and UI contract.
