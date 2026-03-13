#include "LifeCycleManager/Feature.h"

#include <iomanip>
#include <chrono>
#include <unistd.h>
#include <sys/stat.h>
#include <algorithm>
#include <cctype>

namespace sdv::platform::lifecyclemgr {

std::atomic<bool> Feature::stopRequested_(false);

std::string Feature::normalizeFileName(const std::string& name) {
    std::string result;
    for (char c : name) {
        if (c == ' ') {
            result += '_';
        } else {
            result += static_cast<char>(std::tolower(c));
        }
    }
    return result;
}

Feature::Feature(const std::string& name, EventBusInterface& eventBus)
    : eventBus_(eventBus)
    , name_(name)
    , componentId_(-1) {
    mkdir("logs", 0755);
    logFilePath_ = "logs/" + normalizeFileName(name) + ".log";
    logFile_.open(logFilePath_, std::ios::out | std::ios::trunc);
}

Feature::~Feature() {
    if (logFile_.is_open()) {
        logFile_.close();
    }
}

void Feature::run() {
    componentId_ = eventBus_.registerComponent();
    if (componentId_ <= 0) {
        log(LogLevel::error, "EventBus registration failed. Terminating.");
        return;
    }
    log(LogLevel::info, "started (ID:" + std::to_string(componentId_) +
        ", PID:" + std::to_string(getpid()) + ")");

    execute();

    eventBus_.unRegister(componentId_);
    log(LogLevel::info, "stopped");
}

void Feature::log(LogLevel level, const std::string& message) {
    if (!logFile_.is_open()) return;

    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    auto tm = std::localtime(&time);

    const char* levelStr;
    switch (level) {
        case LogLevel::info:  levelStr = "INFO "; break;
        case LogLevel::warn:  levelStr = "WARN "; break;
        case LogLevel::error: levelStr = "ERROR"; break;
    }

    logFile_ << "[" << std::put_time(tm, "%Y-%m-%d %H:%M:%S") << "] "
             << "[" << levelStr << "] "
             << "[" << name_ << "] "
             << message << std::endl;
}

const std::string& Feature::getName() const {
    return name_;
}

int64_t Feature::getComponentId() const {
    return componentId_;
}

void Feature::requestStop() {
    stopRequested_ = true;
}

bool Feature::isStopRequested() const {
    return stopRequested_;
}

void Feature::signalHandler(int) {
    stopRequested_ = true;
}

}  // namespace sdv::platform::lifecyclemgr
