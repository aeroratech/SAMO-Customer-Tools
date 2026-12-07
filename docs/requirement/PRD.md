# SAMO Customer Tools — Coding Plan

**Target release anchor:** v1.0 (software build version: 1.0.N)

**Status:** Implementation specification for Codex  
**Platform:** Windows 10 / Windows 11 x64 only  
**UI language:** English  
**Stack:** Qt 6 + Qt Quick / QML + C++17 + CMake + MSVC x64

## 1. Objective and scope

Build a standalone Windows desktop utility that guides SAMO customers through USB connection, read-only diagnostic log collection, and email-based technical support. Customers must not need to install ADB, Qt, a development environment or download a USB driver separately. A signed driver is bundled and installed only when required, with customer approval and UAC elevation.

The v1.0 workflow consists of exactly three pages: **Connect → Collect Logs → Support**. Device detection, collection and ZIP creation must work offline. Sending email may require internet connectivity and a compatible mail client.

Out of scope: Linux, macOS, Windows ARM64/x86, firmware updates, live video, device configuration, cloud upload, account login, automatic updates and direct SMTP delivery. Do not modify camera firmware or settings.

### 1.1 Data use and privacy declaration

The application does not collect or analyze user data. Diagnostic logs are collected only at the user's request and are used solely to investigate and resolve problems encountered during product use. The application must not use logs for user profiling, behavioral analytics, advertising, or unrelated purposes.

Logs remain on the customer's computer unless the customer explicitly agrees to share them with support. The application must not automatically upload logs or send email. Customer Email and Issue Description are used only to prepare the customer-requested support message.

The declaration must appear on the final in-app log-sharing page (Support), immediately before the sharing actions, together with an unchecked consent control. The consent design and enforcement requirements are specified in Section 2.3.

## 2. User interface and workflow

Use one main window, a persistent three-step indicator, consistent blue/gray styling, a central page area and navigation footer. Suggested initial size 900 × 680 logical pixels; support resizing, high DPI, keyboard navigation and accessible text. Use QML for presentation and C++ for device and file operations. All UI strings should be translation-ready.

**Reference layout fidelity and Windows compatibility:** Match the supplied white surface,
bold product heading, right-aligned version, divider, chevron-style steps, pale blue
illustration panel, rounded status panels and blue primary actions. The Connect
illustration precedes its centered heading and instruction. Collect Logs uses the
four-stage checklist and a visible task progress area; Support uses the reference
form/attachment layout plus the required log-use consent section. Keep navigation
and application status outside scrolling content. Use a native Windows title bar,
system menu, minimize/maximize/close controls and normal taskbar behavior; do not
replace them with an overlapping frameless caption. Constrain the outer window
(including frame margins) to the current screen's available work area and adapt
minimum size, header/footer spacing and navigation on small/high-DPI displays.
The Connect page has no scroll area or scrollbars. Use compact heading and step
spacing, and shrink the connection illustration to the remaining height so the
instruction, device selector, connection status and recovery actions remain
visible without scrolling. Validate 1920 x 1080, 2560 x 1440 and 3840 x 2160
at 100%, 150% and 200% display scaling, in normal and maximized windows. Displays
below 1080p are outside the current qualification scope. Evaluate physical screen
resolution separately from logical window size: 1920 x 1080 at 200% scaling is
supported even though its logical desktop is approximately 960 x 540. Windows
caption, frame and taskbar space must be deducted from the usable client area.
High-DPI qualification on an undersized test desktop must be reported as skipped,
not as a successful supported-display check. A CI skip does not replace the
required 1080p, 2K and 4K acceptance checks.
Keyboard focus must scroll the consent control into view. Use the default
instructional, status and indeterminate-progress animations without exposing a
motion setting in the customer interface. Modal messages must fit the client area
and allow their content to scroll when needed.


```mermaid
flowchart TD
    A[Connect SAMO] --> B[Detect USB VID and PID]
    B --> C{ADB driver ready?}
    C -- No --> D[Prompt to install bundled driver]
    D --> B
    C -- Yes --> E[Verify ADB and SAMO product]
    E --> F[Collect logs]
    F --> G[Create and verify ZIP]
    G --> H[Contact Support]
    H --> K{Log sharing consent?}
    K -- Yes --> I[Open email draft with attachment]
    K -- No --> H
    H --> J[Open log folder or Save As]
```

