# Implementation Verification

Date: 2026-12-01. Platform actually tested: Ubuntu 22.04 x86_64.
Windows production qualification has not been performed.

## Implemented deliverables

- CMake project, Windows MSVC x64 and host-development presets.
- Qt Quick three-page workflow, centralized Theme, scaled illustrated USB guidance,
  reduced motion, keyboard controls, error and cancellation confirmations.
- Separate USB, driver, ADB, collection, ZIP and email services with a QObject controller.
- Explicit demo mode with synthetic data; production configuration defaults disabled.
- Read-only allowlists, validated paths, disk/size/output/timeout limits, cancellation,
  retry, manifests, worker ZIP verification and atomic publication/export.
- Unicode Simple MAPI compose and manual fallback interfaces.
- Windows deployment and Inno Setup scripts with separate development labeling.
- English README, local SAMO Customer Tools coding style, agent instructions,
  worked examples and downloaded upstream style-tool references.

## Host toolchain

- Qt 6.2.4, GCC 11.3, C++17.
- libzip 1.7.3, zlib 1.2.11.
- libusb 1.0.25 system headers and the pre-existing host 1.0.29 runtime.
- Qt development packages were extracted under `/tmp/samo-qt/root` because the
  host had no Qt SDK and system package installation required an unavailable password.
  No system packages were installed or replaced.
- clang-format 23.1.5 with the local style configuration; Qt 6.2.4 qmlformat.

These are host validation dependencies, not a Windows release version lock.

## Build and test commands executed

```sh
LD_LIBRARY_PATH=/tmp/samo-qt/root/usr/lib/x86_64-linux-gnu \
cmake -S . -B build -G Ninja \
  -DSAMO_DEVELOPMENT_BUILD=ON -DCMAKE_PREFIX_PATH=/tmp/samo-qt/root/usr

LD_LIBRARY_PATH=/tmp/samo-qt/root/usr/lib/x86_64-linux-gnu \
cmake --build build -j 6

LD_LIBRARY_PATH=/tmp/samo-qt/root/usr/lib/x86_64-linux-gnu \
QT_PLUGIN_PATH=/tmp/samo-qt/root/usr/lib/x86_64-linux-gnu/qt6/plugins \
QML2_IMPORT_PATH=/tmp/samo-qt/root/usr/lib/x86_64-linux-gnu/qt6/qml \
ctest --test-dir build --output-on-failure

clang-format --dry-run --Werror \
  $(rg --files src tests tools/coding-style -g '*.h' -g '*.cc')
```

Result: build passed; **3/3 CTest suites passed**. Core tests cover configuration,
paths, identity, Windows-native USB serial correlation, transport filtering,
process timeout/cancellation, required/optional collection outcomes, deferred
reconnection, changing devices after failure, ZIP creation/integrity/export,
archive persistence and email address validation.

The QML startup test rejects runtime binding/type/import errors. The full demo
workflow also opens and accepts the Back cancellation dialog, retries collection,
verifies the archive and reaches Support. Smoke archives use a temporary directory.

Screenshots were rendered in an Xvfb X11 session using the software backend and
visually inspected for the connection schematic and Support page. Offscreen
platform window capture was unavailable; Xvfb capture succeeded.

C++ formatting checks passed. Project source/docs were checked for unintended
non-English text. All 15 downloaded upstream files matched the recorded SHA-256
values. Originals are under `docs/reference/upstream`; the active project guide
and examples use the SAMO Customer Tools name and C++17 conventions.

## Review corrections

A separate code review identified and corrected Windows SDK include ordering,
native Windows ADB output lacking `usb:`, invalid-configuration retry bypass,
reconnection deferred during archive/cancel, case-insensitive reserved metadata
paths, and stale device retry restrictions. Regression tests cover the
host-testable state and validation defects. Device commands remain serial-bound;
Windows accepts a row without `usb:` only when its conservative serial format
matches the selected physical SetupAPI devnode. Ambiguous mappings are rejected.

## Required Windows acceptance

