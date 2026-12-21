cmake_minimum_required(VERSION 3.21.1)

set(MY_PRODUCT_NUMBER 1)
set(MY_PRODUCT_VERSION 1)
set(MY_BUILD_NUMBER 2613)

set(MOBILE_VERSION_MAJOR 1)
set(MOBILE_VERSION_MINOR 2)
set(MOBILE_VERSION_BUILD 15)
# iOS App Store version advances independently from Android's mobile version.
set(IOS_VERSION_BUILD 14)

find_package(Qt6 REQUIRED COMPONENTS Core)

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

    # Pin the helper and its prebuilt OpenSSL libraries to an immutable commit.
    include(FetchContent)
    FetchContent_Declare(
        android_openssl
        DOWNLOAD_EXTRACT_TIMESTAMP true
        URL https://github.com/KDAB/android_openssl/archive/b71f1470962019bd89534a2919f5925f93bc5779.zip
    )
    FetchContent_MakeAvailable(android_openssl)
    include(${android_openssl_SOURCE_DIR}/android_openssl.cmake)
elseif(IOS)
    project(Pangaea-mobile VERSION ${MOBILE_VERSION_MAJOR}.${MOBILE_VERSION_MINOR}.${IOS_VERSION_BUILD} LANGUAGES CXX)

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
      ${CMAKE_CURRENT_BINARY_DIR}/version.rc
      @ONLY)

    project(Pangaea-desktop VERSION ${MY_PRODUCT_NUMBER}.${MY_PRODUCT_VERSION}.${MY_BUILD_NUMBER}.1 LANGUAGES CXX)

    set(QML_START_PAGE "Desktop/qml/Main.qml")

    set(PLATFORM_SPECIFIC_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/Desktop/icons/icon.rc
        ${CMAKE_CURRENT_BINARY_DIR}/version.rc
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
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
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

        # Debug follows the selected Qt Android Kit. Release creates the
        # two-ABI bundle required for Google Play distribution.
        if(CMAKE_BUILD_TYPE STREQUAL "Release")
            set_property(TARGET ${PROJECT_NAME} PROPERTY
                QT_ANDROID_ABIS "armeabi-v7a;arm64-v8a")
        elseif(CMAKE_ANDROID_ARCH_ABI)
            set_property(TARGET ${PROJECT_NAME} PROPERTY
                QT_ANDROID_ABIS "${CMAKE_ANDROID_ARCH_ABI}")
        else()
            message(FATAL_ERROR
                "CMAKE_ANDROID_ARCH_ABI is not set. Configure Android with a Qt Android Kit.")
        endif()
    endif()

    if(IOS)
        set(PANGAEA_IOS_DEVELOPMENT_TEAM "" CACHE STRING
            "Optional Apple Developer Team ID override for local iOS code signing")

        # Qt Creator commonly configures signing through CMake's standard
        # Xcode attribute. Reuse it for the release pipeline instead of asking
        # the developer to enter the same Team ID a second time.
        set(_PANGAEA_IOS_EFFECTIVE_TEAM "${PANGAEA_IOS_DEVELOPMENT_TEAM}")
        if(NOT _PANGAEA_IOS_EFFECTIVE_TEAM
           AND CMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM)
            set(_PANGAEA_IOS_EFFECTIVE_TEAM
                "${CMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM}")
        endif()

        set_target_properties(${PROJECT_NAME} PROPERTIES
            MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
            MACOSX_BUNDLE_SHORT_VERSION_STRING "${MOBILE_VERSION_MINOR}.${IOS_VERSION_BUILD}"
            MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Mobile/ios/Info.plist"
            QT_IOS_LAUNCH_SCREEN "${CMAKE_CURRENT_SOURCE_DIR}/Mobile/ios/LaunchScreen.storyboard"
            XCODE_ATTRIBUTE_ASSETCATALOG_COMPILER_APPICON_NAME AppIcon
            XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "com.amtelectronics.pangaea"
            XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Automatic"
            XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2"
            MACOSX_BUNDLE TRUE
            WIN32_EXECUTABLE TRUE
        )

        # Signing identities and provisioning profiles stay in the local
        # Xcode account/keychain. The Team ID is a non-secret local setting.
        if(_PANGAEA_IOS_EFFECTIVE_TEAM)
            set_property(TARGET ${PROJECT_NAME} PROPERTY
                XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "${_PANGAEA_IOS_EFFECTIVE_TEAM}")
        endif()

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

        # A normal Qt Creator Release build must also produce the distributable IPA.
        # The post-build helper is a no-op for Debug and guards the nested Xcode
        # archive build to prevent recursively starting another archive.
        find_program(PANGAEA_IOS_BASH_EXECUTABLE NAMES bash REQUIRED)
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND "${CMAKE_COMMAND}"
                "-DPANGAEA_IOS_CONFIGURATION=$<CONFIG>"
                "-DPANGAEA_IOS_BUILD_DIR=${CMAKE_BINARY_DIR}"
                "-DPANGAEA_IOS_SOURCE_ROOT=${CMAKE_SOURCE_DIR}"
                "-DPANGAEA_IOS_TEAM_ID=${_PANGAEA_IOS_EFFECTIVE_TEAM}"
                "-DPANGAEA_IOS_BASH=${PANGAEA_IOS_BASH_EXECUTABLE}"
                "-DPANGAEA_IOS_RELEASE_SCRIPT=${CMAKE_SOURCE_DIR}/deploy_ios/release_ipa.sh"
                -P "${CMAKE_SOURCE_DIR}/deploy_ios/release_ipa_post_build.cmake"
            VERBATIM
        )
    endif()