### 2.1 Step 1 — Connect SAMO

![Connect page visual reference](assets/connect-ui-reference.png)

**Important:** The image is a style/layout reference, not an authoritative hardware drawing. The cable in this mockup incorrectly appears to emerge from the lower camera body. Correct that in the actual QML illustration. The USB port is **vertical, integrated into the left-rear side of the upper SAMO housing**, not on a separate block or on the lens/gimbal motor. No external support bracket, landing leg or drone stand. Keep the two optical apertures, but do not add the text “Dual-Sensor”. Do not invent port geometry visible from the front.

**Illustration implementation:** Use a simplified vector-style SAMO silhouette, an upper housing and two vertically arranged lenses. A laptop sits to the right. Show a magnified left-rear USB callout with a vertical capsule-shaped opening, labeled `USB (Left-Rear)`. Route the cable from that actual upper-housing location toward the laptop (behind/below the silhouette if needed). No floating cable endpoint or second fictitious port. Use the technical schematic below for routing; it is not a dimensioned mechanical drawing.

Animate the plug moving toward the port and a subtle blue pulse along the cable using QML `SequentialAnimation`/`NumberAnimation`. Loop while disconnected; stop after verification succeeds. Do not show an actual connected/checkmark state merely because an instructional animation reaches its end. Provide a static reduced-motion alternative.

**Default copy:**

- Title: `Connect your SAMO`
- Instruction: `Please connect your SAMO camera to your computer using a USB data cable.`
- Status: `Waiting for SAMO device...`
- Hint: `Make sure your SAMO is powered on.`
- Buttons: `Troubleshooting`, `Next` (disabled until verified).

**Behavior:**

1. Start monitoring USB on application launch; enumerate existing devices immediately.
2. Enumerate with libusb on a worker and accept VID `0x05C6` with PID `0x901D` or `0x901E`. USB discovery only checks descriptors; do not require Windows USB serial resolution.
3. Query bundled `adb devices -l`. After USB VID/PID discovery succeeds, a single online `device` entry confirms connection. Use its ADB-reported serial for subsequent commands. Do not compare it with a USB/PnP serial, require a usb: field, or check the product field. Unauthorized, offline, absent and multiple online entries keep Next disabled. Network and emulator entries do not qualify for this USB workflow.
4. Normal installed shortcuts start this real connection flow. Demo mode is explicit through `--demo`. Connection-only enablement does not approve log access or driver installation. Driver-installation work remains dependent on a supplied signed package.
5. Show the detected serial and enable Next after both USB and ADB checks pass. Firmware identity and version reads are a later step; do not require `/etc/aerora-version` to establish the initial connection or fabricate a firmware value. Multiple candidates require explicit selection; multiple online ADB devices must not be selected automatically.
6. Update status after disconnect/reconnect. Troubleshooting must distinguish cable/power, missing driver, unauthorized/offline ADB, unsupported device and installation failures.

### 2.2 Step 2 — Collect Logs

![Collect Logs wireframe](assets/collect-logs-wireframe.svg)

Start collection when the customer presses `Collect Logs` (not automatically on entry). Display current operation, completed/total tasks, progress, cancel and retry. Use indeterminate progress for operations without trustworthy byte totals; never fake a byte-level percentage.

The Collect Logs page must not require scrolling on the supported display matrix.
Keep the original four step names, current operation, task count, progress and
completed archive summary inside the page viewport. Use smaller spacing and card
padding when vertical space is limited; omit redundant introductory/help text in
that compact layout. Keep the archive filename and size visible, elide long paths
instead of expanding the page, and expose the full path through a tooltip and
`Open Log Folder`. Navigation and actions remain fixed outside the page.

- Collect only approved diagnostic files and commands, using the selected ADB serial for every request.
- Store each collection in a unique temporary workspace; record per-item outcomes.
- Required item failures block normal completion and offer retry; optional item failures produce `Completed with warnings` and a manifest.
- On disconnect, cancel active processes, preserve diagnostic status, offer reconnect/retry for the same device; do not silently switch devices.
- Build ZIP, verify readability and integrity, then publish it to the local output folder. Enable `Next` only when a verified archive exists.
- Provide `Open Log Folder` and `Save As` after success. Keep completed archives independent of device connection and subsequent mail actions.

### 2.3 Step 3 — Contact Support

![Support page wireframe](assets/support-wireframe.svg)

