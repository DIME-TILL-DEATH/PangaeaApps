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

if(LINUX)
    target_link_libraries(converter-lib PUBLIC
        Qt6::Core

        ${CMAKE_CURRENT_SOURCE_DIR}/../sox_lib/lib.linux/libsox.so        
    )

    set(DEPLOY_PATH ${PROJECT_SOURCE_DIR}/../deploy_linux/)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy
            "${CMAKE_BINARY_DIR}/WavConverterLib/libconverter-lib.so"
            "${DEPLOY_PATH}/app/lib/libconverter-lib.so")

    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/../sox_lib/lib.linux/"
            "${DEPLOY_PATH}/app/lib/")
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
        set(_PANGAEA_WINDOWS_DEPLOY_PATH "${PROJECT_SOURCE_DIR}/../deploy_windows/release")
        set_target_properties(converter-lib PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY_RELEASE "${_PANGAEA_WINDOWS_DEPLOY_PATH}"
            ARCHIVE_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/WavConverterLib/Release"
        )
    endif()
endif()


if(APPLE)
    if(IOS)
        target_link_libraries(converter-lib PUBLIC
            Qt6::Core

            ${CMAKE_CURRENT_SOURCE_DIR}/../sox_lib/lib.ios/libsox.a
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
