#pragma once

#include "altair/altair.hpp"
#include "profile/profile.hpp"

#include <atomic>
#include <memory>
#include <thread>
#include <condition_variable>

#include <mutex>

namespace altair {

class Runtime {
public:
  Runtime(std::unique_ptr<Machine> machine, Profile profile);
  ~Runtime();

  Runtime(const Runtime &) = delete;
  Runtime &operator=(const Runtime &) = delete;

  void start();
  void runFrontPanel();
  void stop() noexcept;

  void runCPU();
  void stopCPU();
  void singleStep();


private:
  std::unique_ptr<Machine> machine_;
  Profile profile_;

  std::atomic<bool> stopCPU_{false};
  std::atomic<bool> stopBridge_{false};
  std::thread cpuThread_;
  std::thread bridgeThread_;


  std::mutex cpuMutex_;
  std::condition_variable cpuCV_;

  bool cpuRunning_ = false;
  bool stepRequested_ = false;
};

} // namespace altair