Fields: required `Customer Email`, optional `Issue Description`, read-only device information, ZIP filename/size and local path. The recipient is a configured support email address, not the customer's address. Validate customer email reasonably; do not imply that it changes the sender account in the local mail client.

**Final page design — log use declaration and consent:**

- Keep the third workflow step named `Support`; use `Share diagnostic logs` as the page heading.
- Show device information and the ZIP filename, size and path, followed by a `Log Use and Consent` group immediately before sharing actions. Render the full declaration as wrapping, accessible plain text; do not hide it in a tooltip or external link.
- Declaration copy: `This app does not collect or analyze user data. Diagnostic logs are collected only at your request and used solely to investigate and resolve problems encountered during product use. Logs remain on your computer until you choose to share them with support.`
- Checkbox copy: `I agree to share these logs solely for product troubleshooting.` The checkbox must be unchecked initially; entering the page, collecting logs or loading an archive must never imply agreement.
- Enable `Create Email Draft` only when the current verified archive exists, Customer Email is valid, consent is checked, and no collection/export/mail operation is active. Unchecking consent disables sharing immediately.
- The C++ controller must enforce the same consent requirement, including direct action calls and callbacks after a large-attachment warning. UI button disabling alone is insufficient.
- Consent applies only to the current archive and device. Clear it before every new collection/retry and when a different device invalidates the archive. Do not persist consent across application sessions or silently reuse it for another archive.
- Checking consent must not initiate transmission. The existing sharing mechanism opens a draft with the ZIP attachment; the customer still reviews and sends it in the mail client. A future app-managed upload must enforce this same gate and requires a separately specified destination/API.
- Local collection, `Open Log Folder`, `Save As`, `Back` and `Finish` remain available without sharing consent. Declining consent must not delete the archive or prevent local export. Manual sharing outside the app remains under the customer's control.

The Support form may scroll when its fields, attachment and consent declaration
exceed the available height. Show its vertical scrollbar only when needed; do not
reserve a permanently visible scrollbar when the full form fits. Keep horizontal
scrolling disabled. Keyboard focus must bring the email field, issue field and
consent control into view. Keep Back, Finish and Create Email Draft visible in the
fixed footer while the form scrolls; never hide the consent declaration to save
space.

Actions: `Create Email Draft`, `Open Log Folder`, `Save As`, `Copy Email Content`, `Back`, `Finish`. Use Simple MAPI with a compatible client, opening a compose window with the ZIP attachment and letting the customer confirm/send. Never report mail sent just because a compose window opened. If unavailable or rejected, keep the ZIP and provide manual sending instructions (including for webmail); a `mailto:` link alone cannot reliably attach a local file.

Subject: `[SAMO Technical Support] Diagnostic Logs – <serial>`

```text
Dear SAMO Support Team,

Please find the diagnostic logs attached.

Customer Email: <customer email>
Serial Number: <serial>
Customer Tools Version: <tool version>

Issue Description:
<description>

Attachment: <archive filename>
```

Show attachment size before opening the draft. If larger than a configured warning threshold, warn and offer manual delivery; mail provider limits vary. No automatic email, no stored email credentials, no embedded SMTP secrets.

## 3. Technical stack

| Area | Implementation |
|---|---|
| GUI | Qt 6, Qt Quick, QML, Qt Quick Controls |
| Backend | C++17, QObject, properties, signals/slots |
| Build | CMake, Qt Creator, MSVC x64 |
| USB detection | Windows SetupAPI / Configuration Manager + libusb 1.0 |
| Hotplug | Windows device notifications + bounded polling fallback |
| ADB | Bundled Windows adb.exe and required DLLs, asynchronous QProcess |
| Driver installation | Signed SAMO-compatible driver, PnPUtil + UAC |
| ZIP | libzip, worker thread |
| Email | Windows Simple MAPI, manual fallback |
| Config | JSON, QJsonDocument |
| Paths | QStandardPaths, QDir, QFile |
| Logging | QLoggingCategory, rotating local application log |
| Packaging | windeployqt + Inno Setup |
| Tests | Qt Test + mock services + Windows physical device tests |

Pin the exact Qt, compiler, ADB and third-party library versions after verifying compatibility and redistribution rights. Do not assume a specific Qt release or driver package is already available.

## 4. Architecture and repository structure

