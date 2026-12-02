Place the genuine signed SAMO ADB interface INF/CAT and package-required files here.
Confirm production interface IDs and all INF models preserve UVC and the composite
parent driver. Record SHA-256 of INF and CAT in config/devices.json, then mark the
reviewed package approved. The app verifies hashes, matching interface text and
catalog trust before requesting UAC. Windows PnP validates the full driver package.
No unsigned, test, generic replacement or invented driver is provided.

The source package stays in this directory. CMake copies its contents to the
installed drivers/ directory, so configuration uses drivers/samo_adb.inf and
drivers/samo_adb.cat. No driver files are supplied in the current ADB-only bundle.
