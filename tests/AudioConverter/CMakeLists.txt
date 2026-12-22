cmake_minimum_required(VERSION 3.21)

project(AudioConverterTests LANGUAGES CXX)

include(CTest)
find_package(Qt6 REQUIRED COMPONENTS Core Test Multimedia Concurrent)

set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(TestAudioIrConverter
    tst_audioirconverter.cpp
    ../../PangaeaBackend/utils/audioirconverter.cpp
    ../../PangaeaBackend/utils/audioirconverter.h
    ../../PangaeaBackend/utils/irworker.cpp
    ../../PangaeaBackend/utils/irworker.h
)

target_include_directories(TestAudioIrConverter
    PRIVATE ../../PangaeaBackend/utils
)

target_link_libraries(TestAudioIrConverter
    PRIVATE Qt6::Core Qt6::Test Qt6::Multimedia Qt6::Concurrent
)

add_test(NAME TestAudioIrConverter COMMAND TestAudioIrConverter)