```mermaid
flowchart TD
    UI[QML pages and components] --> CTRL[ApplicationController]
    CTRL --> USB[UsbManager]
    CTRL --> DRV[DriverManager]
    CTRL --> ADB[AdbManager]
    CTRL --> LOG[LogCollector]
    CTRL --> ZIP[ArchiveManager]
    CTRL --> MAIL[EmailManager]
    CTRL --> CFG[ConfigManager]
    LOG --> ADB
    USB --> WIN[Windows API / libusb]
    DRV --> WIN
    ADB --> DEV[SAMO QRB5165]
    ZIP --> FS[Local filesystem]
    MAIL --> FS
```

```text
samo-customer-tools/
├── CMakeLists.txt
├── CMakePresets.json
├── README.md
├── CODING_PLAN.md
├── assets/                       # design references only
├── src/
│   ├── main.cpp
│   ├── core/ApplicationController.{h,cpp}
│   ├── core/DeviceInfo.h
│   ├── core/ConfigManager.{h,cpp}
│   ├── usb/UsbManager.{h,cpp}
│   ├── driver/DriverManager.{h,cpp}
│   ├── adb/AdbManager.{h,cpp}
│   ├── logs/LogCollector.{h,cpp}
│   ├── archive/ArchiveManager.{h,cpp}
│   └── email/EmailManager.{h,cpp}
├── qml/
│   ├── Main.qml
│   ├── pages/ConnectPage.qml
│   ├── pages/CollectLogsPage.qml
│   ├── pages/SupportPage.qml
│   └── components/
│       ├── StepIndicator.qml
│       ├── UsbConnectionAnimation.qml
│       ├── ProgressView.qml
│       └── ErrorDialog.qml
├── resources/                   # production icons/vector assets
├── config/{devices,logs,support}.json
├── third_party/                 # pinned dependencies / notices
├── tools/adb/                   # verified redistributable binaries
├── drivers/windows/             # signed driver package
├── installer/setup.iss
└── tests/
```

Use `qt_add_qml_module` and explicit C++/QML registration. Expose controller state through `Q_PROPERTY` and notify signals; expose user actions via slots or `Q_INVOKABLE`. QML must not directly invoke shell commands or write files. Keep platform-specific implementation in service classes; no unnecessary cross-platform abstraction in v1.0.

### 4.1 Service contracts

| Service | Suggested public operations |
|---|---|
| UsbManager | startMonitoring(), stopMonitoring(), enumerateDevices(); devicesChanged |
| DriverManager | checkDriver(device), installDriver(device); installationFinished |
| AdbManager | listDevices(), verifyDevice(serial), executeShell(serial,args), pull(serial,remote,local), cancel(); operationFinished |
| LogCollector | start(device,profile), cancel(), retry(); taskProgress, collectionFinished |
| ArchiveManager | createArchive(workspace,destination), verifyArchive(path); archiveFinished |
| EmailManager | createDraft(request), copyContent(request), openLogFolder(path); draftResult |
| ApplicationController | selectDevice(), installDriver(), next(), back(), collectLogs(), cancel(), createEmailDraft(), saveAs(), finish() |

Use a structured `OperationResult` with status, error code, safe user message and technical details. Track operation IDs to ignore stale callbacks after cancel/reconnect. Keep UI thread nonblocking; use asynchronous QProcess for ADB, worker threads for large file/ZIP tasks, and queued signals to return results.

### 4.2 States and navigation rules

Device states: `Disconnected`, `UsbDetected`, `DriverMissing`, `InstallingDriver`, `AdbConnecting`, `AdbUnauthorized`, `AdbOffline`, `VerifyingDevice`, `UnsupportedDevice`, `Connected`, `Error`.

Collection states: `Idle`, `Collecting`, `Archiving`, `VerifyingArchive`, `Completed`, `CompletedWithWarnings`, `Cancelled`, `Failed`.

Email states: `Ready`, `OpeningDraft`, `DraftOpened`, `ManualRequired`, `Failed`. `DraftOpened` does not mean sent.

Keep device and collection states separate: disconnect after ZIP completion must not prevent export/support. Back navigation during active work requires cancellation confirmation. Clear stale device metadata when selecting a different device, and never accidentally attach an archive from another device.

## 5. USB and ADB implementation

### 5.1 Device profile

`config/devices.json` — current read-only connection profile; full release approval remains separate:

