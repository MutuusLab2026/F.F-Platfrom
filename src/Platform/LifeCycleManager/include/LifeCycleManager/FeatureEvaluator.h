#pragma once

#include "FeatureCommunication/EventBus/EventBusProxy.h"
#include "FeatureCommunication/EventBus/Event.h"
#include "FeatureCommunication/EventBus/EventId.h"

#include <string>
#include <atomic>
#include <cstdint>

namespace sdv::platform::lifecyclemgr {

using sdv::platform::communications::eventbus::EventBusProxy;
using sdv::platform::communications::eventbus::Event;
using sdv::platform::communications::eventbus::EventId;

class FeatureEvaluator {
public:
    static constexpr const char* defaultInboundPath = "logs/SignalsInbound.cmd";
    static constexpr const char* defaultOutboundPath = "logs/SignalsOutbound.cmd";

    FeatureEvaluator(const std::string& eventBusAddress,
                     const std::string& inboundPath = defaultInboundPath,
                     const std::string& outboundPath = defaultOutboundPath);

    void run();
    void stop();

private:
    void processSignals();
    bool sendFlagOn(const std::string& featureName);
    bool sendFlagOff(const std::string& featureName);
    bool sendKillSwitch(const std::string& featureName);
    void sendWarning(const std::string& target, const std::string& message);

    EventBusProxy eventBusProxy_;
    int64_t componentId_;
    std::string inboundPath_;
    std::string outboundPath_;
    std::atomic<bool> running_;
};

}  // namespace sdv::platform::lifecyclemgr
