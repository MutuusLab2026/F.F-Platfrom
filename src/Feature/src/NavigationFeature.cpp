#include "Feature/NavigationFeature.h"
#include "FeatureCommunication/EventBus/EventBusProxy.h"
#include "FeatureCommunication/EventBus/EventId.h"
#include "FeatureCommunication/EventBus/Event.h"

#include <thread>
#include <chrono>
#include <signal.h>
#include <string>

using namespace sdv::platform::communications::eventbus;
using namespace sdv::platform::lifecyclemgr;

namespace sdv::feature {

static const char* locations[] = {
    "서울 강남구 테헤란로 (37.5012, 127.0396)",
    "서울 서초구 반포대로 (37.4923, 127.0068)",
    "경기 성남시 분당구 판교로 (37.3948, 127.1112)",
    "경기 용인시 수지구 죽전로 (37.3245, 127.1058)",
    "경기 화성시 동탄대로 (37.2064, 127.0718)"
};

static const char* roadInfos[] = {
    "직진 3km 도심도로 (제한속도 60km/h, 평지, 신호 5개)",
    "우회전 후 직진 5km 간선도로 (제한속도 80km/h, 완만한 내리막)",
    "고속도로 진입 8km (제한속도 110km/h, 평지, 터널 1개)",
    "고속도로 직진 10km (제한속도 100km/h, 오르막 경사 3%)",
    "고속도로 출구 → 시내도로 2km (제한속도 60km/h, 내리막 경사 5%)"
};

NavigationFeature::NavigationFeature(EventBusInterface& eventBus)
    : Feature("NavigationFeature", eventBus) {}

void NavigationFeature::execute() {
    log(LogLevel::info, "내비게이션 대기 중 — FLAG_ON 수신 시 브로드캐스트 시작");
    int idleCount = 0;

    while (!isStopRequested()) {
        pollEvents();

        if (!flag_.isEnabled()) {
            if (++idleCount % 3 == 0) {
                log(LogLevel::info, "[IDLE] Flag OFF — 브로드캐스트 대기 중 (" + std::to_string(idleCount) + "s)");
            }
            std::this_thread::sleep_for(std::chrono::seconds(1));
            continue;
        }
        idleCount = 0;

        log(LogLevel::info, ">>> FLAG ON 수신 — 브로드캐스트 시작 <<<");

        for (int i = 0; i < broadcastCount_ && !isStopRequested() && flag_.isEnabled(); i++) {
            log(LogLevel::info, "=== " + std::to_string(i + 1) + "/" + std::to_string(broadcastCount_) + "회차 정보 브로드캐스트 ===");

            log(LogLevel::info, std::string("차량 위치 전송: ") + locations[i]);
            if (!eventBus_.sendEvent(Event(EventId::VehicleLocationUpdate, locations[i]))) {
                log(LogLevel::warn, "차량 위치 이벤트 전송 실패");
            }

            log(LogLevel::info, std::string("도로 정보 전송: ") + roadInfos[i]);
            if (!eventBus_.sendEvent(Event(EventId::RoadInfoUpdate, roadInfos[i]))) {
                log(LogLevel::warn, "도로 정보 이벤트 전송 실패");
            }

            if (i < broadcastCount_ - 1) {
                for (int s = 0; s < 3 && !isStopRequested() && flag_.isEnabled(); s++) {
                    pollEvents();
                    std::this_thread::sleep_for(std::chrono::seconds(1));
                }
            }
        }

        if (!isStopRequested()) {
            log(LogLevel::info, "브로드캐스트 완료 — FLAG_OFF 후 다시 FLAG_ON 시 재시작");
            flag_.disable();
        }
    }
}

}  // namespace sdv::feature

int main(int argc, char* argv[]) {
    std::string address = "localhost:50051";
    if (argc > 1) address = argv[1];

    signal(SIGTERM, sdv::platform::lifecyclemgr::Feature::signalHandler);
    signal(SIGINT, sdv::platform::lifecyclemgr::Feature::signalHandler);

    sdv::platform::communications::eventbus::EventBusProxy proxy(address);
    sdv::feature::NavigationFeature feature(proxy);
    return feature.run();
}
