cmake_minimum_required(VERSION 3.22)

if(ANDROID)
    target_include_directories(${PROJECT_NAME} PUBLIC
        android/src/
    )

    add_android_openssl_libraries(${PROJECT_NAME})

    if(NOT CMAKE_ANDROID_ARCH_ABI)
        message(FATAL_ERROR "CMAKE_ANDROID_ARCH_ABI is not set for the Android build.")
    endif()

    set_target_properties(${PROJECT_NAME} PROPERTIES
        QT_ANDROID_VERSION_NAME ${PROJECT_VERSION}
        QT_ANDROID_VERSION_CODE ${VERSION_CODE}
        QT_ANDROID_PACKAGE_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/android
    )

    file(GLOB_RECURSE ANDROID_FILES CONFIGURE_DEPENDS "android/*")
    set_source_files_properties(${ANDROID_FILES} PROPERTIES HEADER_FILE_ONLY TRUE)
    target_sources(${PROJECT_NAME} PRIVATE ${ANDROID_FILES})
endif()

add_subdirectory(qml/Elements/)
add_subdirectory(qml/StyleSettings/)
add_subdirectory(qml/ControlGroups/)
add_subdirectory(qml/CustomOverlays/)
add_subdirectory(qml/Layouts/)
add_subdirectory(qml/ModulesClassic/)
add_subdirectory(qml/ModulesFX/)
add_subdirectory(qml/CP16/)
add_subdirectory(qml/CP100FX/)

add_subdirectory(qml/Tutorials/)