else()
    add_subdirectory(Desktop)

    if(WIN32)
        set_target_properties(${PROJECT_NAME} PROPERTIES WIN32_EXECUTABLE TRUE)

        if(PANGAEA_ENABLE_WINDOWS_RELEASE_PACKAGING
           AND (CMAKE_BUILD_TYPE STREQUAL "Release" OR CMAKE_CONFIGURATION_TYPES))
            if(CMAKE_GENERATOR_PLATFORM)
                set(_PANGAEA_WINDOWS_PLATFORM "${CMAKE_GENERATOR_PLATFORM}")
            elseif(CMAKE_VS_PLATFORM_NAME)
                set(_PANGAEA_WINDOWS_PLATFORM "${CMAKE_VS_PLATFORM_NAME}")
            else()
                set(_PANGAEA_WINDOWS_PLATFORM "${CMAKE_SYSTEM_PROCESSOR}")
            endif()
            string(TOLOWER "${_PANGAEA_WINDOWS_PLATFORM}" _PANGAEA_WINDOWS_PLATFORM)
            if(_PANGAEA_WINDOWS_PLATFORM MATCHES "^(x64|amd64|x86_64)$")
                set(PANGAEA_INNO_ARCHITECTURE "x64")
            else()
                message(FATAL_ERROR
                    "Unsupported Windows target architecture '${_PANGAEA_WINDOWS_PLATFORM}'. "
                    "The current Pangaea Windows installer supports x64 only."
                )
            endif()

            find_program(ISCC_EXECUTABLE NAMES ISCC ISCC.exe REQUIRED)

            set(DEPLOY_PATH "${PROJECT_SOURCE_DIR}/../deploy_windows")
            set(PANGAEA_RESOURCES_PATH "${DEPLOY_PATH}/resources")
            set(PANGAEA_VC_REDIST_NAME "vc_redist.x64.exe")
            set(_PANGAEA_DEFAULT_VC_REDIST_PATH
                "${PANGAEA_RESOURCES_PATH}/${PANGAEA_VC_REDIST_NAME}")
            # Migrate the previous default cache path from deploy_windows/release
            # while preserving any explicitly configured external path.
            if(NOT DEFINED PANGAEA_VC_REDIST_PATH
               OR PANGAEA_VC_REDIST_PATH STREQUAL "${DEPLOY_PATH}/release/${PANGAEA_VC_REDIST_NAME}")
                set(PANGAEA_VC_REDIST_PATH "${_PANGAEA_DEFAULT_VC_REDIST_PATH}"
                    CACHE FILEPATH "Path to the Microsoft Visual C++ x64 redistributable" FORCE)
            else()
                set(PANGAEA_VC_REDIST_PATH "${PANGAEA_VC_REDIST_PATH}"
                    CACHE FILEPATH "Path to the Microsoft Visual C++ x64 redistributable")
            endif()
            if(NOT EXISTS "${PANGAEA_VC_REDIST_PATH}")
                message(FATAL_ERROR
                    "The Windows installer requires ${PANGAEA_VC_REDIST_NAME}. "
                    "Place it in deploy_windows/resources or set PANGAEA_VC_REDIST_PATH "
                    "to its absolute path."
                )
            endif()
            get_filename_component(_PANGAEA_VC_REDIST_FILENAME "${PANGAEA_VC_REDIST_PATH}" NAME)
            if(NOT _PANGAEA_VC_REDIST_FILENAME STREQUAL "${PANGAEA_VC_REDIST_NAME}")
                message(FATAL_ERROR
                    "PANGAEA_VC_REDIST_PATH must point to a file named ${PANGAEA_VC_REDIST_NAME}."
                )
            endif()
            if(NOT IS_DIRECTORY "${DEPLOY_PATH}/resources")
                message(FATAL_ERROR "Missing tracked Windows installer resources: ${DEPLOY_PATH}/resources")
            endif()

            file(MAKE_DIRECTORY
                "${PANGAEA_WINDOWS_OUTPUT_DIR}"
                "${PANGAEA_WINDOWS_RELEASE_DIR}"
                "${DEPLOY_PATH}/artifacts"
            )
            set_target_properties(${PROJECT_NAME} PROPERTIES
                RUNTIME_OUTPUT_DIRECTORY_RELEASE "${PANGAEA_WINDOWS_RELEASE_DIR}"
                PDB_OUTPUT_DIRECTORY_RELEASE "${PANGAEA_WINDOWS_RELEASE_DIR}"
            )
            if(TARGET IrConverter)
                add_dependencies(${PROJECT_NAME} IrConverter)
            else()
                message(FATAL_ERROR "The Windows Release package requires the IrConverter target.")
            endif()

            set(PANGAEA_INNO_SETUP_ICON "${DEPLOY_PATH}/resources/pangaea_amt.ico")
            set(PANGAEA_INNO_WIZARD_IMAGE "${DEPLOY_PATH}/resources/logo.bmp")
            configure_file(
                "${DEPLOY_PATH}/template_script.iss"
                "${PANGAEA_WINDOWS_OUTPUT_DIR}/installer_script.iss"
                @ONLY
            )

            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND "$<$<CONFIG:Release>:${CMAKE_COMMAND}>" -E copy_directory
                    "${PROJECT_SOURCE_DIR}/docs"
                    "${PANGAEA_WINDOWS_RELEASE_DIR}/docs/"
                COMMAND "$<$<CONFIG:Release>:${WINDEPLOYQT_EXECUTABLE}>"
                    "$<TARGET_FILE:${PROJECT_NAME}>"
                    --qmldir "${PROJECT_SOURCE_DIR}/Desktop/qml"
                COMMAND "$<$<CONFIG:Release>:${ISCC_EXECUTABLE}>"
                    "/O${DEPLOY_PATH}/artifacts"
                    "${PANGAEA_WINDOWS_OUTPUT_DIR}/installer_script.iss"
                COMMENT "Deploying Pangaea and creating the Windows installer"
                VERBATIM
            )
        endif()
    endif()

    if(APPLE)
        set_target_properties(${PROJECT_NAME} PROPERTIES
            MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Desktop/MacOS/Info.plist"
            MACOSX_BUNDLE_ICON_FILE pangaea.icns
            MACOSX_BUNDLE_GUI_IDENTIFIER "com.amtelectronics.pangaea-desktop"
            MACOSX_BUNDLE_BUNDLE_VERSION "${MY_PRODUCT_NUMBER}.${MY_PRODUCT_VERSION}.${MY_BUILD_NUMBER}"
            MACOSX_BUNDLE_SHORT_VERSION_STRING "${MY_PRODUCT_NUMBER}.${MY_BUILD_NUMBER}"
            MACOSX_BUNDLE TRUE
        )

        # Qt 6.7.3 may omit the ICNS file from the generated app bundle even
        # when MACOSX_PACKAGE_LOCATION is set. Keep the source in target_sources
        # for dependency tracking, and stage the icon explicitly for every
        # macOS configuration (Debug and Release).
        set(PANGAEA_MACOS_ICON_SOURCE
            "${CMAKE_CURRENT_SOURCE_DIR}/Desktop/icons/pangaea.icns")
        if(NOT EXISTS "${PANGAEA_MACOS_ICON_SOURCE}")
            message(FATAL_ERROR
                "Missing macOS application icon: ${PANGAEA_MACOS_ICON_SOURCE}")
        endif()

        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E make_directory
                "$<TARGET_BUNDLE_DIR:${PROJECT_NAME}>/Contents/Resources"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${PANGAEA_MACOS_ICON_SOURCE}"
                "$<TARGET_BUNDLE_DIR:${PROJECT_NAME}>/Contents/Resources/pangaea.icns"
            COMMENT "Copying Pangaea application icon into the macOS bundle"
            VERBATIM
        )
        if(PANGAEA_ENABLE_RELEASE_PACKAGING AND CMAKE_BUILD_TYPE STREQUAL "Release")
            if(NOT TARGET irconverter)
                message(FATAL_ERROR "The macOS Release package requires the IrConverter target.")
            endif()
            add_dependencies(${PROJECT_NAME} irconverter)
            set(MAC_DEPLOY_DIR "${PROJECT_SOURCE_DIR}/../deploy_mac")
            set(MAC_STAGING "${CMAKE_BINARY_DIR}/mac_staging")
            set(RELEASE_APP_PATH "$<TARGET_BUNDLE_DIR:${PROJECT_NAME}>")
            set(MAS_DIR "${MAC_STAGING}/appstore")
            set(MAS_APP "${MAS_DIR}/Pangaea-desktop.app")
            set(MAS_PKG "${MAS_DIR}/Pangaea-desktop.pkg")
            set(STANDALONE_ROOT "${MAC_STAGING}/standalone")
            set(STANDALONE_APP "${STANDALONE_ROOT}/Payload/Pangaea-desktop.app")
            set(STANDALONE_UNSIGNED_PKG "${STANDALONE_ROOT}/Pangaea-desktop-unsigned.pkg")
            set(STANDALONE_PKG "${STANDALONE_ROOT}/Pangaea-desktop.pkg")

            set(BUNDLED_CONVERTER "${RELEASE_APP_PATH}/Contents/MacOS/IrConverter")
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/docs"
                    "${RELEASE_APP_PATH}/Contents/Resources/docs"
                # Remove the legacy nested app left by builds made before IrConverter
                # became a plain executable. copy() alone cannot replace a directory.
                COMMAND "${CMAKE_COMMAND}" -E rm -rf
                    "${RELEASE_APP_PATH}/Contents/MacOS/IrConverter.app"
                COMMAND "${CMAKE_COMMAND}" -E copy "$<TARGET_FILE:irconverter>" "${BUNDLED_CONVERTER}"
                COMMAND "${MACDEPLOYQT_EXECUTABLE}" "${RELEASE_APP_PATH}"
                    "-qmldir=${PROJECT_SOURCE_DIR}/Desktop/qml"
                    "-qmldir=${PROJECT_SOURCE_DIR}/../WavConverterShell"
                    "-executable=${BUNDLED_CONVERTER}"
                    "-libpath=${CMAKE_BINARY_DIR}/WavConverterLib/"
                    "-appstore-compliant"
                COMMAND "${CMAKE_COMMAND}" -E rm -rf "${MAC_STAGING}"
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${MAS_DIR}" "${STANDALONE_ROOT}/Payload"
                VERBATIM COMMENT "Deploying shared Qt dependencies and assembling Pangaea with the IrConverter executable"
            )
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND bash "${MAC_DEPLOY_DIR}/verify_bundle_version.sh"
                    "${RELEASE_APP_PATH}" "${MY_PRODUCT_NUMBER}.${MY_BUILD_NUMBER}" "${PROJECT_VERSION}"
                VERBATIM COMMENT "Checking macOS app bundle version metadata"
            )
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND bash "${MAC_DEPLOY_DIR}/verify_universal_macos.sh" "${RELEASE_APP_PATH}" "${LIPO_EXECUTABLE}"
                COMMAND bash "${MAC_DEPLOY_DIR}/verify_min_macos.sh" "${RELEASE_APP_PATH}" "11.0"
                VERBATIM COMMENT "Checking universal architectures and macOS 11 compatibility"
            )

            # Mac App Store: Apple Distribution application + installer signatures.
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND "${CMAKE_COMMAND}" -E rm -rf "${MAS_DIR}"
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${MAS_DIR}"
                COMMAND ditto "${RELEASE_APP_PATH}" "${MAS_APP}"
                COMMAND bash "${MAC_DEPLOY_DIR}/verify_bundle_version.sh"
                    "${MAS_APP}" "${MY_PRODUCT_NUMBER}.${MY_BUILD_NUMBER}" "${PROJECT_VERSION}"
                COMMAND bash "${MAC_DEPLOY_DIR}/sign_appstore_bundle.sh" "${MAS_APP}"
                    "${PANGAEA_APPSTORE_APPLICATION_IDENTITY}"
                    "${MAC_DEPLOY_DIR}/entitlements.xml"
                    "${MAC_DEPLOY_DIR}/entitlements_converter.xml"
                COMMAND codesign --verify --deep --strict "${MAS_APP}"
                COMMAND bash "${MAC_DEPLOY_DIR}/check_signing.sh" "${MAS_APP}" appstore
                COMMAND productbuild --sign "${PANGAEA_APPSTORE_INSTALLER_IDENTITY}" --component "${MAS_APP}" /Applications "${MAS_PKG}"
                COMMAND pkgutil --check-signature "${MAS_PKG}"
                COMMAND bash "${MAC_DEPLOY_DIR}/check_package_signing.sh" "${MAS_PKG}" appstore
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${MAC_DEPLOY_DIR}/AppStore"
                COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${MAS_PKG}" "${MAC_DEPLOY_DIR}/AppStore/Pangaea-desktop.pkg"
                VERBATIM COMMENT "Signing and packaging the Mac App Store distribution"
            )

            # Developer ID: Hardened Runtime application + signed installer.
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND "${CMAKE_COMMAND}" -E rm -rf "${STANDALONE_ROOT}"
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${STANDALONE_ROOT}/Payload"
                COMMAND ditto "${RELEASE_APP_PATH}" "${STANDALONE_APP}"
                COMMAND bash "${MAC_DEPLOY_DIR}/verify_bundle_version.sh"
                    "${STANDALONE_APP}" "${MY_PRODUCT_NUMBER}.${MY_BUILD_NUMBER}" "${PROJECT_VERSION}"
                COMMAND codesign --force --deep --sign "${PANGAEA_DEVELOPER_ID_APPLICATION_IDENTITY}"
                    --options runtime --timestamp "${STANDALONE_APP}"
                COMMAND codesign --force --sign "${PANGAEA_DEVELOPER_ID_APPLICATION_IDENTITY}"
                    --identifier "com.amtelectronics.irconverter"
                    --options runtime --timestamp "${STANDALONE_APP}/Contents/MacOS/IrConverter"
                # Preserve the helper's separately applied signature and entitlements.
                COMMAND codesign --force --sign "${PANGAEA_DEVELOPER_ID_APPLICATION_IDENTITY}"
                    --options runtime --timestamp "${STANDALONE_APP}"
                COMMAND codesign --verify --deep --strict "${STANDALONE_APP}"
                COMMAND bash "${MAC_DEPLOY_DIR}/check_signing.sh" "${STANDALONE_APP}" standalone
                COMMAND pkgbuild --identifier "com.amtelectronics.pangaea-desktop"
                    --root "${STANDALONE_ROOT}/Payload"
                    --component-plist "${MAC_DEPLOY_DIR}/Standalone/pkg.plist"
                    --install-location "/Applications" "${STANDALONE_UNSIGNED_PKG}"
                COMMAND productbuild --sign "${PANGAEA_DEVELOPER_ID_INSTALLER_IDENTITY}"
                    --package "${STANDALONE_UNSIGNED_PKG}" "${STANDALONE_PKG}"
                COMMAND pkgutil --check-signature "${STANDALONE_PKG}"
                COMMAND bash "${MAC_DEPLOY_DIR}/check_package_signing.sh" "${STANDALONE_PKG}" standalone
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${MAC_DEPLOY_DIR}/Standalone"
                COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${STANDALONE_PKG}" "${MAC_DEPLOY_DIR}/Standalone/Pangaea-desktop.pkg"
                VERBATIM COMMENT "Signing and packaging the Developer ID Standalone distribution"
            )
        endif()
    endif()

    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        option(PANGAEA_ENABLE_LINUX_RELEASE_PACKAGING
            "Deploy Linux Release dependencies and create tar.gz and Debian packages" ON)

        if(PANGAEA_ENABLE_LINUX_RELEASE_PACKAGING AND CMAKE_BUILD_TYPE STREQUAL "Release")
            find_program(CQTDEPLOYER_EXECUTABLE NAMES cqtdeployer REQUIRED)
            find_program(DPKG_DEB_EXECUTABLE NAMES dpkg-deb REQUIRED)
            find_program(TAR_EXECUTABLE NAMES tar REQUIRED)
            find_program(QMAKE_EXECUTABLE
                NAMES qmake6 qmake
                HINTS "${Qt6_DIR}/../../../bin"
                REQUIRED
            )

            string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" _PANGAEA_LINUX_PROCESSOR)
            if(_PANGAEA_LINUX_PROCESSOR MATCHES "^(x86_64|amd64|x64)$")
                set(PANGAEA_DEB_ARCHITECTURE "amd64")
            elseif(_PANGAEA_LINUX_PROCESSOR MATCHES "^(aarch64|arm64)$")
                set(PANGAEA_DEB_ARCHITECTURE "arm64")
            else()
                message(FATAL_ERROR
                    "Unsupported Linux package architecture '${CMAKE_SYSTEM_PROCESSOR}'. "
                    "The current deployment supports x86_64 and ARM64 only.")
            endif()
            if(NOT TARGET IrConverter)
                message(FATAL_ERROR "The Linux Release package requires the IrConverter target.")
            endif()
            add_dependencies(${PROJECT_NAME} IrConverter)

            set(PANGAEA_LINUX_STAGING_ROOT "${CMAKE_BINARY_DIR}/linux-deploy")
            set(PANGAEA_LINUX_APP_ROOT "${PANGAEA_LINUX_STAGING_ROOT}/app")
            set(PANGAEA_LINUX_DEB_ROOT "${PANGAEA_LINUX_STAGING_ROOT}/debian/Pangaea-desktop")
            # Keep deployment staging and Debian assembly disposable inside the build tree.
            # Only final distributable files are written to the source-side artifacts folder.
            set(PANGAEA_LINUX_PACKAGES_DIR "${PROJECT_SOURCE_DIR}/../deploy_linux/artifacts")
            set(PANGAEA_LINUX_TARBALL
                "${PANGAEA_LINUX_PACKAGES_DIR}/AMT_PANGAEA_DESK_APP_(LINUX)_(${PROJECT_VERSION}).tar.gz")
            set(PANGAEA_LINUX_DEB_PACKAGE
                "${PANGAEA_LINUX_PACKAGES_DIR}/AMT_PANGAEA_DESK_APP_(LINUX)_(${PROJECT_VERSION}).deb")

            file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/linux-deploy-control")
            configure_file(
                "${PROJECT_SOURCE_DIR}/../deploy_linux/DEBIAN/control"
                "${CMAKE_BINARY_DIR}/linux-deploy-control/control"
                @ONLY
            )

            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND "${CMAKE_COMMAND}" -E rm -rf "${PANGAEA_LINUX_STAGING_ROOT}"
                COMMAND "${CMAKE_COMMAND}" -E make_directory
                    "${PANGAEA_LINUX_APP_ROOT}/bin"
                    "${PANGAEA_LINUX_APP_ROOT}/lib"
                    "${PANGAEA_LINUX_PACKAGES_DIR}"
                    "${PANGAEA_LINUX_DEB_ROOT}/DEBIAN"
                COMMAND "${CMAKE_COMMAND}" -E copy
                    "$<TARGET_FILE:${PROJECT_NAME}>"
                    "${PANGAEA_LINUX_APP_ROOT}/bin/Pangaea-desktop"
                COMMAND "${CMAKE_COMMAND}" -E copy
                    "$<TARGET_FILE:IrConverter>"
                    "${PANGAEA_LINUX_APP_ROOT}/bin/IrConverter"
                COMMAND "${CMAKE_COMMAND}" -E copy
                    "$<TARGET_FILE:converter-lib>"
                    "${PANGAEA_LINUX_APP_ROOT}/lib/"
                COMMAND "${CMAKE_COMMAND}" -E copy_directory
                    "${PROJECT_SOURCE_DIR}/docs"
                    "${PANGAEA_LINUX_APP_ROOT}/docs"
                COMMAND "${CMAKE_COMMAND}" -E copy_directory
                    "${PROJECT_SOURCE_DIR}/../sox_lib/lib.linux"
                    "${PANGAEA_LINUX_APP_ROOT}/lib"
                COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                    "${PROJECT_SOURCE_DIR}/../deploy_linux/libxcb-cursor.so.0"
                    "${PANGAEA_LINUX_APP_ROOT}/lib/libxcb-cursor.so.0"
                COMMAND "${CQTDEPLOYER_EXECUTABLE}"
                    -bin "${PANGAEA_LINUX_APP_ROOT}/bin/Pangaea-desktop"
                    -targetDir "${PANGAEA_LINUX_APP_ROOT}"
                    -libDir "${PANGAEA_LINUX_APP_ROOT}/lib"
                    -qmlDir "${PROJECT_SOURCE_DIR}/Desktop/qml"
                    -qmake "${QMAKE_EXECUTABLE}"
                    # CQtDeployer generates <target>.sh by default. -runScript is for
                    # supplying a custom script file, not renaming the generated launcher.
                COMMAND "${CQTDEPLOYER_EXECUTABLE}"
                    -bin "${PANGAEA_LINUX_APP_ROOT}/bin/IrConverter"
                    -targetDir "${PANGAEA_LINUX_APP_ROOT}"
                    -libDir "${PANGAEA_LINUX_APP_ROOT}/lib"
                    -qmlDir "${PROJECT_SOURCE_DIR}/../WavConverterShell"
                    -qmake "${QMAKE_EXECUTABLE}"
                    -disableRunScript IrConverter
                    -disableShortCut IrConverter
                COMMAND "${TAR_EXECUTABLE}" -czf "${PANGAEA_LINUX_TARBALL}"
                    -C "${PANGAEA_LINUX_STAGING_ROOT}" app
                COMMAND "${CMAKE_COMMAND}" -E copy_directory
                    "${PROJECT_SOURCE_DIR}/../deploy_linux/usr"
                    "${PANGAEA_LINUX_DEB_ROOT}/usr"
                COMMAND "${CMAKE_COMMAND}" -E copy_directory
                    "${PANGAEA_LINUX_APP_ROOT}"
                    "${PANGAEA_LINUX_DEB_ROOT}/usr/local/Pangaea-desktop"
                COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                    "${CMAKE_BINARY_DIR}/linux-deploy-control/control"
                    "${PANGAEA_LINUX_DEB_ROOT}/DEBIAN/control"
                COMMAND "${DPKG_DEB_EXECUTABLE}" --root-owner-group --build
                    "${PANGAEA_LINUX_DEB_ROOT}" "${PANGAEA_LINUX_DEB_PACKAGE}"
                COMMENT "Deploying Pangaea and creating Linux tar.gz and Debian packages"
                VERBATIM
            )
        endif()
    endif()

endif()