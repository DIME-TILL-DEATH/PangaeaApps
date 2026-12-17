cmake_minimum_required (VERSION 3.21.1)

# These settings must be established before the first project() call. The root
# project enables C++, so setting them in PangaeaFrontend is too late for the
# compiler/toolchain initialization and can produce host-only binaries.
if(CMAKE_HOST_APPLE AND CMAKE_SYSTEM_NAME STREQUAL "iOS")
    # Qt 6.12 uses std::filesystem APIs that require iOS 13.0. Keep the
    # deployment target consistent on every generated Xcode target, including
    # Qt-generated QML targets that may otherwise retain an older default.
    if(NOT CMAKE_OSX_DEPLOYMENT_TARGET)
        set(CMAKE_OSX_DEPLOYMENT_TARGET "13.0" CACHE STRING "Minimum iOS version to target")
    endif()
    if(CMAKE_OSX_DEPLOYMENT_TARGET VERSION_LESS "13.0")
        message(FATAL_ERROR
            "PangaeaApps requires iOS 13.0 or newer; "
            "got '${CMAKE_OSX_DEPLOYMENT_TARGET}'.")
    endif()
    set(CMAKE_XCODE_ATTRIBUTE_IPHONEOS_DEPLOYMENT_TARGET
        "${CMAKE_OSX_DEPLOYMENT_TARGET}")
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "iOS device architectures")
    endif()
elseif(CMAKE_HOST_APPLE AND NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version to target")
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal macOS architectures" FORCE)

    if(NOT CMAKE_OSX_DEPLOYMENT_TARGET VERSION_EQUAL "11.0")
        message(FATAL_ERROR
            "PangaeaApps requires macOS 11.0 as its deployment target; "
            "got '${CMAKE_OSX_DEPLOYMENT_TARGET}'. Remove the build directory "
            "or correct the toolchain/cache setting and configure again.")
    endif()
endif()

project(PangaeaApp LANGUAGES CXX)

if(CMAKE_SYSTEM_NAME STREQUAL "iOS" AND NOT CMAKE_GENERATOR STREQUAL "Xcode")
    message(FATAL_ERROR
        "iOS builds must use the Xcode generator to support device deployment, "
        "Xcode Archive, and App Store export. Reconfigure with -G Xcode in a fresh build directory.")
endif()

# Load Qt Qml before checking its policies. QT_KNOWN_POLICY_QTP* variables are
# provided by the corresponding Qt component; loading Core alone leaves the
# QML policy checks false, so qt_policy() is never called.
find_package(Qt6 REQUIRED COMPONENTS Core Qml)
if(QT_KNOWN_POLICY_QTP0001)
    qt_policy(SET QTP0001 NEW)
endif()
if(QT_KNOWN_POLICY_QTP0004)
    qt_policy(SET QTP0004 NEW)
endif()

# Imported Qt targets are directory-scoped. Find these at the root so they are
# visible while Qt finalizes frontend targets that consume PangaeaBackend.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_package(Qt6 REQUIRED COMPONENTS Bluetooth SerialPort)
endif()

if(WIN32)
    option(PANGAEA_ENABLE_WINDOWS_RELEASE_PACKAGING
        "Deploy Windows Release dependencies and build the Inno Setup installer" ON
    )
    if(PANGAEA_ENABLE_WINDOWS_RELEASE_PACKAGING)
        set(PANGAEA_WINDOWS_OUTPUT_DIR "${CMAKE_BINARY_DIR}/bin")
        set(PANGAEA_WINDOWS_RELEASE_DIR "${PANGAEA_WINDOWS_OUTPUT_DIR}/release")
        file(MAKE_DIRECTORY "${PANGAEA_WINDOWS_RELEASE_DIR}")

        if(CMAKE_BUILD_TYPE STREQUAL "Release" OR CMAKE_CONFIGURATION_TYPES)
            find_package(Qt6 REQUIRED COMPONENTS Core)
            find_program(WINDEPLOYQT_EXECUTABLE
                NAMES windeployqt
                HINTS "${Qt6_DIR}/../../../bin"
                REQUIRED
            )
        endif()
    endif()
endif()

if(APPLE AND NOT IOS)
    option(PANGAEA_ENABLE_RELEASE_PACKAGING "Deploy, sign, and package macOS Release builds" ON)
    set(PANGAEA_APPLE_TEAM_ID "4PGXCAZDT5" CACHE STRING "Apple Developer Team ID")
    set(PANGAEA_APPSTORE_APPLICATION_IDENTITY "Apple Distribution: AMT corporation S.R.L. (4PGXCAZDT5)" CACHE STRING "Mac App Store application identity")
    set(PANGAEA_APPSTORE_INSTALLER_IDENTITY "3rd Party Mac Developer Installer: AMT corporation S.R.L. (4PGXCAZDT5)" CACHE STRING "Mac App Store installer identity")
    set(PANGAEA_DEVELOPER_ID_APPLICATION_IDENTITY "Developer ID Application: AMT corporation S.R.L. (4PGXCAZDT5)" CACHE STRING "Standalone application identity")
    set(PANGAEA_DEVELOPER_ID_INSTALLER_IDENTITY "Developer ID Installer: AMT corporation S.R.L. (4PGXCAZDT5)" CACHE STRING "Standalone installer identity")
    find_package(Qt6 6.7.3 EXACT REQUIRED COMPONENTS Core)
    if(PANGAEA_ENABLE_RELEASE_PACKAGING AND CMAKE_BUILD_TYPE STREQUAL "Release")
        find_program(MACDEPLOYQT_EXECUTABLE NAMES macdeployqt HINTS "${Qt6_DIR}/../../../bin" REQUIRED)
        find_program(LIPO_EXECUTABLE NAMES lipo REQUIRED)
        find_program(CODESIGN_EXECUTABLE NAMES codesign REQUIRED)
        find_program(PRODUCTBUILD_EXECUTABLE NAMES productbuild REQUIRED)
        find_program(PKGBUILD_EXECUTABLE NAMES pkgbuild REQUIRED)
        find_program(PKGUTIL_EXECUTABLE NAMES pkgutil REQUIRED)
        find_program(DITTO_EXECUTABLE NAMES ditto REQUIRED)
    endif()
endif()

add_subdirectory (WavConverterLib)
if(NOT ANDROID AND NOT IOS)
    add_subdirectory (WavConverterShell)
    set(QT_QML_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/Desktop/qml)
else()
    set(QT_QML_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/Mobile/qml)
endif()
add_subdirectory (PangaeaBackend)
add_subdirectory (PangaeaFrontend)

# option(BUILD_BACKEND_TESTS "Build tests" OFF)
# if(BUILD_BACKEND_TESTS)
#     add_subdirectory(tests/Backend)
# endif()
