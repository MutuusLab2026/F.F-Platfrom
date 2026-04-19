cmake_minimum_required(VERSION 3.16)

find_package(nlohmann_json REQUIRED)
find_package(CURL REQUIRED)

file(GLOB_RECURSE UNLEASH_SDK_SOURCES
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

add_library(unleash_sdk STATIC ${UNLEASH_SDK_SOURCES})

target_include_directories(unleash_sdk
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_definitions(unleash_sdk
    PUBLIC
        UNLEASH_SDK_VERSION="0.1.0"
)

target_link_libraries(unleash_sdk
    PUBLIC
        nlohmann_json::nlohmann_json
        CURL::libcurl
)
