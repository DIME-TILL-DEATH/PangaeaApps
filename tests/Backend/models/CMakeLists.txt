cmake_minimum_required(VERSION 3.21)

project(TestModels LANGUAGES CXX)
enable_testing()
find_package(Qt6 REQUIRED COMPONENTS Test)
set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Exercise the production model implementations through the backend library.
add_executable(TestPresetListModel tst_presetlistmodel.cpp)
target_link_libraries(TestPresetListModel PRIVATE Qt6::Test PangaeaBackend)
add_test(NAME TestPresetListModel COMMAND TestPresetListModel)

add_executable(TestDevicesListModel tst_deviceslistmodel.cpp)
target_link_libraries(TestDevicesListModel PRIVATE Qt6::Test PangaeaBackend)
add_test(NAME TestDevicesListModel COMMAND TestDevicesListModel)

add_executable(TestModulesListModel tst_moduleslistmodel.cpp)
target_link_libraries(TestModulesListModel PRIVATE Qt6::Test PangaeaBackend)
add_test(NAME TestModulesListModel COMMAND TestModulesListModel)

add_executable(TestFileBrowserModel tst_filebrowsermodel.cpp)
target_link_libraries(TestFileBrowserModel PRIVATE Qt6::Test PangaeaBackend)
add_test(NAME TestFileBrowserModel COMMAND TestFileBrowserModel)
