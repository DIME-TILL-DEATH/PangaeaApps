cmake_minimum_required(VERSION 3.21)

project(TestUtilities LANGUAGES CXX)
enable_testing()
find_package(Qt6 REQUIRED COMPONENTS Test)
set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Test the production utility implementations through PangaeaBackend.
add_executable(TestParser tst_parser.cpp)
target_link_libraries(TestParser PRIVATE Qt6::Test PangaeaBackend)
add_test(NAME TestParser COMMAND TestParser)

add_executable(TestLogger tst_logger.cpp)
target_link_libraries(TestLogger PRIVATE Qt6::Test PangaeaBackend)
add_test(NAME TestLogger COMMAND TestLogger)
