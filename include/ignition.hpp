#pragma once
#include <chrono>
#include <cstdint>

class Ignition {
private:
  std::chrono::steady_clock::time_point timeIgnition{};
  float frequency = 0.0f;
  bool state = false;

public:
  explicit Ignition(float Dfrequency = 0.0f);
  ~Ignition();

  void lerSwitch(bool switchState);
  void combustao(uint32_t dt_ms, bool isVehicleBlocked);

  bool getState() const;
  float getFrequency() const;
};