```json
{
  "productionConfirmed": false,
  "connectionEnabled": true,
  "devices": [
    {
      "product": "SAMO",
      "brand": "ACSL",
      "platform": "QRB5165",
      "vid": "0x05C6",
      "pid": "0x901D",
      "pids": ["0x901D", "0x901E"],
      "adbInterfaceNumber": null,
      "versionFile": "/etc/aerora-version"
    }
  ]
}
```

The connection profile retains VID `0x05C6` and accepts the requested PIDs
`0x901D` and `0x901E`. `connectionEnabled` allows only discovery and ADB connection
checks; `productionConfirmed`, driver approval and log approval remain false.
A known ADB interface number is not required for this read-only connection step.
Full firmware identity, interface mapping and production release qualification
remain separate. Connection requires a matching USB VID/PID and one online entry
in the bundled ADB listing. USB and ADB serial equality is not required. Preserve
the serial reported by ADB exactly for all later -s commands.

### 5.2 Driver management

Use libusb descriptors as the VID/PID gate. Serial numbers and product labels
come from ADB only when needed; PnP serial correlation is not part of discovery.
Never claim/detach an interface or change configuration to perform discovery.
Keep enumeration off the UI thread, debounce notifications and poll for recovery.
A future driver-management step may inspect Windows driver/problem status, but
must not infer an online ADB transport merely from a loaded composite driver.

Bundle the genuine signed INF/CAT and any package-required files. Verify package identity, restrict installation to the expected ADB interface and use an absolute path. Example command, executed via a UAC-approved elevated helper:

```powershell
pnputil /add-driver "C:\Program Files\SAMO Customer Tools\drivers\samo_adb.inf" /install
```

This stages/installs a driver package; verify the target device status afterward, as success exit alone is insufficient. Do not replace the USB composite parent or UVC interface driver, disable signature enforcement, or install unsigned/test drivers. Handle UAC refusal and required reconnect/reboot. Do not claim a driver is available until supplied by the project owner.

### 5.3 Bundled ADB

```text
tools/adb/
├── adb.exe
├── AdbWinApi.dll
└── AdbWinUsbApi.dll
```

Use an absolute executable path resolved from the installation directory (`QCoreApplication::applicationDirPath()`), not PATH or the working directory. Verify the bundled version and handle conflicting host ADB servers without killing unrelated tools' sessions. Prefer a validated isolated server configuration if required; do not expose ADB over the network. Filter to USB transports; correlate device serial with the Windows USB candidate; require explicit selection if mapping is ambiguous.

```bash
adb start-server
adb devices -l
adb -s <serial> shell cat /etc/aerora-version
```

Example device version file:

```ini
PRODUCTBRAND=ACSL
PRODUCTNAME=SAMO
BUILDNAME=v1.6-2-gdf2b6ed
SDK_VERSION=1.6.2
```

Parse key/value records without evaluating them as code. Confirm `PRODUCTNAME=SAMO`; validate expected brand/platform fields if supported. Keep firmware version and build name distinct. Every device-specific command uses `-s <serial>`. Use QProcess argument lists, not shell concatenation; capture stdout/stderr, exit status, timeouts and cancellation. Do not use `adb root`, `remount`, `push`, or commands that change firmware/configuration. Confirm production adbd availability, authorization and read permissions.

## 6. Log collection and archive

### 6.1 Configurable allowlist

`config/logs.json` — `/data/camera` is the confirmed product log directory. Pull the entire directory recursively, including all files, nested subdirectories, empty directories and hidden log files, into `camera/` in the local workspace. Do not limit collection to `/data/camera/log` or pull USB logs separately; those files are already included in the directory tree. The confirmed collection profile pulls `/etc/aerora-version` and `/etc/gimbal-version` first, followed by `/data/camera`. All three items are required. Additional diagnostic items and production limits remain subject to release qualification.

Keep the existing UI steps: "SAMO connection verified", "Camera and device version logs", "System diagnostics", and "Create and verify ZIP archive". The version step groups both version-file pulls; the diagnostics step collects the complete camera directory. The final step packages all collected files in one ZIP and verifies its integrity.

```json
{
  "approved": true,
  "profileVersion": 3,
  "items": [
    {"id":"version","type":"pull","remote":"/etc/aerora-version","local":"device/aerora-version","required":true},
    {"id":"gimbal-version","type":"pull","remote":"/etc/gimbal-version","local":"device/gimbal-version","required":true},
    {"id":"camera","type":"pull","remote":"/data/camera","local":"camera","required":true}
  ]
}
```

