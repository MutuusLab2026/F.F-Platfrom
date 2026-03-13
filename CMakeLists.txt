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

add_executable(EventBusHost src/Platform/Communications/EventBus/src/EventBusHost.cpp)
target_link_libraries(EventBusHost PRIVATE EventBus)

add_executable(Watchdog src/Platform/LifeCycleManager/src/Watchdog.cpp)
target_link_libraries(Watchdog PRIVATE LifeCycleManagerLib)
