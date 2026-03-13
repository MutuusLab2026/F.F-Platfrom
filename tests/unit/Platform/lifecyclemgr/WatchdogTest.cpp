#include "LifeCycleManager/Watchdog.h"
#include "Communications/EventBus/Event.h"
#include "Communications/EventBus/EventId.h"
#include "MockEventBus.h"
#include "TestAssert.h"

#include <map>
#include <stdexcept>

#define main watchdog_original_main
#include "src/Platform/LifeCycleManager/src/Watchdog.cpp"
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
    Watchdog watchdog(okBus);
    watchdog.run();
    sqa::test::check(tc, okBus.registerCalls == 1, "Watchdog registers once");
    sqa::test::check(tc, okBus.unRegisterCalls == 1, "Watchdog unregisters on quit");
    sqa::test::check(tc, okBus.getQueueCalls >= 1, "Watchdog polls queue");

    // Failure path: unknown event id should not crash, and Quit should still terminate.
    UnknownThenQuitBus unknownBus;
    Watchdog watchdogUnknown(unknownBus);
    bool noThrowUnknown = true;
    try {
        watchdogUnknown.run();
    } catch (...) {
        noThrowUnknown = false;
    }
    sqa::test::check(tc, noThrowUnknown, "Watchdog handles unknown event without exception");

    SilentThenQuitBus silentBus;
    Watchdog watchdogSilent(silentBus);
    bool noThrowSilent = true;
    try {
        watchdogSilent.run();
    } catch (...) {
        noThrowSilent = false;
    }
    sqa::test::check(tc, noThrowSilent, "Watchdog handles inactivity health-check path");

    ThrowingQueueBus throwingBus;
    Watchdog watchdogThrow(throwingBus);
    bool throws = false;
    try {
        watchdogThrow.run();
    } catch (const std::runtime_error&) {
        throws = true;
    }
    sqa::test::check(tc, throws, "Watchdog propagates queue exception");

    return sqa::test::finalize(tc, "WatchdogTest");
}
