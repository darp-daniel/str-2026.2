#pragma once
#include "block.hpp"
#include <chrono>
#include <cstdint>

class Alarm {
private:
  static constexpr uint32_t MAX_TIME_ACTIVE = 5000; // 5s até o override
  std::chrono::steady_clock::time_point timeActivated{};
  bool active = false;

public:
  Alarm() = default;
  ~Alarm() = default;

  void ativar();
  void desativar();
  bool chamarBlock(std::chrono::steady_clock::time_point agora,
                   Block &blockActuator);

  bool isActive() const;
  uint32_t getElapsedMs(std::chrono::steady_clock::time_point agora) const;
};
;
