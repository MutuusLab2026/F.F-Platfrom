#include "CenterCommunication/Signal.h"

#include <unleash/Client/unleashClient.hpp>
#include <unleash/Configuration/clientConfig.hpp>
#include <unleash/Domain/context.hpp>
#include <unleash/EventHandler/eventHandler.hpp>

#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <thread>
#include <chrono>
#include <signal.h>

namespace sdv::platform::centercommunication {

// ── SignalData ────────────────────────────────────────────────────────────────

std::string SignalData::serialize() const {
    return type + ":" + target + ":" + payload;
}

SignalData SignalData::deserialize(const std::string& line) {
    SignalData data;
    data.timestamp = std::chrono::system_clock::now();

    auto first = line.find(':');
    if (first == std::string::npos) {
        data.type = line;
        return data;
    }
    data.type = line.substr(0, first);

    auto second = line.find(':', first + 1);
    if (second == std::string::npos) {
        data.target = line.substr(first + 1);
        return data;
    }
    data.target = line.substr(first + 1, second - first - 1);
    data.payload = line.substr(second + 1);

    return data;
}

// ── Signal ────────────────────────────────────────────────────────────────────

Signal::Signal(const std::string& unleashUrl,
               const std::string& apiToken,
               const std::string& appName,
               const std::string& inboundPath,
               const std::string& outboundPath,
               const std::vector<std::string>& featureNames,
               int pollIntervalSec,
               int metricIntervalSec)
    : unleashUrl_(unleashUrl)
    , apiToken_(apiToken)
    , appName_(appName)
    , inboundPath_(inboundPath)
    , outboundPath_(outboundPath)
    , featureNames_(featureNames)
    , pollIntervalSec_(pollIntervalSec)
    , metricIntervalSec_(metricIntervalSec)
    , running_(false)
    , refreshCounter_(0) {}

Signal::~Signal() {
    stop();
}

void Signal::start() {
    running_ = true;

    std::cout << "[Signal] Starting. Unleash: " << unleashUrl_
              << " App: " << appName_
              << " Poll: " << pollIntervalSec_ << "s"
              << " Metric: " << metricIntervalSec_ << "s"
              << " Features: " << featureNames_.size() << std::endl;

    unleash::ClientConfig config(unleashUrl_, apiToken_, appName_);
    config.setRefreshInterval(std::chrono::seconds(pollIntervalSec_));
    config.setMetricsInterval(std::chrono::seconds(metricIntervalSec_));

    unleash::Context ctx;
    unleashClient_ = std::make_unique<unleash::UnleashClient>(config, ctx);

    unleashClient_->onReady([this]() {
        std::cout << "[Signal] Unleash SDK ready. Starting toggle polling." << std::endl;
    });

    unleashClient_->onError([](const unleash::EventHandler::ClientError& err) {
        std::cerr << "[Signal] Unleash SDK error: " << err.message
                  << " (" << err.details << ")" << std::endl;
    });

    unleashClient_->start();

    std::cout << "[Signal] Waiting for Unleash SDK to become ready..." << std::endl;
    for (int i = 0; i < 30 && running_ && !unleashClient_->isReady(); i++) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    if (!unleashClient_->isReady()) {
        std::cerr << "[Signal] Unleash SDK failed to become ready within timeout." << std::endl;
    }

    for (const auto& name : featureNames_) {
        previousStates_[name] = false;
    }

    logFile_.open("logs/Signal.log", std::ios::out | std::ios::trunc);
    if (!logFile_.is_open()) {
        std::cerr << "[Signal] Failed to open logs/Signal.log" << std::endl;
    } else {
        std::cout << "[Signal] Log file opened: logs/Signal.log" << std::endl;
    }

    while (running_) {
        if (unleashClient_->isReady()) {
            pollToggleStates();
        }
        processOutboundWarnings();
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    unleashClient_->stop();
    std::cout << "[Signal] Stopped." << std::endl;
}

void Signal::stop() {
    running_ = false;
}

bool Signal::isRunning() const {
    return running_;
}

void Signal::pollToggleStates() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    auto tm = std::localtime(&time);

    std::ostringstream ts;
    ts << std::put_time(tm, "%Y-%m-%d %H:%M:%S");
    std::string timestamp = ts.str();

    std::string summary;
    bool anyChanged = false;
    refreshCounter_++;
    bool refreshCycle = (refreshCounter_ % 5 == 0);

    for (const auto& name : featureNames_) {
        bool currentState = unleashClient_->isEnabled(name);
        bool previousState = previousStates_[name];

        std::string shortName = name;
        if (shortName.size() > 12) shortName = shortName.substr(0, 12);

        if (!summary.empty()) summary += " | ";
        summary += shortName + ":" + (currentState ? "ON" : "OFF");

        if (currentState != previousState) {
            previousStates_[name] = currentState;
            anyChanged = true;

            SignalData data;
            data.timestamp = std::chrono::system_clock::now();
            data.target = name;

            if (currentState) {
                data.type = "FLAG_ON";
                data.payload = "on";
            } else {
                data.type = "FLAG_OFF";
                data.payload = "off";
            }

            signalLog(timestamp, "CHANGE", data.type + " -> " + name);
            std::cout << "[Signal] Toggle changed: " << data.serialize() << std::endl;
            writeToFile(inboundPath_, data);
        } else if (currentState && refreshCycle) {
            SignalData data;
            data.timestamp = std::chrono::system_clock::now();
            data.type = "FLAG_ON";
            data.target = name;
            data.payload = "on";

            signalLog(timestamp, "RESEND", "FLAG_ON -> " + name);
            writeToFile(inboundPath_, data);
        }
    }

    signalLog(timestamp, anyChanged ? "POLL*" : "POLL ", summary);
}

void Signal::processOutboundWarnings() {
    auto warnings = readAndClearFile(outboundPath_);
    for (const auto& data : warnings) {
        std::cout << "[Signal] Outbound: " << data.serialize() << std::endl;
    }
}

void Signal::signalLog(const std::string& timestamp, const std::string& level, const std::string& msg) {
    if (!logFile_.is_open()) return;
    logFile_ << "[" << timestamp << "] [" << level << "] [Signal] " << msg << std::endl;
}

void Signal::writeToFile(const std::string& filePath, const SignalData& data) {
    std::lock_guard<std::mutex> lock(fileMutex_);
    std::ofstream out(filePath, std::ios::app);
    if (out.is_open()) {
        out << data.serialize() << std::endl;
    }
}

std::vector<SignalData> Signal::readAndClearFile(const std::string& filePath) {
    std::lock_guard<std::mutex> lock(fileMutex_);
    std::vector<SignalData> result;

    std::ifstream in(filePath);
    if (!in.is_open()) return result;

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        result.push_back(SignalData::deserialize(line));
    }
    in.close();

