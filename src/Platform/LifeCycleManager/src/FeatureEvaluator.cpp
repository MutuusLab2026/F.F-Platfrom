#include "LifeCycleManager/FeatureEvaluator.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <thread>
#include <chrono>
#include <signal.h>

namespace sdv::platform::lifecyclemgr {

FeatureEvaluator::FeatureEvaluator(const std::string& eventBusAddress,
                                   const std::string& inboundPath,
                                   const std::string& outboundPath)
    : eventBusProxy_(eventBusAddress)
    , componentId_(-1)
    , inboundPath_(inboundPath)
    , outboundPath_(outboundPath)
    , running_(false) {}

void FeatureEvaluator::run() {
    running_ = true;

    componentId_ = eventBusProxy_.registerComponent();
    if (componentId_ <= 0) {
        std::cerr << "[FeatureEvaluator] EventBus registration failed. Exiting." << std::endl;
        return;
    }

    std::cout << "[FeatureEvaluator] Started (ID:" << componentId_
              << "). Inbound: " << inboundPath_
              << " Outbound: " << outboundPath_ << std::endl;

    while (running_) {
        processSignals();
        std::this_thread::sleep_for(std::chrono::seconds(2));
    }

    eventBusProxy_.unRegister(componentId_);
    std::cout << "[FeatureEvaluator] Stopped." << std::endl;
}

void FeatureEvaluator::stop() {
    running_ = false;
}

void FeatureEvaluator::processSignals() {
    std::ifstream input(inboundPath_);
    if (!input.is_open()) return;

    std::vector<std::string> lines;
    std::string line;
    while (std::getline(input, line)) {
        if (!line.empty()) lines.push_back(line);
    }
    input.close();

    if (lines.empty()) return;

    std::ofstream clear(inboundPath_, std::ios::trunc);
    clear.close();

    for (const auto& cmd : lines) {
        auto firstColon = cmd.find(':');
        if (firstColon == std::string::npos) {
            std::cerr << "[FeatureEvaluator] Invalid signal format: " << cmd << std::endl;
            continue;
        }

        std::string action = cmd.substr(0, firstColon);
        std::string rest = cmd.substr(firstColon + 1);

        auto secondColon = rest.find(':');
        std::string featureName = (secondColon != std::string::npos)
            ? rest.substr(0, secondColon) : rest;

        if (action == "FLAG_ON") {
            sendFlagOn(featureName);
        } else if (action == "FLAG_OFF") {
            sendFlagOff(featureName);
        } else if (action == "KILL") {
            sendKillSwitch(featureName);
        } else {
            std::cerr << "[FeatureEvaluator] Unknown action: " << action << std::endl;
        }
    }
}

bool FeatureEvaluator::sendFlagOn(const std::string& featureName) {
    std::cout << "[FeatureEvaluator] FLAG_ON -> " << featureName << std::endl;
    return eventBusProxy_.sendEvent(Event(EventId::FeatureFlagOn, featureName));
}

bool FeatureEvaluator::sendFlagOff(const std::string& featureName) {
    std::cout << "[FeatureEvaluator] FLAG_OFF -> " << featureName << std::endl;
    return eventBusProxy_.sendEvent(Event(EventId::FeatureFlagOff, featureName));
}

bool FeatureEvaluator::sendKillSwitch(const std::string& featureName) {
    std::cout << "[FeatureEvaluator] KILL -> " << featureName << std::endl;
    sendWarning(featureName, "KillSwitch activated");
    return eventBusProxy_.sendEvent(Event(EventId::KillSwitch, featureName));
}

void FeatureEvaluator::sendWarning(const std::string& target,
                                   const std::string& message) {
    std::ofstream out(outboundPath_, std::ios::app);
    if (out.is_open()) {
        out << "WARNING:" << target << ":" << message << std::endl;
        std::cout << "[FeatureEvaluator] Warning -> SignalSender: "
                  << target << " " << message << std::endl;
    }
}

}  // namespace sdv::platform::lifecyclemgr

static std::atomic<bool> shutdownRequested(false);

void featureEvaluatorSignalHandler(int) {
    shutdownRequested = true;
}

int main(int argc, char* argv[]) {
    signal(SIGTERM, featureEvaluatorSignalHandler);
    signal(SIGINT, featureEvaluatorSignalHandler);

    std::string address = "localhost:50051";
    if (argc > 1) address = argv[1];

    sdv::platform::lifecyclemgr::FeatureEvaluator evaluator(address);

    std::thread evalThread([&evaluator]() {
        evaluator.run();
    });

    while (!shutdownRequested) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    evaluator.stop();
    evalThread.join();

    return 0;
}
