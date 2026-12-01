# Template de Análise Estática para Estimativa de WCET — Projeto `str-2026.2`

> [!NOTE]
> Este template foi estruturado para a análise estática de **WCET (*Worst-Case Execution Time*)** das classes do firmware de telemetria veicular (`Alarm`, `Block`, `Battery`, `Ignition`) e do protocolo `sim_protocol.h`, considerando a execução no alvo **ESP32 (Xtensa LX6) com FreeRTOS**.

---

## 1. Premissas de Hardware, SO e Compilação

Preencha ou confirme os parâmetros exatos da compilação usada na análise:

| Parâmetro | Valor no Projeto (`config.defaults` / ESP-IDF) | Impacto no WCET |
| :--- | :--- | :--- |
| **MCU / Arquitetura** | ESP32 (Xtensa LX6) | Pipeline de 5 estágios; FPU single-precision (`float`) em hardware; `double` emulado em software |
| **Configuração de Núcleos** | `CONFIG_FREERTOS_UNICORE=y` | Todas as tarefas concorrem no mesmo núcleo (RTA unicore clássico) |
| **Tick do FreeRTOS** | `CONFIG_FREERTOS_HZ=1000` ($1\text{ ms}$) | Granularidade de `xTaskDelayUntil` e preempção por tick |
| **Escalonamento** | `CONFIG_FREERTOS_USE_PREEMPTION=y` | Preemptivo por prioridade fixa |
| **Compilador e Otimização** | `xtensa-esp32-elf-g++` (`-O2` ou `-Os`, C++17) | **Obrigatório** analisar o assembly gerado com a mesma flag de produção |
| **Memória de Código** | SPI Flash (com I-Cache) / IRAM | *Cache miss* na Flash adiciona penalidade significativa (~10–40+ ciclos/linha) |
| **Baud Rate UART0** | `115200 bps` (8N1 = 10 bits/byte) | $\approx 86{,}8\ \mu\text{s/byte}$ caso `ESP_LOGx` ou `uart_write_bytes` bloqueie no buffer TX |

---

## 2. Metodologia de Análise Estática de WCET

A estimativa estática de cada método segue 5 etapas:

1. **Extração do Grafo de Fluxo de Controle (CFG):** dividir o método em *Blocos Básicos* ($BB_0, BB_1, \dots, BB_k$), sequências lineares de código sem desvios internos.
2. **Análise de Fluxo (*Flow Analysis*):**
   - Determinar cota superior estática $N_{\max}$ para cada laço (*Loop Bound*).
   - Verificar ausência de recursão, alocação dinâmica (`new`/`malloc`) e exceções C++.
   - Identificar caminhos mutuamente exclusivos (*Infeasible Paths*).
3. **Modelagem de Baixo Nível ($c_i$):** contabilizar os ciclos de cada bloco básico a partir do assembly (ou estimativa conservadora por operação) + penalidade de *cache miss* e chamadas de funções (*callees*).
4. **Cálculo do Caminho Crítico (Tree-based / IPET):**
   $$\text{WCET}_{\text{método}} = \max_{p \in \mathcal{P}} \sum_{b \in p} \left( c_b^{\text{CPU}} + c_b^{\text{mem}} + c_b^{\text{callee}} \right) \cdot x_b$$
   onde $x_b$ é o número máximo de execuções do bloco $b$ no caminho $p$.
5. **Análise de Escalonabilidade por Tarefa (RTA):** compor o tempo de computação $C_i$ da tarefa a partir dos métodos chamados, somar o bloqueio máximo $B_i$ (seções críticas/mutex) e interferência $I_i$ de tarefas de maior prioridade:
   $$R_i^{(k+1)} = C_i + B_i + \sum_{j \in hp(i)} \left\lceil \frac{R_i^{(k)}}{T_j} \right\rceil C_j \le D_i$$

---

## 3. Ficha-Template por Método (Modelo Reutilizável)

```markdown
### Classe `<NomeClasse>` — Método `<assinatura()>`

- **Arquivo / Linhas:** `<caminho>#L<ini>-L<fim>`
- **Tarefa(s) Chamadora(s):** `<ex.: T1/T2 (prio 5), T4 (prio 8)>`
- **Executa sob Mutex / Seção Crítica?** `[ ] Sim (qual: ___)  [ ] Não`
- **Status de Compilação:** `[ ] Compila  [ ] Bloqueado`

#### Checklist de Determinismo Estático
| Critério | Status | Observação |
| :--- | :---: | :--- |
| Laços sem limite estático (*unbounded loops*) | `[ ] OK / [ ] Risco` | $N_{\max} = \dots$ |
| Recursão direta ou indireta | `[ ] OK / [ ] Risco` | |
| Alocação dinâmica (`new`/`malloc`/`std::vector`) | `[ ] OK / [ ] Risco` | |
| Operações `double` (emulação SW na ESP32) | `[ ] OK / [ ] Risco` | |
| Chamadas de SO / Driver / I/O bloqueante | `[ ] OK / [ ] Risco` | |
| Uso de pilha estática (`-fstack-usage`) | `___ bytes` | |

