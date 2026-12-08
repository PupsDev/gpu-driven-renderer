#ifndef RENDERER_CORE_PROFILING_SCOPED_TIMER_H_
#define RENDERER_CORE_PROFILING_SCOPED_TIMER_H_

#include <chrono>
#include <iostream>
#include <string>

namespace renderer {

class ScopedTimer {
public:
  explicit ScopedTimer(const std::string& name)
      : name_(name),
        start_(Clock::now()) {}

  ~ScopedTimer() {
    const auto end = Clock::now();

    const double elapsed =
        std::chrono::duration<double, std::milli>(
            end - start_).count();

    std::cout << name_ << ": "
              << elapsed << " ms\n";
  }

  ScopedTimer(const ScopedTimer&) = delete;
  ScopedTimer& operator=(const ScopedTimer&) = delete;

private:
  using Clock = std::chrono::steady_clock;

  std::string name_;
  Clock::time_point start_;
};

}  // namespace renderer

#endif