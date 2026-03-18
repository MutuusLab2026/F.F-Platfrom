#include "CenterCommunication/DataCollector.h"

#include <thread>
#include <chrono>
#include <atomic>
#include <signal.h>

static std::atomic<bool> shutdownRequested(false);

void dataCollectorSignalHandler(int) {
    shutdownRequested = true;
}

int main() {
    signal(SIGTERM, dataCollectorSignalHandler);
    signal(SIGINT, dataCollectorSignalHandler);

    sdv::platform::centercommunication::DataCollector collector(
        "logs", 512 * 1024, 10);

    std::thread collectorThread([&collector]() {
        collector.run();
    });

    while (!shutdownRequested) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    collector.stop();
    collectorThread.join();

    return 0;
}