| Scenarios | Current evidence | Remaining qualification |
| --- | --- | --- |
| A01, A20: clean install/uninstall | Deployment/installer source supplied | Clean Windows 10/11 x64, DLL/runtime completeness, uninstall behavior |
| A02: no device | QML startup and state guards | Approved profile on Windows with no camera |
| A03–A05: missing driver, UAC, UVC | SetupAPI/UAC implementation and source review | Genuine signed package, accept/decline/error/reboot paths, UVC preservation |
| A06–A08: identity and selection | Parser/transport/state tests | Production VID/PID/interface/serial mapping, multiple physical cameras, unauthorized/offline |
| A09–A11: collection and retry | Fake ADB and explicit demo tests | Real approved files, permissions, pull semantics, disconnect during real transfer |
| A12: storage and corrupt ZIP | Corrupt ZIP rejection and failed export preservation | Full disk, blocked folders, large payloads and antivirus interference |
| A13–A14: persistence and paths | Demo persistence, repeated collection, Unicode ZIP tests | Windows non-ASCII profiles, long paths and real disconnects |
| A15–A16: email | Address validation and demo manual fallback | Unicode Simple MAPI, compatible clients/bitness, cancellation and oversize behavior |
| A17: export | Background atomic export test | Native Save As and Explorer interactions |
| A18: privacy | Compiled read-only allowlists, no automatic transmission | Firmware-owner privacy review of actual logs and signed artifacts |
| A19: display | QML tests and default-size screenshots | Windows DPI scaling, keyboard/screen-reader behavior and hardware-owner illustration approval |

## External release inputs

- Confirmed production USB IDs, ADB interface and serial mapping.
- Verified redistributable ADB executable/DLLs and genuine signed driver package.
- Approved log paths, permissions, privacy/retention and capacity policy.
- Official support address and qualified mail-client matrix.
- Exact Windows Qt/MSVC/SDK/library versions, hashes and license notices in
  `third_party/RELEASE-DEPENDENCIES.json`.
- Application/installer signing and recorded clean Windows qualification.

Do not distribute the development package as a production-qualified release.

## 2026-12-02: complete camera logs and sharing consent

The required camera item now pulls the complete `/data/camera` directory into
`camera/`, preserving root, nested and hidden log files and empty directories. The redundant separate
USB log item was removed and profileVersion advanced to 2. Configuration and ADB
share one exact remote-path allowlist. Collection creates only the destination's
parent to avoid `camera/camera` nesting; manifest sizes include hidden files.

The final Support page displays the product-troubleshooting-only declaration and
an unchecked agreement control. The controller blocks sharing without consent,
including the large-attachment continuation. Consent alone sends nothing and is
cleared for new collections or device changes. Local export remains available.
The existing transfer remains a user-reviewed mail draft; no upload API was added.

Regression coverage includes full folder-to-ZIP content checks, manifest sizes,
unchecked/revoked consent, fresh consent after recollection, and QML button/checkbox
bindings. PRD Sections 1.1, 2.3 and 6.1 and acceptance cases A21–A24 specify this design.

## 2026-12-02: Windows CI failure follow-up

The reported Windows run timed out in the aggregate core test after 30 seconds,
passed QML startup, and failed the workflow at its fixed 2.2-second exit deadline.
The offscreen backend also reported that its font directory was unavailable.

A platform-specific archive defect was identified: QTemporaryFile retains its
native handle after close(), and its Windows sharing mode does not include
FILE_SHARE_DELETE. Keeping that object alive while libzip replaces its ZIP file
can block ZIP finalization or publication. Staging now uses a unique temporary
directory on the destination filesystem, with libzip as the sole owner of the
ZIP file handle. Finalization errors retain the libzip explanation.