The user-confirmed three-pull profile is enabled for collection. Verify device read permissions and retention/size limits during release qualification; additional commands are not part of the default profile. The firmware must keep `/data/camera` dedicated to product diagnostics; the application pulls its entire contents without filtering filenames or extensions. `/var/log` is a possible source, but do not recursively pull it wholesale without privacy review and an explicit allowlist. Optional additional diagnostics: `uname -a`, `df -h`, `free -m`, bounded `journalctl -b --no-pager -n <approved-limit>`. Restrict commands to known approved read-only operations; do not accept arbitrary customer shell input. The product diagnostic directory and approved system outputs must not contain images/video, encryption keys, credentials or unrelated personal data. Review the device logging policy for sensitive content before release; do not claim that recursive pull performs content redaction.

Example pull:

```bash
adb -s <serial> pull /etc/aerora-version <local-workspace>/device/aerora-version
adb -s <serial> pull /etc/gimbal-version <local-workspace>/device/gimbal-version
adb -s <serial> pull /data/camera <local-workspace>/camera
```

Create required local parent directories, leaving the `camera` destination absent before the directory pull so the archive contains `camera/<device-relative-path>` rather than `camera/camera/...`. A failed or incomplete required directory pull must block publication rather than silently omit files. Set bounded per-operation timeouts, size limits and available disk-space checks. If file size is unknown use indeterminate progress. Record failure reason in manifest and local tool log; do not include secrets in tool logs.

### 6.2 Archive output

Default folder: `Documents/SAMO Customer Tools/Logs/`, resolved using QStandardPaths. Temp workspace: a unique directory under the user's local temporary storage. Use sanitized path components and collision-safe archive names.

Filename example: `SAMO_SN123456_v1.6.4_20261201_114300.zip` (illustrative serial/version/time).

```text
SAMO_SN123456_v1.6.4_20261201_114300.zip
├── manifest.json
├── device/aerora-version
├── device/gimbal-version
├── camera/
│   ├── log/...
│   ├── usb_disconnect.log
│   └── ...
└── tool/collection.log
```

Manifest fields: schema version, tool version, product, selected device serial, firmware/build, UTC collection timestamp, profile version, per-item relative path/status/error/size and overall completion status. Never record credentials or private keys. Validate relative archive paths; do not follow symlinks or path traversal outside the workspace. Create temporary ZIP in destination filesystem, reopen/read entries to verify integrity, atomically rename to final name, then clean up workspace. Do not delete an existing completed archive on failure. Cancelled/failed temporary data should be cleaned according to a documented policy; preserve minimal non-sensitive troubleshooting information.

## 7. Email and file export

`config/support.json`:

```json
{
  "recipient": "",
  "attachmentWarningBytes": 20000000
}
```

Recipient must be supplied by the project owner; empty value blocks email draft creation with a clear message, but manual file export remains available. Threshold is a proposed configurable warning, not a universal provider limit. Use a Unicode-capable Simple MAPI implementation where supported and test actual Windows mail-client behavior (including bitness and non-ASCII paths). Do not assume all Outlook versions or webmail support it. If user cancels, report cancellation without treating it as failure or sent. Use QDesktopServices/native Shell API to open the directory, and QFileDialog for Save As with overwrite confirmation. Never upload logs automatically.

## 8. Build, packaging and installation

Software versions are generated from the nearest reachable `v<major>.<minor>`
release tag and the number of commits after it: `v1.0` plus N commits produces
`1.0.N` (displayed as `v1.0.N` in the UI). The tagged commit is `1.0.0`.
Use the same generated version for the application, manifest, support email,
Windows file metadata and installer. CI must fetch complete history and tags;
missing or shallow Git metadata must fail configuration rather than invent a version.

Provide a Windows x64 CMake preset and README instructions for Qt/MSVC setup. Example build flow (actual preset paths depend on developer environment):

```powershell
cmake --preset windows-msvc-release
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release
```

