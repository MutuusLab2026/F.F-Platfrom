cmake_minimum_required(VERSION 3.16)
project(sdv-feature-flag-platform
    VERSION 0.1.0
    LANGUAGES CXX
    DESCRIPTION "SDV Automotive Feature Flag Platform"
)

if(NOT UNIX)
    message(FATAL_ERROR "This platform only supports Linux builds")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

add_compile_options(-Wall -Wextra -Wpedantic)

add_subdirectory(src/Platform)
add_subdirectory(src/Feature)
add_subdirectory(tests)

add_executable(SdvPlatform src/Platform/LifeCycleManager/src/LifeCycleMgr.cpp)
target_include_directories(SdvPlatform PRIVATE src/Platform/LifeCycleManager/include)

add_executable(EventBusHost src/Platform/FeatureCommunication/EventBus/src/EventBusHost.cpp)
target_link_libraries(EventBusHost PRIVATE EventBus)

add_executable(FeatureController src/Platform/LifeCycleManager/src/FeatureController.cpp)
target_link_libraries(FeatureController PRIVATE LifeCycleManagerLib)

add_executable(FeatureEvaluator src/Platform/LifeCycleManager/src/FeatureEvaluator.cpp)
target_link_libraries(FeatureEvaluator PRIVATE LifeCycleManagerLib)

add_executable(DataCollector src/Platform/CenterCommunication/src/DataCollectorMain.cpp)
target_link_libraries(DataCollector PRIVATE CenterCommunicationLib)

add_executable(SignalReceiver src/Platform/CenterCommunication/src/SignalReceiverMain.cpp)
target_link_libraries(SignalReceiver PRIVATE CenterCommunicationLib)

add_executable(SignalSender src/Platform/CenterCommunication/src/SignalSenderMain.cpp)
target_link_libraries(SignalSender PRIVATE CenterCommunicationLib)
