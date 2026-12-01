// Testes unitários isolados das classes do firmware: Alarm, Block, Battery e Ignition.
#include "alarm.hpp"
#include "battery.hpp"
#include "block.hpp"
#include "ignition.hpp"
#include "mini_teste.hpp"

#include <chrono>
#include <cstring>

using Clock = std::chrono::steady_clock;

// ===================================================================== Block

TESTE(block_estado_inicial) {
  Block b(26, 27);
  b.init();
  CHECA(!b.isBlocked());
  CHECA(b.getReason() == BlockReason::NONE);
  CHECA(std::strcmp(b.getReasonString(), "Normal") == 0);
}

TESTE(block_usuario_e_desbloqueio) {
  Block b;
  b.lockByUser();
  CHECA(b.isBlocked());
  CHECA(b.getReason() == BlockReason::USER_COMMAND);
  CHECA(std::strcmp(b.getReasonString(), "Comando usuario") == 0);

  // Não sobrescreve motivo quando já bloqueado
  b.lockByOverride();
  CHECA(b.isBlocked());
  CHECA(b.getReason() == BlockReason::USER_COMMAND);

  b.unlock();
  CHECA(!b.isBlocked());
  CHECA(b.getReason() == BlockReason::NONE);
  CHECA(std::strcmp(b.getReasonString(), "Normal") == 0);
}

TESTE(block_override_e_idempotencia_unlock) {
  Block b;
  b.unlock(); // já desbloqueado: não altera nada
  CHECA(!b.isBlocked());

  b.lockByOverride();
  CHECA(b.isBlocked());
  CHECA(b.getReason() == BlockReason::ALARM_OVERRIDE);
  CHECA(std::strcmp(b.getReasonString(), "Violacao painel") == 0);

  // Não sobrescreve motivo quando já bloqueado
  b.lockByUser();
  CHECA(b.getReason() == BlockReason::ALARM_OVERRIDE);
}

// ===================================================================== Alarm

TESTE(alarm_estado_inicial_e_desativar) {
  Alarm a;
  Block b;
  auto agora = Clock::now();
  CHECA(!a.isActive());
  CHECA(a.getElapsedMs(agora) == 0);
  CHECA(!a.chamarBlock(agora, b));
  CHECA(!b.isBlocked());

  a.ativar();
  CHECA(a.isActive());
  a.desativar();
  CHECA(!a.isActive());
  CHECA(a.getElapsedMs(Clock::now()) == 0);
}

TESTE(alarm_dispara_block_em_5000ms_e_nao_antes) {
  Alarm a;
  Block b;
  a.ativar();
  auto t_ativ = Clock::now();

  // Antes de 5000 ms não bloqueia
  CHECA(!a.chamarBlock(t_ativ + std::chrono::milliseconds(4900), b));
  CHECA(!b.isBlocked());

  // getElapsedMs coerente
  uint32_t dt = a.getElapsedMs(t_ativ + std::chrono::milliseconds(2500));
  CHECA(dt >= 2490 && dt <= 2600);

  // A partir de 5000 ms dispara override
  CHECA(a.chamarBlock(t_ativ + std::chrono::milliseconds(5050), b));
  CHECA(b.isBlocked());
  CHECA(b.getReason() == BlockReason::ALARM_OVERRIDE);

  // Já bloqueado: chamada seguinte retorna false
  CHECA(!a.chamarBlock(t_ativ + std::chrono::milliseconds(6000), b));
}

// =================================================================== Battery

TESTE(battery_estado_inicial_e_medicao_volts) {
  Battery bat;
  CHECA_PERTO(bat.getTensao(), 3.3f, 1e-5);
  CHECA_PERTO(bat.getSoC(), 1.0f, 1e-5);
  CHECA(!bat.isLow());
  CHECA(!bat.isCritical());

  // Clamp fora da faixa [0, 3.3V]
  bat.medirTensao(5.0f);
  CHECA_PERTO(bat.getTensao(), 3.3f, 1e-5);
  bat.medirTensao(-1.0f);
  CHECA_PERTO(bat.getTensao(), 0.0f, 1e-5);
}

