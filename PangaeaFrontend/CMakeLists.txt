cmake_minimum_required(VERSION 3.21.1)

set(MY_PRODUCT_NUMBER 1)
set(MY_PRODUCT_VERSION 1)
set(MY_BUILD_NUMBER 2609)

set(MOBILE_VERSION_MAJOR 1)
set(MOBILE_VERSION_MINOR 2)
set(MOBILE_VERSION_BUILD 15)

find_package(Qt6 REQUIRED COMPONENTS Core)

if(APPLE AND NOT IOS)
    if(NOT Qt6_VERSION VERSION_EQUAL "6.7.3")
        message(FATAL_ERROR
            "macOS builds require Qt 6.7.3 to preserve the macOS 11 deployment target; "
            "found Qt ${Qt6_VERSION}.")
    endif()
endif()

if(ANDROID)
    project(Pangaea-mobile VERSION ${MOBILE_VERSION_MAJOR}.${MOBILE_VERSION_MINOR}.${MOBILE_VERSION_BUILD} LANGUAGES CXX)
    set(VERSION_CODE 58)

    set(PLATFORM_SPECIFIC_SOURCES
        Mobile/android/src/activityresultmanager.cpp Mobile/android/src/activityresultmanager.h
        Mobile/android/src/androidutils.cpp Mobile/android/src/androidutils.h
    )

    set(QML_START_PAGE "Mobile/qml/Main.qml")

    qt6_add_resources(RCC_FILES
        "Mobile/qml.qrc"
        "Mobile/translations.qrc"
        "docs.qrc"
        "firmwares.qrc"
    )

    # open ssl support
    include(FetchContent)
    FetchContent_Declare(
        android_openssl
        DOWNLOAD_EXTRACT_TIMESTAMP true
        URL https://github.com/KDAB/android_openssl/archive/refs/heads/master.zip
    )
    FetchContent_MakeAvailable(android_openssl)
    include(${android_openssl_SOURCE_DIR}/android_openssl.cmake)
elseif(IOS)    
    project(Pangaea-mobile VERSION ${MOBILE_VERSION_MAJOR}.${MOBILE_VERSION_MINOR}.${MOBILE_VERSION_BUILD} LANGUAGES CXX)

    set(QML_START_PAGE "Mobile/qml/Main.qml")

    set(PLATFORM_SPECIFIC_SOURCES
        Mobile/ios/src/iosutils.hpp
        Mobile/ios/src/iosutils.mm)

    qt6_add_resources(RCC_FILES
        "Mobile/qml.qrc"
        "Mobile/translations.qrc"
        "docs.qrc"
        "firmwares.qrc"
    )
elseif(WIN32)
    configure_file(
      ${CMAKE_CURRENT_SOURCE_DIR}/version.rc.in
      ${CMAKE_CURRENT_SOURCE_DIR}/version.rc
      @ONLY)

    project(Pangaea-desktop VERSION ${MY_PRODUCT_NUMBER}.${MY_PRODUCT_VERSION}.${MY_BUILD_NUMBER}.1 LANGUAGES CXX)

    set(QML_START_PAGE "Desktop/qml/Main.qml")

    set(PLATFORM_SPECIFIC_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/Desktop/icons/icon.rc
        ${CMAKE_CURRENT_SOURCE_DIR}/version.rc
    )

    qt6_add_resources(RCC_FILES
        "Desktop/images.qrc"
        "Desktop/translations.qrc"
        "docs.qrc"
        "firmwares.qrc"
    )
