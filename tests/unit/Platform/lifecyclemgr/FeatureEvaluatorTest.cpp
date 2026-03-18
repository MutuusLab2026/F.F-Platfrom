#include "LifeCycleManager/FeatureEvaluator.h"
#include "TestAssert.h"

#include <grpcpp/grpcpp.h>
#include "eventbus.grpc.pb.h"

#include <atomic>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#define main feature_evaluator_original_main
#include "src/Platform/LifeCycleManager/src/FeatureEvaluator.cpp"
#undef main

using namespace sdv::platform::lifecyclemgr;

namespace {

class FakeEventBusService final : public sdv::platform::EventBus::Service {
public:
    grpc::Status registerComponent(grpc::ServerContext*,
                                   const sdv::platform::RegisterRequest*,
                                   sdv::platform::RegisterResponse* response) override {
        response->set_component_id(100);
        return grpc::Status::OK;
    }

    grpc::Status unRegister(grpc::ServerContext*,
                            const sdv::platform::UnRegisterRequest*,
                            sdv::platform::UnRegisterResponse*) override {
        return grpc::Status::OK;
    }

    grpc::Status sendEvent(grpc::ServerContext*,
                           const sdv::platform::SendEventRequest* request,
                           sdv::platform::SendEventResponse*) override {
        std::lock_guard<std::mutex> lock(mutex_);
        received_.push_back({request->event_id(), request->message()});
        return grpc::Status::OK;
    }

    grpc::Status getEventQueue(grpc::ServerContext*,
                               const sdv::platform::GetEventQueueRequest* request,
                               sdv::platform::GetEventQueueResponse* response) override {
        response->set_component_id(request->component_id());
        return grpc::Status::OK;
    }

    int receivedCount() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return static_cast<int>(received_.size());
    }

private:
    struct EventRow {
        int32_t id;
        std::string message;
    };
    mutable std::mutex mutex_;
    std::vector<EventRow> received_;
};

}  // namespace

int main() {
    sqa::test::TestCounter tc;
    namespace fs = std::filesystem;

    fs::create_directories("tests/mockup/generated");
    const std::string inbound = "tests/mockup/generated/FeatureEvaluatorInbound.cmd";
    const std::string outbound = "tests/mockup/generated/FeatureEvaluatorOutbound.cmd";

    {
        std::ofstream in(inbound, std::ios::trunc);
        in << "FLAG_ON:AdasFeature\n";
        in << "FLAG_OFF:EvEnergyFeature\n";
        in << "KILL:NavigationFeature\n";
        in << "UNKNOWN:Whatever\n";
    }
    std::ofstream(outbound, std::ios::trunc).close();

    FakeEventBusService service;
    grpc::ServerBuilder builder;
    int selectedPort = 0;
    builder.AddListeningPort("127.0.0.1:0", grpc::InsecureServerCredentials(), &selectedPort);
    builder.RegisterService(&service);
    std::unique_ptr<grpc::Server> server = builder.BuildAndStart();
    std::thread serverThread([&server]() { server->Wait(); });

    const std::string address = "127.0.0.1:" + std::to_string(selectedPort);
    FeatureEvaluator evaluator(address, inbound, outbound);

    std::thread evalThread([&evaluator]() { evaluator.run(); });
    std::this_thread::sleep_for(std::chrono::milliseconds(2600));
    evaluator.stop();
    evalThread.join();

    server->Shutdown();
    serverThread.join();

    sqa::test::check(tc, service.receivedCount() >= 3, "FeatureEvaluator sends flag events to EventBus");

    std::ifstream inAfter(inbound);
    std::string rest;
    std::getline(inAfter, rest);
    sqa::test::check(tc, rest.empty(), "FeatureEvaluator clears inbound command file");

    std::ifstream outCheck(outbound);
    std::string outLine;
    bool warningFound = false;
    while (std::getline(outCheck, outLine)) {
        if (outLine.find("WARNING:NavigationFeature:KillSwitch activated") != std::string::npos) {
            warningFound = true;
            break;
        }
    }
    sqa::test::check(tc, warningFound, "FeatureEvaluator writes warning for kill switch");

    return sqa::test::finalize(tc, "FeatureEvaluatorTest");
}