TESTE(battery_medicao_adc_12bit) {
  Battery bat;
  bat.medirTensaoAdc(0);
  CHECA_PERTO(bat.getTensao(), 0.0f, 1e-5);

  bat.medirTensaoAdc(4095);
  CHECA_PERTO(bat.getTensao(), 3.3f, 1e-5);

  bat.medirTensaoAdc(2048);
  CHECA_PERTO(bat.getTensao(), 1.65f, 0.01);
}

TESTE(battery_soc_e_limiares_com_histerese) {
  Battery bat;

  // Normal (3.0 V)
  bat.medirTensao(3.0f);
  bat.calcularSoC();
  CHECA(!bat.isLow());
  CHECA(!bat.isCritical());
  CHECA(bat.getSoC() > 0.8f && bat.getSoC() < 0.9f);

  // Baixa (<= 2.5 V)
  bat.medirTensao(2.5f);
  bat.calcularSoC();
  CHECA(bat.isLow());
  CHECA(!bat.isCritical());

  // Dentro da histerese de baixa (2.53 V <= 2.55 V): continua baixa
  bat.medirTensao(2.53f);
  CHECA(bat.isLow());

  // Acima da histerese (2.60 V > 2.55 V): sai de baixa
  bat.medirTensao(2.60f);
  CHECA(!bat.isLow());

  // Crítica (<= 1.5 V)
  bat.medirTensao(1.5f);
  bat.calcularSoC();
  CHECA(bat.isCritical());
  CHECA(bat.isLow());
  CHECA_PERTO(bat.getSoC(), 0.0f, 1e-5);

  // Dentro da histerese de crítica (1.53 V <= 1.55 V): continua crítica
  bat.medirTensao(1.53f);
  CHECA(bat.isCritical());

  // Acima da histerese crítica (1.60 V): sai de crítica, mas segue baixa
  bat.medirTensao(1.60f);
  CHECA(!bat.isCritical());
  CHECA(bat.isLow());
}

TESTE(battery_construtor_com_tensao_inicial) {
  Battery bat(1.4f);
  CHECA_PERTO(bat.getTensao(), 1.4f, 1e-5);
  CHECA_PERTO(bat.getSoC(), 0.0f, 1e-5);
  CHECA(bat.isCritical());
  CHECA(bat.isLow());
}

// ================================================================== Ignition

TESTE(ignition_estado_inicial_e_switch) {
  Ignition ign;
  CHECA(!ign.getState());
  CHECA_PERTO(ign.getFrequency(), 0.0f, 1e-5);

  ign.lerSwitch(true);
  CHECA(ign.getState());
  ign.lerSwitch(false);
  CHECA(!ign.getState());
}

TESTE(ignition_combustao_e_corte_por_bloqueio) {
  Ignition ign;

  // Chave desligada: sem combustão
  ign.lerSwitch(false);
  ign.combustao(50, false);
  CHECA_PERTO(ign.getFrequency(), 0.0f, 1e-5);

  // Chave ligada e veículo desbloqueado: combustão ativa (30 Hz)
  ign.lerSwitch(true);
  ign.combustao(50, false);
  CHECA(ign.getState());
  CHECA_PERTO(ign.getFrequency(), 30.0f, 1e-5);

  // Bloqueio acionado com chave ainda ligada: corta frequência para 0 Hz
  ign.combustao(0, true);
  CHECA(ign.getState());
  CHECA_PERTO(ign.getFrequency(), 0.0f, 1e-5);

  // Desbloqueia com chave ligada: volta a 30 Hz
  ign.combustao(50, false);
  CHECA_PERTO(ign.getFrequency(), 30.0f, 1e-5);

  // Desliga chave: zera frequência
  ign.lerSwitch(false);
  ign.combustao(50, false);
  CHECA(!ign.getState());
  CHECA_PERTO(ign.getFrequency(), 0.0f, 1e-5);
}

MINI_MAIN
