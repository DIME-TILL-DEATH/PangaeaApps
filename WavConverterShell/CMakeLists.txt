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
    project(irconverter VERSION 1.0.0 LANGUAGES CXX)

    set(PLATFORM_SPECIFIC_SOURCES
       "${PROJECT_SOURCE_DIR}/icons/spirit.icns")

    set_source_files_properties(${PLATFORM_SPECIFIC_SOURCES} PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")
elseif(LINUX)
    project(IrConverter VERSION 1.0.0 LANGUAGES CXX)
endif()

qt6_add_resources(RCC_FILES
    "qml.qrc"
)

if(APPLE)
    # Match EgoApp's WavConverter: a plain executable sharing the main app's Qt deployment.
    qt_add_executable(${PROJECT_NAME} core.cpp core.h main.cpp ${RCC_FILES})
else()
    qt_add_executable(${PROJECT_NAME} WIN32 MACOSX_BUNDLE
        core.cpp core.h main.cpp ${RCC_FILES} ${PLATFORM_SPECIFIC_SOURCES})
endif()

target_include_directories(${PROJECT_NAME} PUBLIC
    ../WavConverterLib/
)

find_package(Qt6 REQUIRED COMPONENTS Qml Quick QuickControls2 Concurrent)
target_link_libraries(${PROJECT_NAME} PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Qml

    converter-lib
)

if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES WIN32_EXECUTABLE TRUE)

    if(PANGAEA_ENABLE_WINDOWS_RELEASE_PACKAGING
       AND (CMAKE_BUILD_TYPE STREQUAL "Release" OR CMAKE_CONFIGURATION_TYPES))
        set(_PANGAEA_WINDOWS_DEPLOY_PATH "${PROJECT_SOURCE_DIR}/../deploy_windows/release")
        set_target_properties(${PROJECT_NAME} PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY_RELEASE "${_PANGAEA_WINDOWS_DEPLOY_PATH}"
            PDB_OUTPUT_DIRECTORY_RELEASE "${_PANGAEA_WINDOWS_DEPLOY_PATH}"
        )

        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND "$<$<CONFIG:Release>:${WINDEPLOYQT_EXECUTABLE}>"
                "$<TARGET_FILE:${PROJECT_NAME}>"
                --qmldir "${PROJECT_SOURCE_DIR}"
            COMMENT "Deploying IrConverter Qt dependencies"
            VERBATIM
        )
    endif()
endif()

if(APPLE)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        OUTPUT_NAME "IrConverter"
        MACOSX_BUNDLE FALSE
    )
endif()

if(LINUX)
    if(${CMAKE_BUILD_TYPE} STREQUAL "Release")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy
                "${CMAKE_BINARY_DIR}/WavConverterShell/IrConverter"
                "${PROJECT_SOURCE_DIR}/../deploy_linux/app/bin/IrConverter")
    endif()
endif()
