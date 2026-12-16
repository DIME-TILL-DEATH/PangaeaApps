cmake_minimum_required(VERSION 3.22)

if(ANDROID)
    target_include_directories(${PROJECT_NAME} PUBLIC
        android/src/
    )

    add_android_openssl_libraries(${PROJECT_NAME})

    if(NOT CMAKE_ANDROID_ARCH_ABI)
        message(FATAL_ERROR "CMAKE_ANDROID_ARCH_ABI is not set for the Android build.")
    endif()

    set(PANGAEA_ANDROID_OPENMP_LIBRARY
        "${CMAKE_CURRENT_SOURCE_DIR}/android_openmp_libs/${CMAKE_ANDROID_ARCH_ABI}/libomp.so")
    set(PANGAEA_ANDROID_SOX_LIBRARY
        "${CMAKE_CURRENT_SOURCE_DIR}/../../sox_lib/lib.android/${CMAKE_ANDROID_ARCH_ABI}/libsox.so")

    foreach(_android_library IN ITEMS
        "${PANGAEA_ANDROID_OPENMP_LIBRARY}"
        "${PANGAEA_ANDROID_SOX_LIBRARY}")
        if(NOT EXISTS "${_android_library}")
            message(FATAL_ERROR
                "Missing Android native dependency for ${CMAKE_ANDROID_ARCH_ABI}: ${_android_library}")
        endif()
    endforeach()

    # Link the same ABI-specific OpenMP binary that is copied into the package.
    add_library(PangaeaAndroidOpenMP SHARED IMPORTED GLOBAL)
    set_target_properties(PangaeaAndroidOpenMP PROPERTIES
        IMPORTED_LOCATION "${PANGAEA_ANDROID_OPENMP_LIBRARY}")

    target_link_libraries(${PROJECT_NAME} PUBLIC PangaeaAndroidOpenMP)

    set_target_properties(${PROJECT_NAME} PROPERTIES
        QT_ANDROID_VERSION_NAME ${PROJECT_VERSION}
        QT_ANDROID_VERSION_CODE ${VERSION_CODE}
        QT_ANDROID_PACKAGE_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/android
    )

    set_property(TARGET ${PROJECT_NAME} APPEND PROPERTY QT_ANDROID_EXTRA_LIBS
        "${PANGAEA_ANDROID_OPENMP_LIBRARY}"
        "${PANGAEA_ANDROID_SOX_LIBRARY}"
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

