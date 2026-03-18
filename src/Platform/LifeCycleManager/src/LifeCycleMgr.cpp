#include "LifeCycleManager/LifeCycleMgr.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <chrono>
#include <thread>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <linux/limits.h>

namespace sdv::platform::lifecyclemgr {

LifeCycleMgr::LifeCycleMgr()
    : address_("0.0.0.0:50051") {}

LifeCycleMgr::~LifeCycleMgr() {
    shutdown();
}

std::string LifeCycleMgr::resolveExecPath(const std::string& execName) {
    char buf[PATH_MAX];
    ssize_t len = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (len == -1) return "./" + execName;
    buf[len] = '\0';
    std::string exePath(buf);
    auto pos = exePath.rfind('/');
    if (pos != std::string::npos) {
        return exePath.substr(0, pos) + "/" + execName;
    }
    return "./" + execName;
}

bool LifeCycleMgr::loadConfig(const std::string& configPath) {
    std::ifstream file(configPath);
    if (!file.is_open()) {
        std::cerr << "[LifeCycleMgr] Failed to open config: " << configPath << std::endl;
        return false;
    }

    std::cout << "[LifeCycleMgr] Loading config: " << configPath << std::endl;

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;

        std::istringstream iss(line);
        std::string key, value;
        if (!(iss >> key)) continue;
        if (key[0] == '#') continue;

        if (!(iss >> value)) {
            std::cerr << "[LifeCycleMgr] Invalid config line: " << line << std::endl;
            continue;
        }

        if (key == "address") {
            address_ = value;
        } else if (key == "communication") {
            communications_.push_back({value, -1, false});
            std::cout << "[LifeCycleMgr] Communication: " << value << std::endl;
        } else if (key == "feature") {
            features_.push_back({value, -1, false});
            std::cout << "[LifeCycleMgr] Feature: " << value << std::endl;
        }
    }

    if (communications_.empty() && features_.empty()) {
        std::cerr << "[LifeCycleMgr] No processes defined in config." << std::endl;
        return false;
    }

    std::cout << "[LifeCycleMgr] " << communications_.size() << " communication(s), "
              << features_.size() << " feature(s) loaded.\n" << std::endl;
    return true;
}

void LifeCycleMgr::spawnProcess(const std::string& execName) {
    std::string execPath = resolveExecPath(execName);

    pid_t pid = fork();
    if (pid == 0) {
        execl(execPath.c_str(), execName.c_str(), address_.c_str(), nullptr);
        std::cerr << "Failed to exec " << execPath << std::endl;
        _exit(1);
    } else if (pid > 0) {
        auto updatePid = [&](std::vector<ProcessInfo>& list) {
            for (auto& p : list) {
                if (p.execName == execName && p.pid == -1) {
                    p.pid = pid;
                    p.alive = true;
                    return true;
                }
            }
            return false;
        };
        if (!updatePid(communications_)) updatePid(features_);

        std::cout << "[LifeCycleMgr] Spawned " << execName
                  << " (PID:" << pid << ")" << std::endl;
    } else {
        std::cerr << "[LifeCycleMgr] fork() failed for " << execName << std::endl;
    }
}

void LifeCycleMgr::start() {
    mkdir("logs", 0755);

    std::cout << "==========================================" << std::endl;
    std::cout << " SDV Feature Flag Platform" << std::endl;
    std::cout << "==========================================" << std::endl;

    for (auto& c : communications_) {
        spawnProcess(c.execName);
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    for (auto& f : features_) {
        spawnProcess(f.execName);
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
    std::cout << std::endl;
}

void LifeCycleMgr::monitor() {
    auto checkProcess = [](ProcessInfo& p) -> bool {
        if (!p.alive) return false;
        int status;
        pid_t result = waitpid(p.pid, &status, WNOHANG);
        if (result != 0) p.alive = false;
        return p.alive;
    };

    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(3));
        std::cout << "[LifeCycleMgr] --- Process Status ---" << std::endl;

        for (auto& c : communications_) {
            checkProcess(c);
            std::cout << "[LifeCycleMgr]   [comm] " << c.execName
                      << " (PID:" << c.pid << ") : "
                      << (c.alive ? "running" : "stopped") << std::endl;
        }

        int featureRunning = 0;
        for (auto& f : features_) {
            if (checkProcess(f)) featureRunning++;
            std::cout << "[LifeCycleMgr]   [feat] " << f.execName
                      << " (PID:" << f.pid << ") : "
                      << (f.alive ? "running" : "stopped") << std::endl;
        }

        if (featureRunning == 0) {
            std::cout << "[LifeCycleMgr] All features stopped." << std::endl;
            break;
        }
    }
}

void LifeCycleMgr::terminateWithTimeout(std::vector<ProcessInfo>& list,
                                        const std::string& label) {
    static constexpr int timeoutSeconds = 5;

    for (auto& p : list) {
        if (p.alive) kill(p.pid, SIGTERM);
    }

    for (auto& p : list) {
        if (!p.alive) continue;

        bool exited = false;
        for (int i = 0; i < timeoutSeconds * 10; ++i) {
            int status;
            pid_t result = waitpid(p.pid, &status, WNOHANG);
            if (result != 0) {
                exited = true;
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }

        if (!exited) {
            std::cerr << "[LifeCycleMgr] " << label << " " << p.execName
                      << " (PID:" << p.pid << ") not responding, sending SIGKILL"
                      << std::endl;
            kill(p.pid, SIGKILL);
            waitpid(p.pid, nullptr, 0);
        }
        p.alive = false;
    }
    list.clear();
}

void LifeCycleMgr::shutdown() {
    if (communications_.empty() && features_.empty()) return;

    std::cout << "[LifeCycleMgr] Shutting down..." << std::endl;

    terminateWithTimeout(features_, "[feat]");
    terminateWithTimeout(communications_, "[comm]");

    std::cout << "[LifeCycleMgr] Platform shutdown complete." << std::endl;
}

}  // namespace sdv::platform::lifecyclemgr

int main(int argc, char* argv[]) {
    std::string configPath = "config/SdvPlatform.conf";
    if (argc > 1) configPath = argv[1];

    sdv::platform::lifecyclemgr::LifeCycleMgr mgr;
    if (!mgr.loadConfig(configPath)) {
        std::cerr << "[LifeCycleMgr] Config load failed. Aborting." << std::endl;
        return 1;
    }
    mgr.start();
    mgr.monitor();
    mgr.shutdown();

    return 0;
}
