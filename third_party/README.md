Dependencies: Qt 6 (Core, Gui, Widgets, Qml, Quick, QuickControls2, Concurrent,
Test for tests), libzip, libusb-1.0 and zlib; Windows system SDK APIs.
For Windows use `vcpkg install libzip:x64-windows libusb:x64-windows zlib:x64-windows`.
Qt is provided separately through QT_ROOT, matching the MSVC x64 compiler.

Before production, record exact Qt/MSVC/SDK/CMake/ADB/libzip/libusb/zlib versions,
source URLs, SHA-256, license and redistribution approval in RELEASE-DEPENDENCIES.json;
include their full license notices here. That file is deliberately not fabricated.
Qt deployment does not discharge license or source-offer obligations. Resolve the
applicable license terms with the project owner before distributing.

Host verification used Ubuntu Qt 6.2.4 / GCC 11.3 / libzip 1.7.3 /
libusb 1.0.25 headers with the host 1.0.29 runtime / zlib 1.2.11. These are test dependencies, not a Windows release lock.

The user-supplied Windows ADB 35.0.2 subset is now recorded in adb/manifest.json,
with original package metadata and notices in adb/. This component record does
not replace the full release dependency review.
