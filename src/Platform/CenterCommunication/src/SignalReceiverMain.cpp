#include "CenterCommunication/SignalReceiver.h"

#include <thread>
#include <chrono>
#include <atomic>
#include <signal.h>

static std::atomic<bool> shutdownRequested(false);

void signalReceiverHandler(int) {
    shutdownRequested = true;
}

int main() {
    signal(SIGTERM, signalReceiverHandler);
    signal(SIGINT, signalReceiverHandler);

    sdv::platform::centercommunication::SignalReceiver receiver;

    std::thread receiverThread([&receiver]() {
        receiver.start();
    });

    while (!shutdownRequested) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    receiver.stop();
    receiverThread.join();

    return 0;
}
