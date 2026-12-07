# SAMO Customer Tools

Qt 6 / QML / C++17 desktop implementation of the [coding plan](docs/requirement/PRD.md),
built with CMake for Windows 10/11 x64. The English workflow is
**Connect → Collect Logs → Support**.

Read [AGENTS.md](AGENTS.md) and the local [coding style guide](CODING_STYLE.md)
before changing code. This project follows the SAMO Customer Tools conventions
with the project-specific adaptations documented in AGENTS.md.

## Version numbering

The software version is generated from the nearest reachable release anchor tag
and the number of commits since that tag:

```text
v<major>.<minor> tag + N later commits → <major>.<minor>.<N>
v1.0 at the tagged commit             → 1.0.0
v1.0 with one later commit            → 1.0.1
v1.1 at a new release anchor           → 1.1.0
```

The UI prefixes the numeric version with `v`. The application, log manifest,
support message, Windows executable metadata and installer all use the same
CMake-generated version. Generated `version.txt` and `version.iss` are installed
beside the executable; Inno Setup reads the staged version instead of a constant.
Release anchor tags must use `v<major>.<minor>`; unrelated tags are ignored.
Version components must fit Windows metadata fields (0–65535).

A complete Git checkout with release tags is required to configure. For an
existing shallow checkout, run `git fetch --unshallow --tags` first. GitHub Actions
fetches full history and tags. New commits, branch changes and fetched tags cause
CMake to recompute the version on the next build. Uncommitted edits do not increase
the count. The `v1.0` anchor was created
at commit `35879e0`. Create future release anchors with an annotated tag:

```sh
git tag -a v1.1 -m "Release v1.1"
git push origin v1.1
```

## Windows build and launch

Install CMake 3.21 or newer, Ninja, Visual Studio 2022 MSVC x64 tools, the Windows SDK,
and a matching MSVC x64 Qt 6 SDK (minimum 6.2, including Qt Quick and Controls).
Install dependencies with vcpkg:

```powershell
vcpkg install libzip:x64-windows libusb:x64-windows zlib:x64-windows
```

From an **x64 Native Tools Command Prompt / Developer PowerShell**:

```powershell
$env:QT_ROOT = "C:/Qt/<verified-version>/msvc2022_64"
$env:VCPKG_ROOT = "C:/dev/vcpkg"
cmake --preset windows-msvc-release
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release
./build/windows-release/SAMOCustomerTools.exe --demo
```

Replace paths and versions with your installed SDK. Record and lock the verified
versions before release. Qt Creator can open `CMakeLists.txt` directly; select an
MSVC x64 kit and configure the vcpkg toolchain.

`--demo` displays a development banner and uses synthetic devices and diagnostics.
It does not access USB, ADB, driver installation, or the mail client. Without
`--demo`, Windows startup uses real libusb discovery and bundled ADB. The default
connection profile enables VID 0x05C6 with PID 0x901D or 0x901E. Log collection pulls the two confirmed version files and the complete `/data/camera`
directory. Driver installation and release approval remain separately gated.

## Windows continuous integration

[Windows Build](.github/workflows/windows-build.yml) runs on pushes, pull requests,
and manual dispatch from the GitHub Actions tab. It uses Windows Server 2022,
MSVC x64, Qt 6.8.3 and vcpkg pinned to the 2025.06.13 source revision. Native
packages and Qt downloads are cached; action implementations are pinned to commits.

The job configures and builds the existing Windows CMake preset, runs all CTest
suites, stages runtime dependencies with `installer/deploy.ps1`, and smoke-tests
the staged demo with development dependency directories removed from PATH. It then
compiles `installer/setup.iss` with the runner's Inno Setup compiler and generates
a SHA-256 checksum. Download
`SAMO-Customer-Tools-v<version>-Installer` for the `.exe`
installer and its `.sha256` file. The installer uses the same Git-derived version
as the application, installs into Program Files, and creates Start menu and
desktop shortcuts that launch real USB detection. Demo mode requires an explicit
`--demo` argument. Installation removes the obsolete Demo shortcuts.
The installed product name, default directory and Start menu group are always
`SAMO Customer Tools`. Installer filenames use
`SAMO_Customer_Tools_v<version>.exe`, without a build-flavor suffix.
The installer is an unsigned development build. CI also installs it into a temporary
Windows directory, verifies the installed ADB hashes, runs `adb version` with a
minimal PATH, runs the installed application, checks the desktop shortcut, and
uninstalls the test copy. CI also checks loaded MSVC module paths: portable builds
must use their own runtime DLLs, while installed builds use the system runtime.