#### Tabela de Blocos Básicos (CFG)
| Bloco | Linhas C++ | Operações Principais / Assembly | Ciclos ($c_b$) | Execuções Máx. ($x_b$) | Subtotal (ciclos) |
| :---: | :---: | :--- | :---: | :---: | :---: |
| `BB0` | `L__-L__` | Entrada + checagem de guarda | `___` | `1` | `___` |
| `BB1` | `L__-L__` | Corpo / cálculo / chamada | `___` | `___` | `___` |
| `BB2` | `L__-L__` | Retorno | `___` | `1` | `___` |

#### Cálculo Final do Método
- **Caminho Crítico ($p^*$):** `BB0 -> ... -> BBk`
- **Ciclos Totais ($C_{\text{ciclos}}$):** `___ ciclos`
- **Margem de Cache/Pipeline ($\alpha$, ex.: 1,2–1,5):** `___`
- **$\text{WCET}_{\text{estimado}}$ @ 240 MHz:** `___ µs`
```

---

## 4. Fichas Pré-Estruturadas das Classes do Projeto `str-2026.2`

---

### 4.1 Classe `Alarm` ([include/alarm.hpp](../include/alarm.hpp) / [sensors/alarm.cpp](../sensors/alarm.cpp))

| Método | Pior Caminho | Callees Críticos | Complexidade | WCET (ciclos) | WCET ($\mu$s @ 240 MHz) |
| :--- | :--- | :--- | :---: | :---: | :---: |
| `Alarm::ativar()` | `!active == true` | `steady_clock::now()` | $O(1)$ | *preencher* | *preencher* |
| `Alarm::desativar()` | `active == true` | nenhum | $O(1)$ | *preencher* | *preencher* |
| `Alarm::chamarBlock()` | `active && elapsed>=5000 && !isBlocked()` | `div64` (`duration_cast`), `Block::isBlocked()`, `Block::lockByOverride()` | $O(1)$ | *preencher* | *preencher* |
| `Alarm::isActive()` | direto | nenhum | $O(1)$ | *preencher* | *preencher* |
| `Alarm::getElapsedMs()` | `active == true && elapsed > 0` | `div64` (`duration_cast`) | $O(1)$ | *preencher* | *preencher* |

---

### 4.2 Classe `Block` ([include/block.hpp](../include/block.hpp) / [commands/block.cpp](../commands/block.cpp))

- **Status atual:** Compila no host via `sim/nucleo/block_host.cpp`; firmware real usa `commands/block.cpp` (ESP-IDF GPIO + `ESP_LOGI`).
- **Laços / Recursão / Heap:** Nenhum no código da classe ($O(1)$).

| Método | Pior Caminho | Callees Críticos | Complexidade | WCET (ciclos) | WCET ($\mu$s @ 240 MHz) |
| :--- | :--- | :--- | :---: | :---: | :---: |
| `Block::init()` | único (só no boot) | `gpio_set_level`, `gpio_reset_pin`, `gpio_set_direction`, `updateHardware` | $O(1)$ | *preencher* | *preencher* |
| `Block::lockByUser()` | `!blocked == true` | `updateHardware()` | $O(1)$ | *preencher* | *preencher* |
| `Block::lockByOverride()` | `!blocked == true` | `updateHardware()` | $O(1)$ | *preencher* | *preencher* |
| `Block::unlock()` | `blocked == true` | `updateHardware()` | $O(1)$ | *preencher* | *preencher* |
| `Block::updateHardware()` | único | `gpio_set_level()`, `getReasonString()`, **`ESP_LOGI()`** | $O(1)$* | *preencher* | *preencher* |
| `Block::isBlocked()` | único | nenhum | $O(1)$ | *preencher* | *preencher* |
| `Block::getReason()` | único | nenhum | $O(1)$ | *preencher* | *preencher* |
| `Block::getReasonString()` | `switch` (4 casos) | nenhum | $O(1)$ | *preencher* | *preencher* |

---

### 4.3 Classe `Battery` ([include/battery.hpp](../include/battery.hpp) / [sensors/battery.cpp](../sensors/battery.cpp))

- **Status atual:** **Não compila** (erros de sintaxe e divergência de interface com `src/main.cpp`). A análise de assembly só poderá ser fechada após a correção da classe.
- **Laços / Recursão / Heap:** Nenhum ($O(1)$).
- **Atenção de WCET (Microarquitetura ESP32):**
  - Em `medirTensao()`: `adc_reading * (3.3 / 4095)` utiliza literais `double` (`3.3`). Sem sufixo `f` (`3.3f / 4095.0f`), o compilador converte `adc_reading` para `double`, executa multiplicação em software (`__muldf3`, dezenas/centenas de ciclos no Xtensa LX6) e converte de volta para `float`.
  - Em `calcularSoC()`: `CRITICAL_STATE` (`3.1`) e `DIFF_STATES` (`1.2`) também são `double` e envolvem divisão em software (`__divdf3`). Trocar por `constexpr float` e multiplicar pelo inverso pré-calculado (`1.0f / DIFF_STATES`) reduz drasticamente o WCET.

| Método | Pior Caminho | Callees / Operações Críticas | Complexidade | WCET (ciclos) | WCET ($\mu$s @ 240 MHz) |
| :--- | :--- | :--- | :---: | :---: | :---: |
| `Battery::medirTensao(float)` | único | `fmul` (se `float`) ou `__muldf3` (se `double`) | $O(1)$ | *preencher* | *preencher* |
| `Battery::calcularSoC()` | único | `fsub` + `fdiv` (ou `__divdf3` se `double`) | $O(1)$ | *preencher* | *preencher* |
| `Battery::isLow()` | comparação `float` | `fcmp` | $O(1)$ | *preencher* | *preencher* |
| `Battery::isCritical()` | comparação `float` | `fcmp` | $O(1)$ | *preencher* | *preencher* |
| `Battery::getSoC()` | retorno direto | nenhum | $O(1)$ | *preencher* | *preencher* |

---

### 4.4 Classe `Ignition` ([include/ignition.hpp](../include/ignition.hpp) / [sensors/ignition.cpp](../sensors/ignition.cpp))

- **Status atual:** **Não compila** (erros de sintaxe, palavra reservada `switch`, assinatura divergente de `combustao()` com `src/main.cpp`). A análise de assembly deve ser concluída após a correção.
- **Laços / Recursão / Heap:** Nenhum ($O(1)$).
- **Atenção de WCET:**
  - Em `combustao()`, o ramo `if (state && !isVehicleBlocked)` chama `std::chrono::steady_clock::now()` a cada ciclo de 50 ms — verifique se essa leitura de relógio é realmente necessária em `combustao()` ou se o `dt_ms` passado por `main.cpp` já substitui o acesso ao timer de sistema.

| Método | Pior Caminho | Callees / Operações Críticas | Complexidade | WCET (ciclos) | WCET ($\mu$s @ 240 MHz) |
| :--- | :--- | :--- | :---: | :---: | :---: |
| `Ignition::lerSwitch(bool)` | único | atribuição booleana | $O(1)$ | *preencher* | *preencher* |
| `Ignition::combustao(...)` | `state && !isVehicleBlocked` | `steady_clock::now()` (se mantido) | $O(1)$ | *preencher* | *preencher* |
| `Ignition::getState()` | único | nenhum | $O(1)$ | *preencher* | *preencher* |
| `Ignition::getFrequency()` | único | nenhum | $O(1)$ | *preencher* | *preencher* |

---

## 5. Tabela Consolidada de Composição das Tarefas (FreeRTOS) e RTA

Preencha esta tabela após calcular os WCETs individuais de cada classe/método para provar escalonabilidade frente aos prazos da Tabela I (`sim/README.md` / `src/main.cpp`):

| Tarefa (`src/main.cpp` / `sim_link.cpp`) | Prioridade | Tipo | Período / $T_{\min}$ ($T_i$) | Deadline ($D_i$) | Métodos Invocados no Pior Caso | $C_i$ ($\mu$s) | $B_i$ ($\mu$s) | $R_i$ ($\mu$s) | Margem ($D_i - R_i$) | Status |
| :--- | :---: | :---: | :---: | :---: | :--- | :---: | :---: | :---: | :---: | :---: |
| **`sim_rx`** | `10` (maior) | Esporádica / UART | Rajada UART ($\le 64\text{ B}$) | — | `uart_read_bytes` + $64 \times$ `simp_alimentar` + `memcpy` + `xQueueSend` | `___` | `___` | `___` | `___` | `[ ]` |
| **`T4_comando`** | `8` | Esporádica (fila) | Rajada comandos | `30 000 µs` (30 ms) | `xQueueReceive` + `lockByUser` + `Ignition::combustao` + `publicarEstado` (`simp_montar` + `uart_write_bytes`) | `___` | `___` | `___` | `___` | `[ ]` |
| **`T1/T2 sensores_alarme`** | `5` | Periódica | `50 000 µs` (50 ms) | `50 000 µs` (T1/T2) / `100 000 µs` (T3) | `ultimoQuadro` + `Alarm::ativar` + `Alarm::chamarBlock` (`lockByOverride`) + `Battery::medirTensao` + `calcularSoC` + `isLow` + `isCritical` + `Ignition::lerSwitch` + `combustao` + `publicarEstado` + `ESP_LOGI` (a cada 2 s) | `___` | `___` | `___` | `___` | `[ ]` |

### Notas para Cálculo do Bloqueio $B_i$

- **`g_mutex` (herança de prioridade FreeRTOS):** `T4_comando` (prio 8) pode ser bloqueada por `T1/T2` (prio 5) pelo tempo máximo em que `T1/T2` segura `g_mutex` (linhas `148–178` de `src/main.cpp`).
- **`g_tx` (mutex de TX UART0 em `sim_link.cpp`):** `T4_comando` pode ser bloqueada por uma chamada simultânea de `sim_link::enviar()` iniciada por `T1/T2` (`uart_write_bytes` de 22 bytes para `EspParaSim`).
- **`g_mux` (spinlock `taskENTER_CRITICAL`):** seção crítica curta (cópia de 20 bytes de `SimParaEsp`), desabilita interrupções brevemente.
