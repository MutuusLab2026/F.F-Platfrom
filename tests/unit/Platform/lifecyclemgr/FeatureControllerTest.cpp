#include "LifeCycleManager/FeatureController.h"
#include "FeatureCommunication/EventBus/Event.h"
#include "FeatureCommunication/EventBus/EventId.h"
#include "MockEventBus.h"
#include "TestAssert.h"

#include <map>
#include <stdexcept>

#define main featurecontroller_original_main
#include "src/Platform/LifeCycleManager/src/FeatureController.cpp"
#undef main

using namespace sdv::platform::lifecyclemgr;
using namespace sdv::platform::communications::eventbus;

namespace {

class QuitOnFirstPollBus final : public sqa::test::MockEventBus {
public:
    EventQueue getEventQueue(int64_t componentId) override {
        if (!quitInjected_[componentId]) {
            enqueueFor(componentId, Event(EventId::QuitTheSystem, "quit"));
            quitInjected_[componentId] = true;
        }
        return sqa::test::MockEventBus::getEventQueue(componentId);
    }

private:
    std::map<int64_t, bool> quitInjected_;
};

class ThrowingQueueBus final : public sqa::test::MockEventBus {
public:
    EventQueue getEventQueue(int64_t) override {
        throw std::runtime_error("queue failure");
    }
};

class UnknownThenQuitBus final : public sqa::test::MockEventBus {
public:
    EventQueue getEventQueue(int64_t componentId) override {
        if (!injected_[componentId]) {
            enqueueFor(componentId, Event(static_cast<EventId>(1234), "unknown"));
            enqueueFor(componentId, Event(EventId::QuitTheSystem, "quit"));
            injected_[componentId] = true;
        }
        return sqa::test::MockEventBus::getEventQueue(componentId);
    }

private:
    std::map<int64_t, bool> injected_;
};

class SilentThenQuitBus final : public sqa::test::MockEventBus {
public:
    EventQueue getEventQueue(int64_t componentId) override {
        pollCount_++;
        if (pollCount_ >= 12 && !quitInjected_[componentId]) {
            enqueueFor(componentId, Event(EventId::QuitTheSystem, "quit"));
            quitInjected_[componentId] = true;
        }
        return sqa::test::MockEventBus::getEventQueue(componentId);
    }

private:
    int pollCount_ = 0;
    std::map<int64_t, bool> quitInjected_;
};

}  // namespace

int main() {
    sqa::test::TestCounter tc;

    QuitOnFirstPollBus okBus;
    FeatureController controller(okBus);
    controller.run();
    sqa::test::check(tc, okBus.registerCalls == 1, "FeatureController registers once");
    sqa::test::check(tc, okBus.unRegisterCalls == 1, "FeatureController unregisters on quit");
    sqa::test::check(tc, okBus.getQueueCalls >= 1, "FeatureController polls queue");

    UnknownThenQuitBus unknownBus;
    FeatureController controllerUnknown(unknownBus);
    bool noThrowUnknown = true;
    try {
        controllerUnknown.run();
    } catch (...) {
        noThrowUnknown = false;
    }
    sqa::test::check(tc, noThrowUnknown, "FeatureController handles unknown event without exception");

    SilentThenQuitBus silentBus;
    FeatureController controllerSilent(silentBus);
    bool noThrowSilent = true;
    try {
        controllerSilent.run();
    } catch (...) {
        noThrowSilent = false;
    }
    sqa::test::check(tc, noThrowSilent, "FeatureController handles inactivity health-check path");

    ThrowingQueueBus throwingBus;
    FeatureController controllerThrow(throwingBus);
    bool throws = false;
    try {
        controllerThrow.run();
    } catch (const std::runtime_error&) {
        throws = true;
    }
    sqa::test::check(tc, throws, "FeatureController propagates queue exception");

    return sqa::test::finalize(tc, "FeatureControllerTest");
}
