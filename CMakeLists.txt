cmake_minimum_required(VERSION 3.21)

# Project version and installer metadata
# Resolve the Git version before project() so all targets share the same version.
include(cmake/GitVersion.cmake)
samo_git_version("${CMAKE_CURRENT_SOURCE_DIR}" SAMO_BUILD_VERSION)

project(SAMOCustomerTools VERSION "${SAMO_BUILD_VERSION}" LANGUAGES CXX)

message(STATUS "SAMO Customer Tools version: ${PROJECT_VERSION}")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/version.txt" "${PROJECT_VERSION}\n")
configure_file(cmake/Version.iss.in "${CMAKE_CURRENT_BINARY_DIR}/version.iss" @ONLY)

# Build options and supported platforms
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

include(CTest)
option(SAMO_DEVELOPMENT_BUILD "Allow explicit demo/testing on non-Windows hosts" OFF)

if(NOT WIN32 AND NOT SAMO_DEVELOPMENT_BUILD)
    message(FATAL_ERROR "Production target is Windows x64. Use -DSAMO_DEVELOPMENT_BUILD=ON for host tests/demo.")
endif()

if(WIN32 AND NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Windows x64 is required")
endif()

# Dependencies
find_package(Qt6 6.2 REQUIRED COMPONENTS Core Gui Widgets Quick QuickControls2 Concurrent)
find_package(ZLIB REQUIRED)

# Windows uses the vcpkg config package; development hosts can use pkg-config.
if(WIN32)
    find_package(libzip CONFIG REQUIRED)
endif()

if(TARGET libzip::zip)
    set(SAMO_ZIP libzip::zip)
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(ZIP REQUIRED IMPORTED_TARGET libzip)
    set(SAMO_ZIP PkgConfig::ZIP)
endif()

find_path(LIBUSB_INCLUDE_DIR libusb.h PATH_SUFFIXES libusb-1.0 REQUIRED)
find_library(LIBUSB_LIBRARY NAMES usb-1.0 libusb-1.0 REQUIRED)

# Core services
# Keep platform APIs and asynchronous operations outside the QML layer.
add_library(samo_core STATIC
    # Application state and configuration
    src/core/DeviceInfo.h
    src/core/ConfigManager.h
    src/core/ConfigManager.cc
    src/core/ApplicationController.h
    src/core/ApplicationController.cc

    # Device connection and drivers
    src/adb/AdbManager.h
    src/adb/AdbManager.cc
    src/usb/UsbManager.h
    src/usb/UsbManager.cc
    src/driver/DriverManager.h
    src/driver/DriverManager.cc

    # Diagnostic collection and support
    src/logs/LogCollector.h
    src/logs/LogCollector.cc
    src/archive/ArchiveManager.h
    src/archive/ArchiveManager.cc
    src/email/EmailManager.h
    src/email/EmailManager.cc

    # Native window geometry
    src/ui/WindowGeometry.h
    src/ui/WindowGeometry.cc
)

target_include_directories(samo_core
    PUBLIC
        src
    PRIVATE
        ${LIBUSB_INCLUDE_DIR}
)

target_link_libraries(samo_core
    PUBLIC
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        Qt6::Concurrent
    PRIVATE
        ${SAMO_ZIP}
        ${LIBUSB_LIBRARY}
        ZLIB::ZLIB
)

target_compile_definitions(samo_core
    PUBLIC
        SAMO_VERSION="${PROJECT_VERSION}"
        QT_NO_CAST_FROM_ASCII
        QT_NO_CAST_TO_ASCII
)

if(WIN32)
    target_compile_definitions(samo_core PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(samo_core PRIVATE setupapi cfgmgr32 shell32 wintrust crypt32)
endif()

# Application and QML resources
qt_add_executable(samo-customer-tools src/main.cc)
target_link_libraries(samo-customer-tools PRIVATE samo_core Qt6::Quick Qt6::QuickControls2)

qt_add_resources(samo-customer-tools application-icons
    PREFIX "/"
    FILES
        resources/icons/samo-customer-tools.png
)

set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(samo-customer-tools
    URI SAMO
    VERSION 1.0
    RESOURCE_PREFIX /
    QML_FILES
        qml/Theme.qml
        qml/Main.qml

        qml/pages/ConnectPage.qml
        qml/pages/CollectLogsPage.qml
        qml/pages/SupportPage.qml

        qml/components/StepIndicator.qml
        qml/components/UsbConnectionAnimation.qml
        qml/components/ProgressView.qml
        qml/components/ErrorDialog.qml
        qml/components/AppButton.qml
        qml/components/AppTextField.qml
        qml/components/AppCheckBox.qml
        qml/components/SurfaceCard.qml
        qml/components/StatusIcon.qml
    RESOURCES
        qml/assets/connection-illustration.png
)

# Build-tree runtime files
# Copy on every build so configuration and bundled tools do not require relinking.
add_custom_target(samo-runtime ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/config"
        "$<TARGET_FILE_DIR:samo-customer-tools>/config"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/adb"
        "$<TARGET_FILE_DIR:samo-customer-tools>/tools/adb"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/drivers/windows"
        "$<TARGET_FILE_DIR:samo-customer-tools>/drivers"
    VERBATIM
)

add_dependencies(samo-customer-tools samo-runtime)

# Windows executable identity and native resources
if(WIN32)
    enable_language(RC)
    configure_file(cmake/Version.rc.in "${CMAKE_CURRENT_BINARY_DIR}/samo-version.rc" @ONLY)

    set_source_files_properties("${CMAKE_CURRENT_BINARY_DIR}/samo-version.rc"
        PROPERTIES
            OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/samo-customer-tools.ico"
    )

    target_sources(samo-customer-tools PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/samo-version.rc")
    set_target_properties(samo-customer-tools
        PROPERTIES
            WIN32_EXECUTABLE TRUE
            OUTPUT_NAME SAMOCustomerTools
    )
endif()

# Installation layout
install(TARGETS samo-customer-tools RUNTIME DESTINATION .)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/version.txt"
    "${CMAKE_CURRENT_BINARY_DIR}/version.iss"
    DESTINATION .
)

install(DIRECTORY config DESTINATION .)
install(FILES
    tools/adb/adb.exe
    tools/adb/AdbWinApi.dll
    tools/adb/AdbWinUsbApi.dll
    DESTINATION tools/adb
)
install(DIRECTORY third_party/adb DESTINATION third_party)
install(DIRECTORY drivers/windows/ DESTINATION drivers)

# Test executables and integration checks
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)

    add_executable(samo-fake-adb tests/fake_adb.cc)
    target_link_libraries(samo-fake-adb PRIVATE Qt6::Core)

    add_executable(samo-tests tests/tst_samo.cc)
    add_dependencies(samo-tests samo-fake-adb)
    target_link_libraries(samo-tests PRIVATE samo_core Qt6::Test ${SAMO_ZIP})
    target_compile_definitions(samo-tests PRIVATE SAMO_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")

    # Bundled dependencies and generated version metadata
    add_test(NAME samo-adb-bundle
        COMMAND "${CMAKE_COMMAND}"
            "-DADB_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tools/adb"
            "-DMANIFEST_FILE=${CMAKE_CURRENT_SOURCE_DIR}/third_party/adb/manifest.json"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/VerifyAdbBundle.cmake"
    )
    set_tests_properties(samo-adb-bundle PROPERTIES TIMEOUT 10)

    add_test(NAME samo-git-version
        COMMAND "${CMAKE_COMMAND}"
            "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/git-version-test"
            "-DVERSION_MODULE=${CMAKE_CURRENT_SOURCE_DIR}/cmake/GitVersion.cmake"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/cmake/TestGitVersion.cmake"
    )
    set_tests_properties(samo-git-version PROPERTIES TIMEOUT 30)

    # Core services and installed application workflow
    add_test(NAME samo-core
        COMMAND samo-tests -v1
            -o "${CMAKE_CURRENT_BINARY_DIR}/samo-core-results.txt,txt"
            -o "-,txt"
    )

    add_test(NAME samo-installed-workflow
        COMMAND "${CMAKE_COMMAND}"
            "-DBUILD_DIR=${CMAKE_CURRENT_BINARY_DIR}"
            "-DBUILD_CONFIG=$<CONFIG>"
            "-DRUNTIME_DIR=$<TARGET_FILE_DIR:samo-customer-tools>"
            "-DAPP_FILENAME=$<TARGET_FILE_NAME:samo-customer-tools>"
            "-DVERIFY_ADB_SCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/cmake/VerifyAdbBundle.cmake"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/cmake/TestInstalledWorkflow.cmake"
    )

    # QML startup, workflows and display scaling
    add_test(NAME samo-qml-startup
        COMMAND samo-customer-tools --smoke-test
    )

    # The disconnected state must fit without scrolling.
    add_test(NAME samo-qml-waiting-compact
        COMMAND samo-customer-tools --smoke-test --smoke-compact
    )
    add_test(NAME samo-qml-waiting-maximized
        COMMAND samo-customer-tools --smoke-test --smoke-maximized
    )

    add_test(NAME samo-qml-workflow
        COMMAND samo-customer-tools --demo --smoke-workflow --smoke-test
    )
    add_test(NAME samo-qml-slow-workflow
        COMMAND samo-customer-tools --demo --smoke-workflow --smoke-test --smoke-start-delay-ms 2500
    )
    add_test(NAME samo-qml-compact
        COMMAND samo-customer-tools --demo --smoke-workflow --smoke-test --smoke-compact
    )
    add_test(NAME samo-qml-scaled-compact
        COMMAND samo-customer-tools --demo --smoke-workflow --smoke-test --smoke-compact --smoke-qualified-display
    )
    add_test(NAME samo-qml-scaled-compact-200
        COMMAND samo-customer-tools --demo --smoke-workflow --smoke-test --smoke-compact --smoke-qualified-display
    )
    add_test(NAME samo-qml-reduced-motion
        COMMAND samo-customer-tools --demo --smoke-workflow --smoke-test --reduce-motion
    )

    # Use native Windows windows in CI; development hosts run without a display.
    set(SAMO_TEST_PLATFORM offscreen)
    if(WIN32)
        set(SAMO_TEST_PLATFORM windows)
    endif()

    set_tests_properties(
        samo-core
        samo-installed-workflow
        samo-qml-startup
        samo-qml-waiting-compact
        samo-qml-waiting-maximized
        samo-qml-workflow
        samo-qml-slow-workflow
        samo-qml-compact
        samo-qml-scaled-compact
        samo-qml-scaled-compact-200
        samo-qml-reduced-motion
        PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=${SAMO_TEST_PLATFORM};QT_QUICK_BACKEND=software"
            TIMEOUT 30
    )

    # A low-resolution CI desktop is not evidence for supported high-DPI displays.
    # Report out-of-scope screens as skipped rather than passing their layout checks.
    set_tests_properties(samo-qml-scaled-compact samo-qml-scaled-compact-200
        PROPERTIES
            SKIP_RETURN_CODE 77
            LABELS display-qualification
    )

    set_tests_properties(samo-qml-scaled-compact
        PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=${SAMO_TEST_PLATFORM};QT_QUICK_BACKEND=software;QT_SCALE_FACTOR=1.5"
    )
    set_tests_properties(samo-qml-scaled-compact-200
        PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=${SAMO_TEST_PLATFORM};QT_QUICK_BACKEND=software;QT_SCALE_FACTOR=2"
    )

    set_tests_properties(
        samo-qml-startup
        samo-qml-waiting-compact
        samo-qml-waiting-maximized
        samo-qml-workflow
        samo-qml-slow-workflow
        samo-qml-compact
        samo-qml-scaled-compact
        samo-qml-scaled-compact-200
        samo-qml-reduced-motion
        PROPERTIES
            FAIL_REGULAR_EXPRESSION
                "Binding loop;TypeError;ReferenceError;QQmlApplicationEngine failed;is not installed"
    )
endif()
