# Qt/QML implementation plan

Spec: ../requirement/PRD.md. User authorized implementation of this existing specification.
Architecture: Qt 6 Quick module + QObject controller; separate asynchronous USB, ADB,
collection, archive and mail services. C++17, CMake, libzip, libusb. Windows x64 is the
production target; other hosts support explicitly marked demo and automated tests only.

1. [x] Core/configuration and test harness: strict profile validation, identity parser,
   safe relative paths, read-only command allowlist, Qt Test.
2. [x] Device services: SetupAPI discovery and notifications, serial correlation,
   async bounded ADB requests, conservative signed-driver installation.
3. [x] Collection/archive: unique workspace, per-item results, limits, cancellation,
   worker ZIP creation, CRC verification and atomic publication.
4. [x] Controller and QML: three pages, state/navigation guards, USB schematic,
   accessibility, reduced motion, explicit demo and manual support fallback.
5. [x] Windows packaging, presets, README and verification report.

Review focus: stale callbacks after reconnect/cancel; another device's archive;
Unicode paths and symlinks; missing external release artifacts; disk/size/timeout
failures. Unit/integration tests cover these where host-independent. Hardware, UAC,
MAPI and installer behavior require Windows qualification.

## Execution record
- Repository contains only docs, no Git metadata or existing build. Work in requested
  directory; no worktree/commits can be created without inventing a repository.
- Production inputs are provisional. Defaults remain disabled pending confirmation.
- Host initially had no Qt SDK. Qt 6.2.4 was extracted locally for validation
  without modifying system packages. Host CMake build and all three CTest suites passed.

- User added English-only files and the Samo Customer Tools coding-style requirement.
  Source extensions use .cc, private names use leading underscores, formatting uses
  the downloaded configuration, and Theme centralizes colors/font-relative sizes.
- Downloaded the guide's 15 direct supporting files at a pinned revision with hashes;
  preserved original reference snapshots and supplied project-adapted examples.
- Separate code review completed; important findings were corrected with regression tests.
- All checkboxes represent implemented source deliverables, not Windows acceptance.
  Hardware, UAC, mail-client and installer gates remain open in VERIFICATION.md.
