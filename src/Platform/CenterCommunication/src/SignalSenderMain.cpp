#include "CenterCommunication/SignalSender.h"

#include <thread>
#include <chrono>
#include <atomic>
#include <signal.h>

static std::atomic<bool> shutdownRequested(false);

void signalSenderHandler(int) {
    shutdownRequested = true;
}

int main() {
    signal(SIGTERM, signalSenderHandler);
    signal(SIGINT, signalSenderHandler);

    sdv::platform::centercommunication::SignalSender sender;

    std::thread senderThread([&sender]() {
        sender.start();
    });

    while (!shutdownRequested) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    sender.stop();
    senderThread.join();

    return 0;
}
