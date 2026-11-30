#include "alarm.hpp"

void Alarm::ativar() {
  if (!active) {
    active = true;
    timeActivated = std::chrono::steady_clock::now();
  }
}

void Alarm::desativar() {
  if (active) {
    active = false;
    timeActivated = std::chrono::steady_clock::time_point{};
  }
}

bool Alarm::chamarBlock(std::chrono::steady_clock::time_point agora,
                        Block &blockActuator) {
  if (!active) {
    return false;
  }

  auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                        agora - timeActivated)
                        .count();
  if (elapsed_ms >= MAX_TIME_ACTIVE && !blockActuator.isBlocked()) {
    blockActuator.lockByOverride();
    return true;
  }
  return false;
}

bool Alarm::isActive() const { return active; }

uint32_t
Alarm::getElapsedMs(std::chrono::steady_clock::time_point agora) const {
  if (!active) {
    return 0;
  }
  auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                        agora - timeActivated)
                        .count();
  return (elapsed_ms > 0) ? static_cast<uint32_t>(elapsed_ms) : 0;
}
