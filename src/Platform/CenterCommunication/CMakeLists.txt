add_library(CenterCommunicationLib
    src/Signal.cpp
    src/SignalReceiver.cpp
    src/SignalSender.cpp
    src/DataCollector.cpp
)

target_include_directories(CenterCommunicationLib
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)