elseif(APPLE) # MacOS
    project(pangaea-desktop VERSION ${MY_PRODUCT_NUMBER}.${MY_PRODUCT_VERSION}.${MY_BUILD_NUMBER} LANGUAGES CXX)

    set(QML_START_PAGE "Desktop/qml/Main.qml")

    qt6_add_resources(RCC_FILES
        "Desktop/images.qrc"
        "Desktop/translations.qrc"
        "docs.qrc"
        "firmwares.qrc"
    )

   set(PLATFORM_SPECIFIC_SOURCES
       "${PROJECT_SOURCE_DIR}/Desktop/icons/pangaea.icns")

   set_source_files_properties(${PLATFORM_SPECIFIC_SOURCES} PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")
elseif(LINUX)
    project(Pangaea-desktop VERSION ${MY_PRODUCT_NUMBER}.${MY_PRODUCT_VERSION}.${MY_BUILD_NUMBER} LANGUAGES CXX)

    set(QML_START_PAGE "Desktop/qml/Main.qml")

    qt6_add_resources(RCC_FILES
        "Desktop/images.qrc"
        "Desktop/translations.qrc"
        "docs.qrc"
        "firmwares.qrc"
    )

    add_definitions(-DVERSION_STRING="${MY_PRODUCT_NUMBER}.${MY_PRODUCT_VERSION}.${MY_BUILD_NUMBER}")
endif()

set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


qt_add_executable(${PROJECT_NAME} WIN32 MACOSX_BUNDLE
    main.cpp

    ${PLATFORM_SPECIFIC_SOURCES}
    ${RCC_FILES}
)

target_include_directories(${PROJECT_NAME} PUBLIC
    ../PangaeaBackend/
    ../PangaeaBackend/cores
    ../PangaeaBackend/device
    ../PangaeaBackend/interfaces/
    ../PangaeaBackend/utils
    ../PangaeaBackend/qmlEnums
    ../PangaeaBackend/models/
    ../PangaeaBackend/uihelpers/

    ../WavConverterLib/
)

find_package(Qt6 REQUIRED COMPONENTS Qml Gui Network Positioning
    Quick LinguistTools Svg Concurrent)
target_link_libraries(${PROJECT_NAME} PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::Svg
    Qt6::Qml

    PangaeaBackend
    PangaeaBackendplugin
    converter-lib

    qml_elementsplugin
    qml_styleplugin

    qml_layoutsplugin
    qml_modules_classicplugin
    qml_modules_fxplugin
    qml_cp16plugin
    qml_cp100fxplugin
)

if(QT_KNOWN_POLICY_QTP0001)
    qt_policy(SET QTP0001 NEW)
endif()

if(QT_KNOWN_POLICY_QTP0002)
    qt_policy(SET QTP0002 NEW)
endif()

set(QT_QML_GENERATE_QMLLS_INI ON)
set(QML_IMPORT_PATH ${QT_QML_OUTPUT_DIRECTORY} CACHE STRING "Import paths for Qt Creator's code model" FORCE)

qt_add_qml_module(${PROJECT_NAME}
    URI "PangaeaFrontend"
    VERSION 1.0

    QML_FILES
        ${QML_START_PAGE}

    SOURCES
        uicore.cpp uicore.h
        uisettings.cpp uisettings.h
        uiinterfacemanager.cpp uiinterfacemanager.h

    DEPENDENCIES
        PangaeaBackend
)

if(ANDROID OR IOS)
    add_subdirectory(Mobile)

    if(ANDROID)
        set_target_properties(${PROJECT_NAME} PROPERTIES
            QT_ANDROID_TARGET_SDK_VERSION 36
            QT_ANDROID_MIN_SDK_VERSION 28)
    endif()

    if(IOS)
        set_target_properties(${PROJECT_NAME} PROPERTIES
            MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
            MACOSX_BUNDLE_SHORT_VERSION_STRING "${MOBILE_VERSION_MAJOR}.${MOBILE_VERSION_MINOR}"
            MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Mobile/ios/Info.plist"
            QT_IOS_LAUNCH_SCREEN "${CMAKE_CURRENT_SOURCE_DIR}/Mobile/ios/LaunchScreen.storyboard"
            XCODE_ATTRIBUTE_ASSETCATALOG_COMPILER_APPICON_NAME AppIcon
            XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "com.amtelectronics.pangaea"
            MACOSX_BUNDLE TRUE
            WIN32_EXECUTABLE TRUE
        )

        set(asset_catalog_path "Mobile/ios/Assets.xcassets")

        target_sources(${PROJECT_NAME} PRIVATE "${asset_catalog_path}")
        set_source_files_properties(
            ${asset_catalog_path}
            PROPERTIES MACOSX_PACKAGE_LOCATION Resources)

        qt6_add_resources(${PROJECT_NAME} "IosResources"
            PREFIX
                "/"
            FILES

                Mobile/ios/Assets.xcassets
        )
    endif()
else()
    add_subdirectory(Desktop)

    if(WIN32)
        if(CMAKE_BUILD_TYPE STREQUAL "Release")
            set(DEPLOY_PATH ${PROJECT_SOURCE_DIR}/../deploy_windows/)

            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy
                    "${CMAKE_BINARY_DIR}/PangaeaFrontend/Pangaea-desktop.exe"
                    "${DEPLOY_PATH}/release/Pangaea-desktop.exe")

            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_directory
                    "${PROJECT_SOURCE_DIR}/docs"
                    "${DEPLOY_PATH}/release/docs/")

            configure_file(
              ${DEPLOY_PATH}/template_script.iss
              ${DEPLOY_PATH}/installer_script.iss
              @ONLY)

            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                    COMMAND ${WINDEPLOYQT_EXECUTABLE} "${DEPLOY_PATH}/release/Pangaea-desktop.exe"
                                        --qmldir "${PROJECT_SOURCE_DIR}/Desktop/qml")

            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                    COMMAND ISCC.exe "/O${DEPLOY_PATH}/bin" "${DEPLOY_PATH}/installer_script.iss")
        endif()
    endif()

    if(APPLE)
        set_target_properties(${PROJECT_NAME} PROPERTIES
            MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Desktop/MacOS/Info.plist"
            MACOSX_BUNDLE_ICON_FILE pangaea.icns
            MACOSX_BUNDLE_BUNDLE_VERSION "${MY_PRODUCT_NUMBER}.${MY_PRODUCT_VERSION}.${MY_BUILD_NUMBER}"
            MACOSX_BUNDLE_SHORT_VERSION_STRING ${MY_PRODUCT_VERSION}.${MY_BUILD_NUMBER}
            XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "com.amtelectronics.pangaea"
            MACOSX_BUNDLE TRUE
        )

        if(CMAKE_BUILD_TYPE STREQUAL "Release")
            find_program(LIPO_EXECUTABLE NAMES lipo REQUIRED)
            set(RELEASE_APP_PATH ${CMAKE_BINARY_DIR}/PangaeaFrontend/pangaea-desktop.app)

            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_directory
                    "${PROJECT_SOURCE_DIR}/docs"
                    "${RELEASE_APP_PATH}/Contents/Resources/docs")


            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                    COMMAND ${MACDEPLOYQT_EXECUTABLE} "${RELEASE_APP_PATH}"
                                        "-qmldir=${PROJECT_SOURCE_DIR}/Desktop/qml"
                                        "-libpath=${CMAKE_BINARY_DIR}/../WavConverterLib/"
                                        "-appstore-compliant"
                    VERBATIM)

            # Validate the fully deployed bundle, not just the main executable.
            # This catches Qt plugins, frameworks, helper tools, and bundled
            # project/third-party libraries that accidentally lost an ABI.
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                    COMMAND bash "${PROJECT_SOURCE_DIR}/../deploy_mac/verify_universal_macos.sh"
                                "${RELEASE_APP_PATH}" "${LIPO_EXECUTABLE}"
                    COMMAND bash "${PROJECT_SOURCE_DIR}/../deploy_mac/verify_min_macos.sh"
                                "${RELEASE_APP_PATH}" "11.0"
                    VERBATIM)

            add_custom_command(TARGET ${PROJECT_NAME}  POST_BUILD
                COMMAND ditto --rsrc #cp "-a"
                "${CMAKE_BINARY_DIR}/WavConverterShell/irconverter.app"
                "${RELEASE_APP_PATH}/Contents/MacOS/irconverter.app")

            ################ App store #####################
            set(DEPLOY_PATH /Applications/)
            add_custom_command(TARGET ${PROJECT_NAME}  POST_BUILD
                COMMAND ditto --rsrc #cp "-a"
                "${RELEASE_APP_PATH}"
                "${DEPLOY_PATH}/Pangaea-desktop.app")

            set(APPLE_CERTIFICATE_APP_STORE "Apple Distribution: AMT corporation S.R.L. (4PGXCAZDT5)")
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                    COMMAND codesign "-f" "--deep" "-s" "${APPLE_CERTIFICATE_APP_STORE}"
                    "--entitlements" "${PROJECT_SOURCE_DIR}/../deploy_mac/entitlements.xml"
                    "${DEPLOY_PATH}/Pangaea-desktop.app"
                    VERBATIM)

            set(APPLE_CERTIFICATE_APP_STORE_PKG "3rd Party Mac Developer Installer: AMT corporation S.R.L. (4PGXCAZDT5)")
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                    COMMAND productbuild "--sign"
                    "${APPLE_CERTIFICATE_APP_STORE_PKG}"
                    "--component" "${DEPLOY_PATH}/Pangaea-desktop.app"
                    "${PROJECT_SOURCE_DIR}/../deploy_mac/AppStore/Pangaea-desktop.pkg"
                    VERBATIM)

            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                    COMMAND rm -r
                    "${DEPLOY_PATH}/Pangaea-desktop.app")

            ####################### Standalone ########################
            set(DEPLOY_PATH_STANDALONE ${PROJECT_SOURCE_DIR}/../deploy_mac/Standalone/)
            add_custom_command(TARGET ${PROJECT_NAME}  POST_BUILD
                COMMAND ditto #cp "-a"
                "${RELEASE_APP_PATH}"
                "${DEPLOY_PATH_STANDALONE}/Payload/Pangaea-desktop.app")

            set(APPLE_CERTIFICATE_STANDALONE "Developer ID Application: AMT corporation S.R.L. (4PGXCAZDT5)")
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                    COMMAND codesign "-f" "--deep" "-s" "${APPLE_CERTIFICATE_STANDALONE}"
                    "--options=runtime"
                    "--timestamp"
                    "${DEPLOY_PATH_STANDALONE}/Payload/Pangaea-desktop.app"
                    VERBATIM)

            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND pkgbuild
                "--identifier" "com.amtelectronics.pangaea-desktop"
                "--root" "${DEPLOY_PATH_STANDALONE}/Payload/"
                "--component-plist" "${DEPLOY_PATH_STANDALONE}/pkg.plist"
                "--install-location" "/Applications"
                "${DEPLOY_PATH_STANDALONE}/Pangaea-desktop-unsigned.pkg"
                VERBATIM)

            set(APPLE_CERTIFICATE_STANDALONE_PKG "Developer ID Installer: AMT corporation S.R.L. (4PGXCAZDT5)")
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND productbuild "--sign"
                "${APPLE_CERTIFICATE_STANDALONE_PKG}"
                "--package" "${DEPLOY_PATH_STANDALONE}/Pangaea-desktop-unsigned.pkg"
                "${DEPLOY_PATH_STANDALONE}/Pangaea-desktop.pkg"
                VERBATIM)

            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                    COMMAND rm -r
                    "${DEPLOY_PATH_STANDALONE}/Payload")


        endif()
    endif()

    if(LINUX)
        if(CMAKE_BUILD_TYPE STREQUAL "Release")
            set(DEPLOY_PATH ${PROJECT_SOURCE_DIR}/../deploy_linux/)

            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy
                "${CMAKE_BINARY_DIR}/PangaeaFrontend/Pangaea-desktop"
                "${DEPLOY_PATH}/app/bin/Pangaea-desktop")

            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${PROJECT_SOURCE_DIR}/docs"
                "${DEPLOY_PATH}/app/docs/")

            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy
                "${DEPLOY_PATH}/libxcb-cursor.so.0"
                "${DEPLOY_PATH}/app/lib/libxcb-cursor.so.0")


            # using cqtdeployer, installed from snap
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND cqtdeployer -bin "${DEPLOY_PATH}/app/bin/Pangaea-desktop"
                                    -targetDir "${DEPLOY_PATH}/app/"
                                    -libDir "${PROJECT_SOURCE_DIR}/sox_lib/lib.linux"
                                    -qmlDir "${PROJECT_SOURCE_DIR}/Desktop/qml"
                                    -qmake "~/Qt/6.11.1/gcc_64/bin/qmake")

            # make tarball archive
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                    COMMAND tar -czvf "${DEPLOY_PATH}/AMT_PANGAEA_DESK_APP_(LINUX)_(${PROJECT_VERSION}).tar.gz"
                    "${DEPLOY_PATH}/app/"
                    VERBATIM
                )

            # make .deb package
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${DEPLOY_PATH}/app/"
                "${DEPLOY_PATH}/debian_deploy/Pangaea-desktop/usr/local/Pangaea-desktop/")

            configure_file(
                ${DEPLOY_PATH}/DEBIAN/control
                ${DEPLOY_PATH}/debian_deploy/Pangaea-desktop/DEBIAN/control
                @ONLY)

            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${DEPLOY_PATH}/usr/"
                "${DEPLOY_PATH}/debian_deploy/Pangaea-desktop/usr/")

            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND dpkg-deb --build "${DEPLOY_PATH}/debian_deploy/Pangaea-desktop/"
                "${DEPLOY_PATH}/AMT_PANGAEA_DESK_APP_(LINUX)_(${PROJECT_VERSION}).deb"
                VERBATIM)
        endif()
    endif()

endif()
