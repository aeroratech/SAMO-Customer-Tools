# Bundled Windows ADB

The user-supplied Android SDK Platform-Tools 35.0.2 download provides:

- adb.exe
- AdbWinApi.dll
- AdbWinUsbApi.dll

These files are copied unchanged from the same package. Only ADB is bundled;
fastboot, filesystem tools and other Platform-Tools utilities are excluded.
The application always uses tools/adb/adb.exe relative to its own executable,
not an executable found through PATH. Windows Setup installs these files below
Program Files/SAMO Customer Tools/tools/adb; no global PATH change is required.

Version metadata, SHA-256 hashes and the original package notices are retained
under third_party/adb. Windows CI verifies the staged hashes and runs adb version
with the development dependency paths removed. Device connectivity and diagnostic
permissions still require real hardware validation.
