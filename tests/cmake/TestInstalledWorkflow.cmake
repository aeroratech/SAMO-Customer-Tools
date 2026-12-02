# Exercise installed resources without the build tree's on-disk QML module.
foreach(required IN ITEMS BUILD_DIR RUNTIME_DIR APP_FILENAME)
    if(NOT DEFINED ${required} OR "${${required}}" STREQUAL "")
        message(FATAL_ERROR "Missing installed-workflow argument: ${required}")
    endif()
endforeach()
set(stage "${BUILD_DIR}/installed-smoke")
file(REMOVE_RECURSE "${stage}")
execute_process(
    COMMAND "${CMAKE_COMMAND}" --install "${BUILD_DIR}" --prefix "${stage}" --config "${BUILD_CONFIG}"
    RESULT_VARIABLE installResult
    OUTPUT_VARIABLE installOutput
    ERROR_VARIABLE installError)
if(NOT installResult EQUAL 0)
    message(FATAL_ERROR "Smoke installation failed: ${installOutput}\n${installError}")
endif()
# Native DLLs may come from the build tree; QML resolution must use the installed executable's resources.
if(WIN32)
    set(runtimePath "${RUNTIME_DIR};$ENV{PATH}")
else()
    set(runtimePath "${RUNTIME_DIR}:$ENV{PATH}")
endif()
execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env "PATH=${runtimePath}"
        "${stage}/${APP_FILENAME}" --demo --smoke-workflow --smoke-test
    WORKING_DIRECTORY "${stage}"
    TIMEOUT 20
    RESULT_VARIABLE smokeResult
    OUTPUT_VARIABLE smokeOutput
    ERROR_VARIABLE smokeError)
if(NOT smokeResult EQUAL 0)
    message(FATAL_ERROR "Installed workflow exited with ${smokeResult}:\n${smokeOutput}\n${smokeError}")
endif()
if("${smokeOutput}\n${smokeError}" MATCHES "Binding loop|TypeError|ReferenceError|QQmlApplicationEngine failed|is not installed")
    message(FATAL_ERROR "Installed workflow emitted QML errors:\n${smokeOutput}\n${smokeError}")
endif()
message(STATUS "Installed workflow passed without the build-tree QML module")