For the portable runtime directory, download
`SAMO-Customer-Tools-v<version>-Portable` from the completed run's
artifacts, extract it, and launch `SAMOCustomerTools.exe`. Build and test
diagnostics, including per-test progress and the application log, are uploaded even when a later step fails. Artifacts are retained
for 14 days. No signing secrets or production hardware artifacts are required.

CI outputs a development package. Physical USB, signed-driver/UAC, mail-client,
and clean-machine production qualification still follow the release checklist.

## Development host validation

Linux/macOS are development and test hosts only, not supported product platforms.
Install Qt 6 development packages, the QML Quick/Controls/Layouts/Window/Templates/
WorkerScript modules, and libzip, libusb and zlib development packages:

```sh
cmake --preset host-development
cmake --build --preset host-development
ctest --preset host-development
./build/host-development/samo-customer-tools --demo
```

For headless tests, set `QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software`.
`--smoke-test` checks QML startup; `--demo --smoke-workflow --smoke-test` exercises
all three pages and exits on successful completion, with a 15-second watchdog.
`--smoke-start-delay-ms 2500` simulates slow startup for the workflow regression test.
Core tests use QCoreApplication and write unbuffered per-test output plus
`samo-core-results.txt`. Windows GUI checks use the native Windows platform with
software rendering; development hosts use offscreen rendering.
`--screenshot <file.png>` saves a screenshot and exits on hosts
that support window capture, such as an Xvfb X11 session.

## Interface and Windows desktop behavior

The three pages follow the PRD reference layout: white background, bold title and
version, chevron steps, a blue connection illustration, rounded controls, the
collection checklist and the support form. Navigation and the application status
bar stay visible. Connect and Collect Logs use compact layouts without page
scrollbars. The Support form scrolls only when needed, and consent scrolls into
view when reached by keyboard; sharing remains disabled until the customer agrees.

The native Windows title bar, system buttons and taskbar behavior are preserved.
Window sizing uses the screen work area and native frame margins; compact layouts
keep actions visible at 150% and 200% scale. Default animations are enabled without
exposing a motion preference in the customer interface. Development smoke tests
can use `--reduce-motion` to disable animations and `--smoke-compact` to exercise
the minimum-size layout.
The supplied application artwork in `resources/icons/` is used for the window,
Windows executable, installer and shortcuts. The PNG is embedded for Qt; the ICO
contains multiple sizes for Windows display scaling.
See [the layout notes](docs/implementation/UI_LAYOUT.md) for reference mapping.

## Implementation

- `qml/`: three pages, device selection, the left-rear vertical USB schematic,
  instructional animation, reduced motion, progress, cancellation/retry, support
  form, and confirmation dialogs. QML never executes commands or writes files.
- `src/core/`: state/navigation guards, JSON validation, identity parsing and
  archive metadata. Properties and signals connect the controller to QML.
- `src/usb/`: asynchronous libusb VID/PID enumeration, device notifications and a
  two-second polling fallback. A matching USB device plus one online ADB entry
  confirms connection; USB/PnP serial equality and usb: fields are not required.
  No USB interface is opened, claimed or detached. Multiple online ADB devices
  require the extra devices to be disconnected.
- `src/adb/`: absolute bundled executable path, serial-specific argument lists,
  asynchronous processes, output limits, timeouts and cancellation. No network
  transport or termination of other tools' ADB servers.
- `src/driver/`: approved package hashes, interface matching, catalog trust,
  worker-thread UAC/PnPUtil invocation and device rechecking. UVC and the USB
  composite parent driver must remain intact.
- `src/logs/`: recursive ADB pull of the entire `/data/camera` directory into
  `camera/` (including nested and hidden log files and empty directories), read-only command/path allowlists, unique temporary workspaces,
  storage/size checks, per-item outcomes and a manifest.
- `src/archive/`: worker-thread libzip compression, full entry reads and size/CRC
  verification, safe relative paths, symlink rejection, same-filesystem publication,
  and no replacement of existing archives.
- `src/email/`: Unicode Simple MAPI compose with the ZIP attachment, separate
  support/customer addresses, cancellation, size warnings and manual fallback.
  No automatic sending or uploading.

