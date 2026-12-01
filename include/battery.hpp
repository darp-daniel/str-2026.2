#pragma once
#include <cstdint>

#define LOW_STATE 2.5f
#define CRITICAL_STATE 1.5f
#define DIFF_STATES 1.8f

class Battery {
public:
  static constexpr float V_MAX = 3.3f;
  static constexpr float HYSTERESIS = 0.05f;
  static constexpr float ADC_MAX = 4095.0f;

private:
  float tensao = V_MAX;
  float SoC = 1.0f;
  bool lowState = false;
  bool criticalState = false;

public:
  Battery() = default;
  explicit Battery(float tensao_inicial_v);
  ~Battery() = default;

  // Recebe tensão já em Volts (0..3.3V) — compatível com main.cpp em modo HIL
  void medirTensao(float tensao_v);
  // Converte leitura bruta do ADC 12-bit (0..4095) para Volts — modo físico
  void medirTensaoAdc(uint16_t adc_raw);

  void calcularSoC();
  bool isLow();
  bool isCritical();

  // getters
  float getTensao() const;
  float getSoC() const;
};
