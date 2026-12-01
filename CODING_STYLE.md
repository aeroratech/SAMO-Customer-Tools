# Samo Customer Tools Coding Style Guide

This guide defines coding conventions for Samo Customer Tools. Read
[AGENTS.md](AGENTS.md) for architecture, build commands and agent instructions.

Adapted from the [upstream coding style guide](https://github.com/mavlink/qgroundcontrol/blob/master/CODING_STYLE.md).
The downloaded original and its supporting files are preserved in
[docs/reference/upstream](docs/reference/upstream/). Source revision, URLs and
SHA-256 values are recorded in [SOURCE.json](docs/reference/upstream/SOURCE.json).

Worked examples:

- [CodingStyle.h](tools/coding-style/CodingStyle.h)
- [CodingStyle.cc](tools/coding-style/CodingStyle.cc)
- [CodingStyle.qml](tools/coding-style/CodingStyle.qml)

## General

- Use English for documentation, comments, identifiers, UI copy and commit messages.
- Use UTF-8, LF line endings, four spaces and no tabs.
- Target at most 120 columns, using the repository formatting configuration.
- Prefer the smallest focused solution that meets the current requirements.
- Keep each file responsible for one cohesive part of the application.

## Comments

Prefer clear names and small functions over narration. Explain non-obvious intent,
constraints or trade-offs. Keep comments concise and update them with the code.
Use `///` for useful public class/API documentation, without repeating obvious
member behavior.

## Naming conventions

| Element | Convention | Example |
| --- | --- | --- |
| Classes | PascalCase | `DeviceManager` |
| Methods and functions | camelCase | `selectDevice()` |
| Variables | camelCase | `deviceSerial` |
| Private members and methods | Leading underscore | `_deviceList`, `_refresh()` |
| Constants | UPPER_SNAKE_CASE | `MAX_RETRY_COUNT` |
| Scoped enums | PascalCase | `enum class DeviceState` |
| Files | ClassName.h / ClassName.cc | `DeviceManager.h`, `DeviceManager.cc` |

## C++ style

### Headers and declarations

Use `#pragma once`. Group system/standard-library, Qt module-qualified, and project
includes; the formatter may put a source file's own header first. Keep Windows SDK
`windows.h` before headers that require its types; mark that group unsorted.

```cpp
#pragma once

#include <memory>

#include <QtCore/QObject>
#include <QtCore/QString>

#include "DeviceInfo.h"
```

Order class contents as QObject/QML/property declarations, public constructors and
enums, public methods/getters/setters, signals, public slots, protected members,
private slots, private methods, then private members. Use protected state only for
intentional base classes. Expose only the minimum public interface.

### Braces and initialization

Put class and function opening braces on a new line; control-statement braces stay
on the same line. Always use braces for `if`, `else if` and `else`, even for one
statement. Keep their bodies on separate lines.

```cpp
DeviceManager::DeviceManager(QObject* parent, const QString& serial)
    : QObject(parent)
    , _serial(serial)
{
    if (_serial.isEmpty()) {
        return;
    }
}
```

Put each initializer on a separate line, in declaration order. Align multiline
function parameters. Prefer early validation and explicit recoverable errors over
production `Q_ASSERT` checks.

### C++17

The project uses C++17. Use RAII, smart pointers, scoped enums, `constexpr`, and
`[[nodiscard]]` when ignoring a result would be a mistake. Do not introduce
C++20-only ranges, `std::span`, or designated initializers.

### Logging

Use Qt logging categories rather than uncategorized `qDebug()`:

- `qCDebug`: optional diagnostic events.
- `qCWarning`: unusual but handled failures.
- `qCCritical`: programming errors that require correction.

Declare categories with `Q_DECLARE_LOGGING_CATEGORY` and define them with
`Q_LOGGING_CATEGORY`, using names such as `Core.DeviceManager`. Avoid redundant
function-name prefixes. Stream related values on aligned continuation lines.
Never log customer diagnostic payloads, credentials, private keys or issue text.

## Qt 6 and QML integration

Expose state with `Q_PROPERTY` and notify signals; emit the signal when its value
changes. Use slots or `Q_INVOKABLE` for user actions. Register C++ types explicitly;
the current application singleton uses `qmlRegisterSingletonInstance`, supported
by the minimum Qt 6.2 SDK. Null-check optional QObject references before use.

### QML file structure

Order each object as:

1. `id`.
2. Public properties.
3. Private properties with a leading underscore.
4. Signals.
5. Functions.
6. Inherited/object properties.
7. Visual children.
8. Connections.
9. Completion handler.

Use Qt Quick Controls and the local Theme singleton. Wrap user-visible copy in
`qsTr()`. Treat device-provided text as plain text. Use font-relative dimensions
and centralized colors; the USB schematic may use a fixed coordinate grid scaled
as one illustration. Keep keyboard focus and accessibility labels meaningful.

```qml
import QtQuick
import QtQuick.Controls
import SAMO 1.0

Item {
    id: root

    property var controller: null
    readonly property bool _ready: controller !== null

    width: Theme.fontHeight * 20

    Button {
        enabled: root._ready
        text: qsTr("Retry")
        onClicked: root.controller.retry()
    }

    Connections {
        target: root.controller

        function onChanged() {
            // React only when a declarative binding cannot express the behavior.
        }
    }
}
```

Use Qt 6 `function onSignalName()` inside Connections, rather than the deprecated
`onSignalName: { ... }` syntax. QML must not execute commands or write files.

## Common pitfalls

- Never assume only one device exists; require explicit unambiguous selection.
- Ignore callbacks from cancelled or replaced operations.
- Keep every archive attached to its original device metadata.
- Use asynchronous QProcess and workers so device/file operations do not freeze the UI.
- Keep production and demo behavior visibly separate.
- Do not enable provisional USB IDs, unapproved drivers or unreviewed log profiles.
- Preserve completed ZIPs when the cable disconnects or email composition fails.

## Formatting and analysis tools

Active project configuration:

- [.clang-format](.clang-format): C++ formatting, copied from the upstream guide's repository.
- [.qmlformat.ini](.qmlformat.ini): QML formatting, copied from the same source.
- [.editorconfig](.editorconfig): local editor defaults.

Downloaded supporting references include `.clang-tidy`, `.qmllint.ini`,
`ruff.toml`, `.pre-commit-config.yaml`, the upstream editor configuration,
`tools/README.md`, `tools/uv.lock`, the original worked examples and the linked
constructor example. See [reference notes](docs/reference/README.md).
Their original application hooks are reference material, not SAMO build commands.

Format new files with `clang-format -i` and `qmlformat -i`. Check C++ formatting
with `clang-format --dry-run --Werror`. Follow the build/test commands in AGENTS.md.
For later focused edits, format only changed regions and avoid unrelated whole-file
formatting. Intentional broad style changes belong in a dedicated change.

## Additional resources

- [Qt QML coding conventions](https://doc.qt.io/qt-6/qml-codingconventions.html)
- [SAMO implementation requirements](docs/requirement/PRD.md)
- [Local agent instructions](AGENTS.md)