Archives default to `Documents/SAMO Customer Tools/Logs/`. Failed/cancelled
collections remove partial temporary payloads. Completed ZIPs survive disconnect,
mail failure and application exit. The application log is stored in Qt's
`AppLocalDataLocation`, rotates at 1 MiB, and retains one previous file. Raw ADB
payloads are not written to the application log.

## Log use and sharing consent

The app does not collect or analyze user data. Diagnostic logs are collected only
at the user's request and used solely to investigate and resolve product-use
problems. The final Support page displays this declaration with an unchecked
consent control. App-initiated sharing is blocked in both QML and C++ until the
user agrees. Agreement alone sends nothing; the customer reviews and sends the
attached ZIP in the mail client. Consent is reset for a new collection or device.
Local collection and export remain available without sharing consent.

## Production inputs

Windows ADB 35.0.2 binaries are bundled in `tools/adb/`, with hashes and notices
in `third_party/adb/`. Signed drivers and an official support address are intentionally
absent. Read-only USB/ADB connection is enabled by `connectionEnabled`; the full
production release and driver installation remain unapproved. The log profile is
enabled only for the confirmed `/etc/aerora-version`, `/etc/gimbal-version` and
`/data/camera` pulls, in that order.

1. Confirm production VID/PID, the ADB interface number and USB/ADB serial mapping.
   The current connection profile accepts PID 0x901D and 0x901E. Set
   `productionConfirmed` only after full release qualification; this is separate
   from the read-only `connectionEnabled` flag. Firmware identity work is deferred
   beyond the initial USB/ADB connection step.
2. Review the bundled ADB files and supply the complete signed driver package. See
   `tools/adb/README.md` and `drivers/windows/README.md`. Record INF/CAT SHA-256
   values and approve the driver configuration.
3. Verify permissions, privacy and limits for the three confirmed diagnostic paths
   in `config/logs.json`. Additional diagnostic items require approval. Extending
   the compiled allowlist requires code review; JSON cannot enable arbitrary commands.
4. Configure the official recipient and warning threshold in `config/support.json`.
5. Complete the [Windows qualification checklist](docs/implementation/VERIFICATION.md),
   record dependency versions/hashes/licenses, and sign the application and installer
   through release infrastructure.

Configuration is loaded from `config/` beside the executable. CMake copies configuration, ADB and driver resources
on every build, including changes that do not require relinking. Production configuration should be installed under
protected Program Files permissions.

## Windows deployment

```powershell
./installer/deploy.ps1                         # Development package
ISCC.exe installer/setup.iss
# After production inputs, application signing and Windows qualification:
./installer/deploy.ps1 -Production
ISCC.exe /DProduction installer/setup.iss
```

The script runs windeployqt with QML scanning, then copies vcpkg DLLs and the
MSVC x64 CRT from the toolchain's licensed Visual Studio Redist directory. Run
packaging from an MSVC x64 developer shell with VCToolsRedistDir/VCINSTALLDIR set.
Portable packages contain app-local CRT DLLs, including msvcp140.dll. The signed
offline Microsoft vc_redist.x64.exe is also bundled; Setup checks the x64 runtime
registry version and required system DLLs, silently installs it if missing or
outdated, and skips compatible/newer installations. Customers do not need a
separate runtime download or manual installation. The installed application uses
the shared system runtime; uninstalling this app never removes that shared runtime.
Packaging fails if required DLLs or the authentic Microsoft prerequisite are absent. Production staging checks configuration,
required artifacts, driver hashes/signature, application signature and dependency
records. Clean Windows VM qualification remains necessary. The installer never
removes customer archives or unrelated drivers. Normal shortcuts start real
USB detection. `--demo` remains an explicit development option with an in-app
DEMO badge; `DEVELOPMENT-ONLY.txt` identifies unqualified package builds.

## Tests and limitations

Qt Test covers safe paths, identity parsing, production defaults, read-only command
rejection, USB transport filtering, ADB timeout/cancel retries, required/optional
item failures, disconnect/retry, archive persistence, Unicode ZIP paths, corrupt
ZIP rejection, symlinks and email validation. CTest also checks QML startup and the
complete demo workflow.

Linux builds and demo tests do not establish Windows, physical hardware, driver,
mail-client or installer qualification. See the verification report for evidence
and the remaining release gates.
