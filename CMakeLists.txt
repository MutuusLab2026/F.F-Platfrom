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

add_subdirectory(third_party/unleash)
add_subdirectory(src/Platform)
add_subdirectory(src/Feature)


add_executable(SdvPlatform src/Platform/LifeCycleManager/src/LifeCycleMgr.cpp)
target_include_directories(SdvPlatform PRIVATE src/Platform/LifeCycleManager/include)

add_executable(EventBusHost src/Platform/FeatureCommunication/EventBus/src/EventBusHost.cpp)
target_link_libraries(EventBusHost PRIVATE EventBus)

add_executable(WatchDog src/Platform/LifeCycleManager/src/WatchDog.cpp)
target_link_libraries(WatchDog PRIVATE LifeCycleManagerLib)

add_executable(FeatureEvaluator src/Platform/LifeCycleManager/src/FeatureEvaluator.cpp)
target_link_libraries(FeatureEvaluator PRIVATE LifeCycleManagerLib)

add_executable(DataCollector src/Platform/CenterCommunication/src/DataCollector.cpp)
target_link_libraries(DataCollector PRIVATE CenterCommunicationLib)

add_executable(Signal src/Platform/CenterCommunication/src/Signal.cpp)
target_link_libraries(Signal PRIVATE CenterCommunicationLib unleash_sdk)
