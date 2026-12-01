# Testes Unitários das Classes do Firmware (`teste/`)

Esta pasta contém os testes unitários isolados das classes do firmware de telemetria veicular (`Alarm`, `Block`, `Battery` e `Ignition`), compilados diretamente no PC sem necessidade da placa ESP32 ou ESP-IDF.

## O que é testado ([teste_classes.cpp](teste_classes.cpp))

- **`Block`** (`include/block.hpp` + `sim/nucleo/block_host.cpp`): estado inicial, `lockByUser()`, `lockByOverride()`, precedência de motivo quando já bloqueado, `unlock()` e `getReasonString()`.
- **`Alarm`** (`include/alarm.hpp` + `sensors/alarm.cpp`): estado inicial, `ativar()`, `desativar()`, `getElapsedMs()`, disparo de `chamarBlock()` após 5000 ms e não reacionamento quando já bloqueado.
- **`Battery`** (`include/battery.hpp` + `sensors/battery.cpp`): medição em Volts (`medirTensao`), leitura bruta ADC 12-bit (`medirTensaoAdc`), clamp `[0, 3.3 V]`, `calcularSoC()`, limiares `LOW_STATE` (`2.5 V`) / `CRITICAL_STATE` (`1.5 V`) e histerese (`0.05 V`).
- **`Ignition`** (`include/ignition.hpp` + `sensors/ignition.cpp`): estado inicial, `lerSwitch()`, `combustao()` ligada/desligada/bloqueada e `getFrequency()`.

## Como compilar e rodar

### Primeira execução (configuração + build + execução)

```bash
cmake -S teste -B teste/build -G Ninja
cmake --build teste/build
ctest --test-dir teste/build --output-on-failure -V
```

*(Caso não tenha o Ninja instalado, omita `-G Ninja`.)*

### Reexecuções após pequenas alterações

```bash
cmake --build teste/build && ./teste/build/teste_classes
```

ou via CTest:

```bash
cmake --build teste/build && ctest --test-dir teste/build --output-on-failure -V
```

## Testes unitários do simulador (`sim/`)

Para rodar também os testes unitários do protocolo, modelos físicos, cenários, ESP virtual e verificador de prazos:

```bash
cmake -S sim -B sim/build -G Ninja
cmake --build sim/build
ctest --test-dir sim/build -R '^(protocolo|modelos|cenario|esp_virtual|verificador)$' --output-on-failure -V
```