Reference: [Qt 6.8.3 temporary-file implementation](https://github.com/qt/qtbase/blob/v6.8.3/src/corelib/io/qtemporaryfile.cpp).

The workflow test now exits on completion rather than after a fixed delay, with
an independent 15-second watchdog that reports the active step, page, collection
state and operation on failure. A regression deliberately delays startup by
2.5 seconds: it reproduced exit code 3 before the change and passes afterward.
Core tests use QCoreApplication, unbuffered output and verbose per-test logging;
Windows GUI/package tests use the native Windows platform and software rendering.
The workflow uploads core progress and application logs alongside CTest diagnostics.

Host verification after the fix: CMake build and 4/4 CTest suites passed, including
the delayed workflow; clang-format, actionlint and git diff checks passed. The
30-second outer CTest limit was retained. Windows rerun results are not yet verified.

## 2026-12-02: Git-derived software version

The annotated `v1.0` release anchor was created at `35879e0` and pushed to origin.
Versions now use `<major>.<minor>.<commits since anchor>`, with `v` prefixed only
for display. CMake supplies the version to the application, manifest and support
message; QML reads Qt.application.version. Windows RC metadata and staged Inno
Setup version definitions use that same value. CI checks out complete history
and tags, then names the development artifact using the generated version.

A CMake/Git fixture verifies exact tags, successive commits, a new minor anchor,
unrelated/patch/prerelease tags, Windows component overflow, shallow checkouts
and missing project Git metadata. A runtime test checks the generated format and
support message; QML smoke checks the displayed header against applicationVersion.
CMake tracks Git refs so a new commit updates the next incremental build without
requiring manual cache edits. Source builds require a full Git checkout with tags.

## 2026-12-02: PRD layout and Windows work-area adaptation

The UI follows the supplied reference hierarchy, white/blue/gray styling, chevron
steps, rounded controls, connection illustration, stage list and support form.
The USB drawing retains the required upper-housing left-rear connection rather
than copying the incorrect gimbal cable origin in the style reference. Shared
buttons, fields, checkboxes, cards and status icons centralize the appearance.

Windows keeps its native caption and system controls. WindowGeometry constrains
the outer frame to QScreen.availableGeometry(), restores minimum-size limits per
screen, and reacts to screen/work-area changes and restoration from maximized or
minimized states. Navigation and the application status bar are outside the page
scroll area. Short/narrow layouts use compact spacing and actions. Consent focus
scrolling adapts to very small viewports; all animation respects reduced motion.

Tests cover frame fitting with bottom/side taskbars and negative monitor origins,
normal and compact layout bounds, 150%/200% scale, consent focus visibility,
reference illustration/title order, visible navigation and reduced progress motion.
A separate review identified the missing reduced-motion progress gate; its
regression reproduced failure before the fix. The 200% layout test also exposed
and corrected the consent scroll margin in a very short viewport.

All nine CTest tests passed on the development host. C++ formatting and git diff
whitespace checks passed. A Qt 6.2 nested-layout sizing loop in wrapped cards was
removed by using content-height columns with explicit page-owned widths.

Connect, Collect Logs and Support screenshots were rendered and inspected in Xvfb.
Linux rendering and geometry tests do not replace Windows caption, taskbar, Snap,
monitor-transition or accessibility qualification on actual Windows desktops.

References: [Qt screen work area](https://doc.qt.io/qt-6/qscreen.html#availableGeometry-prop),
[Qt high-DPI coordinates](https://doc.qt.io/qt-6/highdpi.html).

### Reference fidelity refinement

The connection page now embeds the shaded reference-matched artwork, using a
900:312 aspect ratio and translated live labels. The image corrects the cable
origin to the upper housing. QML owns plug/pulse motion and verified connection
state. The workflow smoke check also verifies that the packaged image loads.
Collect Logs and Support use their wireframe header, numbered-step treatment and
36-pixel actions; Support uses the reference heading. See
[artwork provenance and edit prompt](../reference/CONNECTION_ARTWORK.md).

## 2026-12-02: Windows installer artifact in CI

After staging and smoke-testing the deployed application, Windows Build invokes
the Windows runner's Inno Setup compiler on installer/setup.iss. The workflow
fails if compilation fails or the versioned installer is missing or empty, writes
an SHA-256 checksum, and uploads both files as a separate Installer-Development
artifact. The portable Development artifact remains available. This does not
enable production packaging or add signing credentials.

Local validation checks the workflow with actionlint and reviews the compiler
lookup, versioned filename and artifact paths against setup.iss. Inno Setup
compilation, installation and clean Windows qualification require a Windows run.

References: [Windows 2022 runner software](https://github.com/actions/runner-images/blob/main/images/windows/Windows2022-Readme.md),
[Inno Setup compiler](https://jrsoftware.org/inno-setup/documentation/topic_compilercmdline.htm).

## 2026-12-02: Installed QML module lookup regression

Windows run [46794749388](https://github.com/aeroratech/SAMO-Customer-Tools/actions/runs/46794749388)
passed the build-tree CTest suite, then the deployed workflow exited with code 6.
Its application.log reported Theme is not defined and Theme.px is not a function;
the resulting collapsed window failed the layout check at workflow step zero.
The executable's SAMO module was embedded below qrc:/SAMO, but the engine had not
added qrc:/ to its import paths. Build-tree disk metadata masked this omission.

A new samo-installed-workflow CTest installs to an isolated directory and runs
the same demo workflow there. Before the fix it reproduced exit code 6 and the
same Theme errors on the development host. Explicitly registering the embedded
resource import root fixed the isolated run. Native dependencies may remain on
PATH in this regression; the Windows deployment test still checks the fully
staged package with the development dependency paths removed.

All ten development-host CTest tests passed, including the isolated installed
workflow. Windows deployment validation remains a CI check.

The deployed CI process now captures stdout/stderr, prints the last application
log entries even on failure, and uploads its separate process logs. This makes
future native GUI failures visible directly in the job output.

### Windows regression launcher

The first Windows rerun removed all Theme lookup errors. It exposed a separate
launcher issue in the new installed test: CMake execute_process applies SW_HIDE
on Windows, preventing normal GUI layout while the test runs. The wrapper now
sets PATH in its own environment and launches the GUI through cmd /c call, as
[Qt 6.8.3's test helper](https://github.com/qt/qtbase/blob/6.8.3/cmake/QtPublicTestHelpers.cmake)
does. The application and all layout assertions remain unchanged.

## 2026-12-02: Bundled ADB and installed application layout

The project now includes the owner-supplied Windows Platform-Tools 35.0.2 ADB
executable and both companion DLLs. Original NOTICE.txt/source.properties and a
file-size/SHA-256 manifest are retained under third_party/adb. PE import inspection
confirmed the three supplied files use Windows system DLLs and each other; the
other Platform-Tools programs are excluded. The supplied binaries are PE32/x86
helpers; the application remains Windows x64.

Windows output is named SAMOCustomerTools.exe. Driver package source files remain
under drivers/windows, but their installed location is drivers/ and configuration
uses drivers/samo_adb.inf and drivers/samo_adb.cat. Genuine driver artifacts remain
unavailable and unapproved. The PRD records the installed tree and ADB-only scope.

Local checks verify byte-for-byte equality with the download, all manifest hashes,
missing/corrupt DLL rejection and workflow syntax. CTest checks the source ADB
bundle and the isolated installed copy. Windows CI stages the bundle, verifies
hashes and runs adb version with the SDK removed from PATH, then actually installs
the generated Inno Setup package into a temporary directory, checks installed ADB
hashes/version and desktop shortcut target, and uninstalls the test copy. These
checks do not claim USB communication, driver installation or production approval.

## 2026-12-02: Supplied application icon

The original user-supplied samo_customer_tools.png is preserved under
resources/icons. A transparent ICO contains 11 sizes from 16 through 256 pixels.
QApplication loads the embedded PNG for windows/taskbar presentation. The Windows
resource and Inno Setup embed the ICO so executable, installer and shortcuts use
the same artwork. RC rebuild dependencies include the icon file.

Local verification checks exact source PNG bytes, transparency and all ICO sizes,
plus C++ formatting and patch whitespace. The workflow smoke test verifies the
window icon loads from installed application resources. Windows CI compiles the
RC and installer; native shell appearance still requires desktop inspection.

## 2026-12-02: First real USB/ADB connection increment

Normal Windows startup now enables asynchronous libusb descriptor discovery for
VID 0x05C6 with PID 0x901D or 0x901E. A worker owns each libusb context and frees
its list/context through scope guards; discovery does not claim or detach USB
interfaces. Windows physical USB devnodes supplement serial resolution only for
libusb-confirmed VID/PID pairs. Generated location IDs are not treated as serials.

The controller queries bundled adb devices -l and requires one physical serial
and one matching online transport before Connected/Next. Unauthorized, offline,
missing, unknown and duplicate serial/transport cases remain blocked. Old
callbacks cannot restore a connection after unplug. This increment does not read
firmware metadata as part of establishing connectivity. Connection enablement is
separate from full production, driver and log approvals, which remain disabled.

Shortcuts launch real detection without --demo. Explicit --demo still isolates
synthetic workflows and existing CI. The installer smoke check verifies the
normal shortcut has no demo arguments.

Tests reproduced failures in the old version/identity gate, ignored invalid PID
lists and duplicate-serial handling before their fixes. Fixtures cover both PIDs,
wrong VID/PID, physical/interface/generated Windows IDs, USB/ADB matching and
stale callbacks. A controller integration test invokes only devices -l through
the explicit fake ADB executable, including selection, unplug and reconnect.
Host tests do not establish successful physical device connection or USB driver
compatibility; actual Windows hardware must validate the supplied identifiers
and physical serial mapping.

All eleven development-host CTest entries passed after the connection changes.
C++ formatting, workflow validation and patch whitespace checks passed. A legacy
Demo shortcut is seeded by the Windows installer smoke test; installation must
remove it and create the normal shortcut with an empty argument list.

## 2026-12-02: Missing MSVC runtime regression

Inspection of the published v1.0.15 portable archive found vc_redist.x64.exe but
no msvcp140.dll. windeployqt --compiler-runtime supplied an installer that setup
never executed; Visual Studio's system runtime masked this on the CI worker.
The new deployment verifier reproduced the missing-file failure against that
archive before packaging changes.

Deployment now copies x64 CRT DLLs only from Visual Studio's Redist directory,
records hashes, validates PE architecture and embeds a Microsoft-signed offline
VC Redistributable with version metadata. The portable archive uses the local
DLLs. Inno Setup excludes them from the installed application and checks x64 runtime keys in both
registry views and native system DLLs; missing/outdated installations run
the bundled prerequisite silently and verify the result before application setup.
Runtime installation errors block setup; reboot-required is propagated; shared
runtimes are not removed on app uninstall.

CI checks the loaded runtime module paths for both portable and installed GUI
processes, preventing globally preinstalled DLLs from masking a broken portable
package. Its installer smoke test covers a system with a pre-existing runtime;
the absent-runtime and reboot paths still require a clean Windows VM.

References: [Microsoft deployment methods](https://learn.microsoft.com/en-us/cpp/windows/choosing-a-deployment-method),
[redistributable installation and registry checks](https://learn.microsoft.com/en-us/cpp/windows/redistributing-visual-cpp-files).

The installer removes obsolete CRT DLLs only from its own app directory during
upgrade. CI seeds an old app-local msvcp140.dll before installation and requires
its removal, then verifies that the installed process uses System32. This avoids
a stale local DLL overriding an updated shared runtime.

### Runtime script comment correction

The first prerequisite installer compilation failed at the included code file's
first line because it used an Inno section-style semicolon comment inside Pascal
code. The comment now uses Pascal // syntax. PowerShell/YAML validation does not
validate Pascal; actual ISCC compilation remains the required check.

## 2026-12-02: Simplified USB/ADB matching

The owner clarified that connection needs only a matching libusb VID/PID and an
online ADB entry. Removed USB/PnP serial correlation and USB string reads. The
controller now stores the online ADB serial exactly; it does not require usb:
or product fields. Multiple online entries are not chosen automatically, and
unauthorized/offline/missing entries remain separate states.

A regression using the reported qrb5165 listing format with a synthetic serial
and a plain serial/device row
failed under the old matching rules, then passed after simplification. Recovery
and retry tests now exercise an explicit fake ADB process rather than relying
on a synthetic physical serial. No actual device/hardware results are inferred
from these test fixtures.

## 2026-12-02: Version files and camera diagnostics

The confirmed collection profile is enabled for three required ADB pulls, in
order: `/etc/aerora-version`, `/etc/gimbal-version`, then the complete
`/data/camera` directory. The original UI step labels are preserved. Both version
files belong to the version step; the camera directory belongs to the following
diagnostics step. Default collection no longer runs the additional shell commands.

Regression tests first failed against the disabled profile, then passed with the
confirmed profile. A fake ADB collection verifies that both version files, nested
and hidden camera files, and empty directories are included in one ZIP. Required
pull failure blocks completion and removes the partial workspace. A separate test
profile retains coverage for optional diagnostic failures. These are host tests
with synthetic fixtures, not hardware or Windows qualification results.

## 2026-12-07: Connect page without scrolling

Reproduced the status card extending beyond the page viewport in the compact
layout. Replaced the Connect ScrollView with a height-constrained layout; the
illustration yields height to the title, instruction, selector, status and
recovery actions. Reduced heading and step-indicator vertical spacing. The
Support page retains scrolling for its form and consent controls.

Smoke checks now verify visible connection text and actions against the page
viewport, including startup without a connected device. Added compact and
maximized startup cases. The 13 host CTest cases passed. A separate Xvfb/xcb
matrix exercised normal and maximized windows at each combination below:

| Physical display | Display scaling | Connect layout checks |
| --- | --- | --- |
| 1920 x 1080 | 100%, 150%, 200% | 6 passed |
| 2560 x 1440 | 100%, 150%, 200% | 6 passed |
| 3840 x 2160 | 100%, 150%, 200% | 6 passed |

All 18 processes passed viewport checks and screenshots were reviewed at the
supported resolutions. Fractional-DPR screenshot allocation can round up by one
physical pixel; viewport checks use logical coordinates. Linux startup shows the
unsupported-platform recovery state, so these checks exercise a multiline status
and recovery button without fabricating hardware success. They are host layout
validation, not Windows taskbar/DPI or device qualification. Native Windows CTest
runs exercise the same startup bounds assertions. Displays below 1080p are out
of scope for the requested display matrix.

## 2026-12-07: High-DPI CI screen qualification

The Windows run 47734240568 passed 12 of 13 tests. Its 200% compact demo case
failed the connection bounds assertion: the status card ended at logical y=283,
while the page viewport ended at y=246 and was only 148 logical pixels high.
This runner display does not represent the supported 1080p-and-above matrix.

Scaled display cases now check physical screen dimensions before running their
workflow. A display below 1920 x 1080 returns 77, which CTest reports as skipped.
The qualification log records physical size, logical size and device pixel ratio.
This guard applies only to the explicitly marked display tests; production
startup and the other workflow/bounds assertions are unchanged. Supported 1080p
screens remain eligible at 200% even though their logical desktop is smaller.

Host verification: 11 CTest cases passed and two display cases were explicitly
skipped on the default undersized offscreen screen. An Xvfb/xcb reproduction at
1024 x 660 and 200% still fails the original bounds assertion without the guard
(exit 6), and correctly skips with qualification enabled (exit 77). The same
qualified demo workflows completed at 1920 x 1080, 2560 x 1440 and 3840 x 2160,
each at 100%, 150% and 200% (nine passed, none skipped). These host results do not
replace native Windows display qualification. PRD acceptance criteria record
the supported matrix and explicitly exclude lower resolutions.

## 2026-12-07: Collect Logs and Support scrolling review

Strengthening the collection bounds checks reproduced a second issue at 1080p
and 200%: the progress area ended outside the page viewport. Collect Logs now
uses a fixed layout with compact checklist spacing/padding for short viewports.
The original stage labels, live progress and archive summary remain visible.
Redundant help text and the separate path line are omitted in the compact
layout; the full path remains available through the archive tooltip and folder
action. Long output names/paths are elided rather than growing the page.

Support previously forced its vertical scrollbar on. It now exposes scrolling
only when form content exceeds the viewport, retaining keyboard-driven consent
visibility and the fixed navigation/action footer. The consent declaration is
preserved. Smoke checks verify collection bounds during collection and after
completion, and verify that a fitting Support form has no visible scrollbar.

Host checks: all 18 combinations of 1080p/2K/4K, 100%/150%/200% scaling and
normal/maximized windows completed the three-page workflow. This includes
collection viewport bounds, Support consent focus and sharing enable/revoke.
The host CTest suite had 11 passed and two low-resolution display cases skipped;
the installed and QML workflows passed again after the final scrollbar change.
PRD sections 2.2/2.3 and acceptance A19 specify the intended behavior.

The preceding Windows fix was verified in run 47735304936: the runner reported
approximately 1024 x 768 physical pixels, both scaled display cases were skipped,
and the workflow succeeded with v1.0.23 installer and portable artifacts. This
result predates the additional Collect Logs/Support UI changes above.