Use windeployqt with QML module scanning, include Qt Quick plugins, libusb/libzip runtime dependencies, required MSVC runtime, ADB executable and DLLs, signed driver package and configuration. Use Inno Setup to create `SAMO_Customer_Tools_v<generated-version>.exe`. Include license notices and obtain required redistribution permissions, particularly for Qt, ADB and drivers. Sign the executable and installer for production. Normal application operation is non-elevated; only installation tasks requiring elevation should request it. Test the installer on clean Windows VMs with no Qt, Python, ADB or SDK installed. Do not download prerequisites during use. If artifacts are unavailable, build a clearly marked development/demo package only; never label it production-ready.

Use the supplied artwork in `resources/icons/samo-customer-tools.png` as the
application icon. Embed it for Qt windows/taskbar presentation and include a
multi-size ICO in the Windows executable and installer. Desktop and Start menu
shortcuts must use the executable's branded icon, with transparency preserved.

### 8.1 Automatic Microsoft Visual C++ runtime provisioning

Customers must not manually install compiler runtimes. Embed the genuine signed
Microsoft Visual C++ x64 Redistributable in the offline installer. Before copying
application files, inspect the x64 VC runtime Installed/version values in both registry views
and required system DLLs. If missing, damaged or older than the bundled version,
run the bundled redistributable with /install /quiet /norestart and wait. Skip a
compatible or newer installation. Handle success, reboot-required and failure
codes; do not report successful setup if the runtime remains unavailable. Never
uninstall the system-wide runtime when removing this application.

The portable artifact must include the toolchain's redistributable x64 CRT DLLs
next to the executable. Do not treat an inert vc_redist.x64.exe file as sufficient
for portable startup. Record source version, hashes and Microsoft installer
signature metadata. CI must verify runtime file presence and actual loaded module
paths, because Visual Studio on build agents can mask missing dependencies.

### 8.2 Installed directory layout and current ADB scope

Install under `Program Files/SAMO Customer Tools/` by default. The required
application-owned layout is:

```text
SAMO Customer Tools/
├── SAMOCustomerTools.exe
├── tools/
│   └── adb/
│       ├── adb.exe
│       ├── AdbWinApi.dll
│       └── AdbWinUsbApi.dll
├── drivers/
│   ├── samo_adb.inf
│   └── samo_adb.cat
```

The current dependency-delivery scope is ADB only. Bundle the three Windows ADB
files from the same user-supplied Android SDK Platform-Tools 35.0.2 package;
exclude fastboot and all unrelated Platform-Tools utilities. Retain the original
package notices, version metadata and SHA-256 hashes under `third_party/adb/`.
Copy the ADB files into the project, build output and installed application tree.
The installer must deploy them locally; customers must not install ADB separately
or change the system PATH. Always resolve the bundled executable relative to
`SAMOCustomerTools.exe`, independent of the current working directory.

The driver INF/CAT entries show the reserved future locations. No driver binaries
are supplied in this ADB-only increment, and driver approval remains disabled.
Do not create placeholder INF/CAT files or install an unapproved driver. When the
signed package is supplied, use these root-level drivers paths in configuration.

This tree highlights application-specific files, not every deployed runtime file.
Qt/MSVC and existing native library dependencies, QML modules, configuration and
license notices must still be installed. Packaging must verify the three ADB
hashes and run the staged `adb.exe version` on Windows without relying on a
separately installed Android SDK. This is a binary dependency check and does not
establish a device connection or imply successful hardware qualification.

## 9. Implementation sequence for Codex

Work incrementally. Build and run tests at each checkpoint; do not implement all modules as one monolithic change. Use mock device services in a clearly marked development/demo mode; never report fake device or collection success in the production mode.

| Phase | Deliverable | Completion gate |
|---|---|---|
| 0 | Inspect repository, confirm build tools, dependency plan, document unresolved inputs | CMake strategy and blockers recorded |
| 1 | Qt project, QML three-page shell, vector connection animation, mock services | GUI launches; navigation and state tests pass |
| 2 | SetupAPI/libusb enumeration, device notifications, bundled ADB wrapper, identity verification | Real SAMO recognized; wrong/ambiguous devices rejected |
| 3 | Driver detection and elevated installation workflow | Clean Windows system can install approved driver; UVC remains functional |
| 4 | Configured log collector, progress/cancel/retry, verified ZIP, local export | Real log archive generated, read-only device behavior verified |
| 5 | Support form, Simple MAPI compose, manual fallback | Attachment tested in compatible client; manual export always works |
| 6 | Installer, end-to-end tests, documentation, release checklist | Clean Windows 10/11 test results and known issues recorded |

