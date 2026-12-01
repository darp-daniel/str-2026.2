#include "ignition.hpp"
#include <chrono>

Ignition::Ignition(float Dfrequency)
    : timeIgnition{}, frequency(Dfrequency), state(false) {}

Ignition::~Ignition() {}

void Ignition::lerSwitch(bool switchState) { state = switchState; }

void Ignition::combustao(uint32_t dt_ms, bool isVehicleBlocked) {
  (void)dt_ms;
  if (state && !isVehicleBlocked) {
    timeIgnition = std::chrono::steady_clock::now();
    frequency = 30.0f;
  } else {
    frequency = 0.0f;
    if (!state) {
      timeIgnition = std::chrono::steady_clock::time_point{};
    }
  }
}

bool Ignition::getState() const { return state; }

float Ignition::getFrequency() const { return frequency; }