    if (!result.empty()) {
        std::ofstream clear(filePath, std::ios::trunc);
    }

    return result;
}

}  // namespace sdv::platform::centercommunication

// ── config parser ─────────────────────────────────────────────────────────────

struct SignalConfig {
    std::string unleashUrl  = "http://localhost:4242/api/frontend";
    std::string apiToken    = "default:development.frontend-secret-token";
    std::string appName     = "sdv-platform";
    int pollIntervalSec     = 5;
    int metricIntervalSec   = 10;
    std::vector<std::string> featureNames;
};

static SignalConfig loadConfig(const std::string& configPath) {
    SignalConfig cfg;
    std::ifstream in(configPath);
    if (!in.is_open()) {
        std::cerr << "[Signal] Cannot open config: " << configPath << std::endl;
        return cfg;
    }

    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;

        std::istringstream iss(line);
        std::string key, value;
        iss >> key;
        std::getline(iss >> std::ws, value);
        if (!value.empty() && value.back() == '\r') value.pop_back();

        if (key == "unleash_url")             cfg.unleashUrl = value;
        else if (key == "unleash_token")      cfg.apiToken   = value;
        else if (key == "unleash_app")        cfg.appName    = value;
        else if (key == "unleash_poll_sec")   cfg.pollIntervalSec  = std::stoi(value);
        else if (key == "unleash_metric_sec") cfg.metricIntervalSec = std::stoi(value);
        else if (key == "feature")            cfg.featureNames.push_back(value);
    }

    return cfg;
}

// ── main ──────────────────────────────────────────────────────────────────────

static std::atomic<bool> shutdownRequested(false);

void signalHandler(int) { shutdownRequested = true; }

int main(int argc, char* argv[]) {
    signal(SIGTERM, signalHandler);
    signal(SIGINT, signalHandler);

    std::string configPath = "config/SdvPlatform.conf";
    if (argc > 1) configPath = argv[1];

    SignalConfig cfg = loadConfig(configPath);

    if (cfg.featureNames.empty()) {
        std::cerr << "[Signal] No features found in config. Exiting." << std::endl;
        return 1;
    }

    std::cout << "[Signal] Config loaded — "
              << cfg.featureNames.size() << " features, "
              << "Unleash: " << cfg.unleashUrl << std::endl;

    sdv::platform::centercommunication::Signal signal(
        cfg.unleashUrl, cfg.apiToken, cfg.appName,
        "logs/SignalsInbound.cmd",
        "logs/SignalsOutbound.cmd",
        cfg.featureNames,
        cfg.pollIntervalSec,
        cfg.metricIntervalSec);

    std::thread signalThread([&signal]() { signal.start(); });

    while (!shutdownRequested) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    signal.stop();
    signalThread.join();

    return 0;
}
