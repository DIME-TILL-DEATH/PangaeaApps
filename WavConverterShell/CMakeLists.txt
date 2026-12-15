cmake_minimum_required(VERSION 3.21.1)

find_package(Qt6 REQUIRED COMPONENTS Core)

set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


if(WIN32)
    project(IrConverter VERSION 1.0.0 LANGUAGES CXX)

    add_compile_definitions(WAVCONVERTERLIB_LIBRARY)

    set(PLATFORM_SPECIFIC_SOURCES
        resources.rc
    )
elseif(APPLE)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        OUTPUT_NAME "IrConverter"
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.amtelectronics.irconverter"
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/MacOS/Info.plist"
        MACOSX_BUNDLE TRUE
    )
    if(PANGAEA_ENABLE_RELEASE_PACKAGING AND CMAKE_BUILD_TYPE STREQUAL "Release")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND "${MACDEPLOYQT_EXECUTABLE}" "$<TARGET_BUNDLE_DIR:${PROJECT_NAME}>"
                "-qmldir=${PROJECT_SOURCE_DIR}/"
                "-libpath=${CMAKE_BINARY_DIR}/WavConverterLib/"
                "-appstore-compliant"
            VERBATIM COMMENT "Deploying Qt dependencies for the IrConverter application"
        )
    endif()
endif()

if(LINUX)
    if(${CMAKE_BUILD_TYPE} STREQUAL "Release")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy
                "${CMAKE_BINARY_DIR}/WavConverterShell/IrConverter"
                "${PROJECT_SOURCE_DIR}/../deploy_linux/app/bin/IrConverter")
    endif()
endif()