**Codex execution rules:** inspect existing repository first and preserve existing code; create small coherent changes; do not fabricate hardware IDs, binaries, signed drivers, mail addresses or test results. If real hardware/driver/mail clients are unavailable, implement interfaces and mocks, document gaps, and continue with independent work. Use `TODO` only for genuine external dependencies, not core functionality. Do not perform firmware changes or automatically send customer data. Maintain README, configuration examples and tests; report files changed, build/test commands, results and remaining blockers. Build/package only on a suitable Windows environment; do not claim Windows verification from Linux-only compilation.

## 10. Acceptance criteria / test matrix

| ID | Scenario | Expected result |
|---|---|---|
| A01 | Clean Windows 10/11 x64, no ADB/Qt | Installer includes runtime and launches without separate downloads |
| A02 | No camera, cable unplugged | Waiting state; Next disabled; guidance animation active |
| A03 | SAMO USB present, no ADB driver | Detect candidate and prompt for approved driver installation |
| A04 | UAC accepted/declined; driver install error | Correct outcome; no silent elevation or false success |
| A05 | Composite device with UVC | ADB works after driver installation; UVC still works |
| A06 | Wrong VID/PID or product; multiple devices | Reject unsupported device; require unambiguous selection |
| A07 | ADB unauthorized/offline | Specific message, Next disabled, retry available |
| A08 | Verified SAMO | Show the actual ADB serial without redundant product or firmware fields; Next enabled |
| A09 | Log collection offline | Approved logs copied, progress accurate, UI responsive |
| A10 | Required/optional log missing | Required failure blocks; optional failure recorded as warning |
| A11 | USB disconnect mid-pull/cancel/retry | Safe cancellation; retry targets same device only |
| A12 | Full disk, inaccessible path, corrupt ZIP | Clear failure; no verified success or damaged published ZIP |
| A13 | Successful ZIP, then disconnect | Support/export remain available; archive persists |
| A14 | Non-ASCII user paths, spaces, repeated collection | Valid output and no accidental overwrite |
| A15 | Valid customer email, supported mail client | Draft opens with correct recipient, body and actual ZIP attachment |
| A16 | No client, canceled draft, oversize ZIP | Clear manual fallback; ZIP retained; no claim of sending |
| A17 | Save As/Open Log Folder | Correct local file available to customer |
| A18 | Privacy and security | No automatic transmission, no unapproved files, no device writes |
| A19 | 1080p, 2K and 4K at 100%, 150% and 200% scaling | Normal and maximized Connect and Collect Logs pages keep critical content visible without scrollbars or clipping; Support scrolls only as needed with accessible consent focus and a fixed action footer; compact title and step spacing; lower resolutions excluded; correct left-rear vertical USB schematic |
| A20 | Fresh install/uninstall | No missing DLLs; no unintended removal of customer archives or other drivers |
| A21 | Support page opens with a verified archive | Full log-use declaration visible; consent unchecked; sharing action disabled |
| A22 | Customer agrees, declines or calls sharing directly without agreement | Only explicit agreement permits app-initiated sharing; backend blocks attempts without consent; checking consent alone sends nothing |
| A23 | Consent revoked, new collection/retry or different device | Sharing disabled on revocation; new archive/device requires fresh consent; local ZIP/export remain available |
| A24 | Recursive `/data/camera` collection | Root, nested and hidden log files preserved in `camera/`; no duplicate nesting or separate duplicate USB item |

## 11. Inputs required before production release

- Actual SAMO production VID/PID, USB interface descriptors and serial mapping; validate QRB5165/SAMO device identification.
- Approved signed Windows ADB driver package and redistribution authorization; confirm it preserves UVC.
- Production ADB availability, permissions, approved log paths/commands, required/optional policy and size/privacy limits.
- Official support email address and mail clients to qualify.
- Exact Qt/MSVC/library/ADB versions and dependency licenses; installer signing credentials provided through secure release infrastructure, not committed.
- Hardware-owner approval of the final USB illustration and cable routing.

These are release blockers, not reasons to delay building the UI or mock-backed services. The plan does not claim that any hardware integration, driver installation, packaging or email behavior has already been tested.

## 12. Future extension (not v1.0)

The service-based design may later support firmware upgrades, additional diagnostics and configuration. Do not implement those features in this release.
