#pragma once

#include <string>
#include <vector>
#include <atomic>
#include <chrono>
#include <mutex>
#include <map>
#include <memory>
#include <fstream>

namespace unleash { class UnleashClient; }

namespace sdv::platform::centercommunication {

struct SignalData {
    std::string type;
    std::string target;
    std::string payload;
    std::chrono::system_clock::time_point timestamp;

    std::string serialize() const;
    static SignalData deserialize(const std::string& line);
};

class Signal {
public:
    Signal(const std::string& unleashUrl,
           const std::string& apiToken,
           const std::string& appName,
           const std::string& inboundPath,
           const std::string& outboundPath,
           const std::vector<std::string>& featureNames,
           int pollIntervalSec,
           int metricIntervalSec);
    ~Signal();

    void start();
    void stop();
    bool isRunning() const;

private:
    void pollToggleStates();
    void processOutboundWarnings();
    void writeToFile(const std::string& filePath, const SignalData& data);
    std::vector<SignalData> readAndClearFile(const std::string& filePath);
    void signalLog(const std::string& timestamp, const std::string& level, const std::string& msg);

    std::string unleashUrl_;
    std::string apiToken_;
    std::string appName_;
    std::string inboundPath_;
    std::string outboundPath_;
    std::vector<std::string> featureNames_;

    std::unique_ptr<unleash::UnleashClient> unleashClient_;
    std::map<std::string, bool> previousStates_;
    int refreshCounter_;

    int pollIntervalSec_;
    int metricIntervalSec_;

    std::atomic<bool> running_;
    std::mutex fileMutex_;
    std::ofstream logFile_;
};

}  // namespace sdv::platform::centercommunication
