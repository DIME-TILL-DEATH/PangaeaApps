cmake_minimum_required(VERSION 3.21.1)
project(converter-lib VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core)

if(IOS)
    qt_add_library(converter-lib STATIC
        resampler.cpp resampler.h
        wavutils.cpp wavutils.h
    )
else()
    qt_add_library(converter-lib SHARED
        resampler.cpp resampler.h
        wavutils.cpp wavutils.h
    )
endif()

if(ANDROID)
    target_link_libraries(converter-lib PUBLIC
        Qt6::Core

        ${CMAKE_CURRENT_SOURCE_DIR}/../sox_lib/lib.android/${CMAKE_ANDROID_ARCH_ABI}/libsox.so
    )
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_libraries(converter-lib PUBLIC
        Qt6::Core
        "${CMAKE_CURRENT_SOURCE_DIR}/../sox_lib/lib.linux/libsox.so"
    )
endif()

if(WIN32)
    add_compile_definitions(WAVCONVERTERLIB_LIBRARY)

    set_target_properties(converter-lib PROPERTIES OUTPUT_NAME WavConverterLib)

    target_link_libraries(converter-lib PUBLIC
        Qt6::Core

        ${CMAKE_CURRENT_SOURCE_DIR}/../sox_lib/lib.msvc2019/libsox.lib
        ${CMAKE_CURRENT_SOURCE_DIR}/../sox_lib/lib.msvc2019/liblpc10.lib
        ${CMAKE_CURRENT_SOURCE_DIR}/../sox_lib/lib.msvc2019/libgsm.lib
    )

    if(PANGAEA_ENABLE_WINDOWS_RELEASE_PACKAGING)
        set(_PANGAEA_WINDOWS_DEPLOY_PATH "${PANGAEA_WINDOWS_RELEASE_DIR}")
        set_target_properties(converter-lib PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY_RELEASE "${_PANGAEA_WINDOWS_DEPLOY_PATH}"
            ARCHIVE_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/WavConverterLib/Release"
        )
    endif()
endif()


if(APPLE)
    if(IOS)
        # Device and Simulator binaries are different Apple platforms even when
        # both use arm64. Never link the device archive into a Simulator build.
        string(TOLOWER "${CMAKE_OSX_SYSROOT}" _PANGAEA_IOS_SDK)
        if(_PANGAEA_IOS_SDK MATCHES "iphonesimulator")
            set(PANGAEA_IOS_SOX_LIBRARY
                "${CMAKE_CURRENT_SOURCE_DIR}/../sox_lib/lib.ios-simulator/libsox.a")
        elseif(_PANGAEA_IOS_SDK MATCHES "iphoneos")
            set(PANGAEA_IOS_SOX_LIBRARY
                "${CMAKE_CURRENT_SOURCE_DIR}/../sox_lib/lib.ios/libsox.a")
        else()
            message(FATAL_ERROR
                "Unsupported or unset iOS SDK '${CMAKE_OSX_SYSROOT}'. "
                "Select iphoneos or iphonesimulator in the Qt Creator iOS Kit.")
        endif()
        # The legacy SoX archive is linked while the converter stack is being
        # phased out. Do not inspect or validate it during CMake configuration:
        # Qt's iOS toolchain may expose host/target architecture values that do
        # not describe the final Xcode device build. The linker remains the
        # authoritative check for whether the archive can be used.
        target_link_libraries(converter-lib PUBLIC
            Qt6::Core
            "${PANGAEA_IOS_SOX_LIBRARY}"
        )
    else()
        find_library(COREAUDIO CoreAudio)
            find_library(AUDIOUNIT AudioUnit)
            find_library(AUDIOTOOLBOX AudioToolbox)
            find_library(IOKIT IOKit)
            find_library(DISKARBITRATION DiskArbitration)
            find_library(UTI UniformTypeIdentifiers)


        target_link_libraries(converter-lib PUBLIC
            Qt6::Core

            ${COREAUDIO}
            ${AUDIOUNIT}
            ${AUDIOTOOLBOX}
            ${IOKIT}
            ${DISKARBITRATION}
            ${UTI}
            ${CMAKE_CURRENT_SOURCE_DIR}/../sox_lib/lib.mac/libsox.a
        )
    endif()
endif()

target_include_directories(converter-lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../sox_lib/include/
)
