#pragma once

#include "altair/altair.hpp"
#include "profile/profile.hpp"

#include <atomic>
#include <memory>
#include <thread>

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

private:
  std::unique_ptr<Machine> machine_;
  Profile profile_;

  std::atomic<bool> stopCPU_{false};
  std::atomic<bool> stopBridge_{false};
  std::thread cpuThread_;
  std::thread bridgeThread_;
};

} // namespace altair
