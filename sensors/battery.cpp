#include "battery.hpp"
#include <algorithm>

Battery::Battery(float tensao_inicial_v) {
  medirTensao(tensao_inicial_v);
  calcularSoC();
  isCritical();
  isLow();
}

void Battery::medirTensao(float tensao_v) {
  tensao = std::clamp(tensao_v, 0.0f, V_MAX);
}

void Battery::medirTensaoAdc(uint16_t adc_raw) {
  constexpr float INV_ADC_SCALE = V_MAX / ADC_MAX;
  medirTensao(static_cast<float>(adc_raw) * INV_ADC_SCALE);
}

// Utilizar SoC padrão de bateria de 3.3V
void Battery::calcularSoC() {
  // Interpolação Linear
  constexpr float INV_DIFF = 1.0f / DIFF_STATES;
  float raw = (tensao - CRITICAL_STATE) * INV_DIFF;
  SoC = std::clamp(raw, 0.0f, 1.0f);
}

bool Battery::isLow() {
  if (tensao <= LOW_STATE) {
    lowState = true;
  } else if (tensao > LOW_STATE + HYSTERESIS) {
    lowState = false;
  }
  return lowState;
}

bool Battery::isCritical() {
  if (tensao <= CRITICAL_STATE) {
    criticalState = true;
  } else if (tensao > CRITICAL_STATE + HYSTERESIS) {
    criticalState = false;
  }
  return criticalState;
}

float Battery::getTensao() const { return tensao; }
float Battery::getSoC() const { return SoC; }
