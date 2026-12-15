cmake_minimum_required (VERSION 3.21.1)

# These settings must be established before the first project() call. The root
# project enables C++, so setting them in PangaeaFrontend is too late for the
# compiler/toolchain initialization and can produce host-only binaries.
if(CMAKE_HOST_APPLE AND NOT IOS)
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
