# Invoked by the iOS app target's POST_BUILD command.
# Xcode is a multi-configuration generator, so use the actual build configuration
# rather than CMAKE_BUILD_TYPE. The archive's nested build inherits the guard.
if(NOT DEFINED PANGAEA_IOS_CONFIGURATION)
    message(FATAL_ERROR "iOS Release packaging hook: build configuration was not supplied.")
endif()

if(NOT PANGAEA_IOS_CONFIGURATION STREQUAL "Release")
    return()
endif()

if("$ENV{PANGAEA_IOS_RELEASE_ARCHIVE}" STREQUAL "1")
    message(STATUS "Skipping nested iOS Release hook while xcodebuild archive is running.")
    return()
endif()

foreach(_required
        PANGAEA_IOS_BUILD_DIR
        PANGAEA_IOS_SOURCE_ROOT
        PANGAEA_IOS_BASH
        PANGAEA_IOS_RELEASE_SCRIPT)
    if(NOT DEFINED ${_required} OR "${${_required}}" STREQUAL "")
        message(FATAL_ERROR "iOS Release packaging hook: ${_required} is not configured.")
    endif()
endforeach()

if(NOT EXISTS "${PANGAEA_IOS_RELEASE_SCRIPT}")
    message(FATAL_ERROR
        "iOS Release packaging script not found: ${PANGAEA_IOS_RELEASE_SCRIPT}")
endif()

set(_release_arguments "${PANGAEA_IOS_BUILD_DIR}")
if(DEFINED PANGAEA_IOS_TEAM_ID AND NOT PANGAEA_IOS_TEAM_ID STREQUAL "")
    list(APPEND _release_arguments "${PANGAEA_IOS_TEAM_ID}")
endif()

message(STATUS "Release build completed; creating and verifying the App Store IPA.")
execute_process(
    COMMAND "${PANGAEA_IOS_BASH}" "${PANGAEA_IOS_RELEASE_SCRIPT}" ${_release_arguments}
    WORKING_DIRECTORY "${PANGAEA_IOS_SOURCE_ROOT}"
    RESULT_VARIABLE _release_result
)

if(NOT "${_release_result}" STREQUAL "0")
    message(FATAL_ERROR
        "iOS Release packaging failed (result: ${_release_result}). "
        "The Release build is incomplete; no verified IPA is available.")
endif()
