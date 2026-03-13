#pragma once

#include "Communications/EventBus/EventBusInterface.h"
#include "Communications/EventBus/Event.h"
#include "Communications/EventBus/EventQueue.h"

#include <string>
#include <atomic>
#include <cstdint>
#include <fstream>

namespace sdv::platform::lifecyclemgr {

using sdv::platform::communications::eventbus::EventBusInterface;
using sdv::platform::communications::eventbus::Event;
using sdv::platform::communications::eventbus::EventQueue;
using sdv::platform::communications::eventbus::EventId;

enum class LogLevel {
    info,
    warn,
    error
};

class Feature {
public:
    Feature(const std::string& name, EventBusInterface& eventBus);
    virtual ~Feature();

    void run();

    const std::string& getName() const;
    int64_t getComponentId() const;

    static void requestStop();
    static void signalHandler(int signum);

protected:
    virtual void execute() = 0;
    bool isStopRequested() const;
    void log(LogLevel level, const std::string& message);

    EventBusInterface& eventBus_;
    std::string name_;
    int64_t componentId_;

private:
    static std::string normalizeFileName(const std::string& name);

    std::ofstream logFile_;
    std::string logFilePath_;
    static std::atomic<bool> stopRequested_;
};

}  // namespace sdv::platform::lifecyclemgr
