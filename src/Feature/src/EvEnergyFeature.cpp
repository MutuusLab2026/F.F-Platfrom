#include "Feature/EvEnergyFeature.h"
#include "FeatureCommunication/EventBus/EventBusProxy.h"
#include "FeatureCommunication/EventBus/EventId.h"

#include <thread>
#include <chrono>
#include <signal.h>
#include <string>

using namespace sdv::platform::communications::eventbus;
using namespace sdv::platform::lifecyclemgr;

namespace sdv::feature {

EvEnergyFeature::EvEnergyFeature(EventBusInterface& eventBus)
    : Feature("EvEnergyFeature", eventBus), battery_(85) {}

void EvEnergyFeature::execute() {
    log(LogLevel::info, "EV 에너지 모니터링 대기 중 — FLAG_ON 수신 시 활성화");
    int idleCount = 0;

    while (!isStopRequested()) {
        std::this_thread::sleep_for(std::chrono::seconds(1));

        auto events = pollEvents();

        if (!flag_.isEnabled()) {
            if (++idleCount % 3 == 0) {
                log(LogLevel::info, "[IDLE] Flag OFF — 이벤트 수신 대기 중 (" + std::to_string(idleCount) + "s)");
            }
            continue;
        }
        idleCount = 0;

        if (events.empty()) {
            log(LogLevel::info, "[ACTIVE] Flag ON — 배터리: " + std::to_string(battery_) + "% | Navigation 이벤트 대기 중");
        }

        for (const auto& event : events) {
            switch (event.getEventId()) {
            case EventId::VehicleLocationUpdate:
                processVehicleLocation(event.getMessage());
                break;

            case EventId::RoadInfoUpdate:
                processRoadInfo(event.getMessage());
                break;

            default:
                break;
            }
        }
    }

    log(LogLevel::info, "최종 배터리 잔량: " + std::to_string(battery_) + "%");
}

void EvEnergyFeature::processVehicleLocation(const std::string& message) {
    log(LogLevel::info, "차량 위치 수신: " + message);
    battery_ -= 3;
    log(LogLevel::info, "배터리 잔량: " + std::to_string(battery_) +
        "% | 예상 주행 가능 거리: " + std::to_string(battery_ * 4) + "km");
}

void EvEnergyFeature::processRoadInfo(const std::string& message) {
    log(LogLevel::info, "도로 정보 수신: " + message);
    if (message.find("오르막") != std::string::npos) {
        log(LogLevel::warn, "오르막 감지: 에너지 소모 증가 예상, 에코 모드 권장");
    } else if (message.find("내리막") != std::string::npos) {
        log(LogLevel::info, "내리막 감지: 회생제동 최적화 모드 활성화");
        battery_ += 1;
        log(LogLevel::info, "회생제동으로 배터리 회수: " + std::to_string(battery_) + "%");
    } else {
        log(LogLevel::info, "평지 주행: 표준 에너지 모드 유지");
    }
}

}  // namespace sdv::feature

int main(int argc, char* argv[]) {
    std::string address = "localhost:50051";
    if (argc > 1) address = argv[1];

    signal(SIGTERM, sdv::platform::lifecyclemgr::Feature::signalHandler);
    signal(SIGINT, sdv::platform::lifecyclemgr::Feature::signalHandler);

    sdv::platform::communications::eventbus::EventBusProxy proxy(address);
    sdv::feature::EvEnergyFeature feature(proxy);
    return feature.run();
}
