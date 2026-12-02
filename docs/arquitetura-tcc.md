# Documentação Técnica e Arquitetural — Sistema de Cronometragem IoT (TCC)

> **Repositório:** `kennedyHenrique/iot-race-timing-system`  
> **Última atualização:** Versão 1.0 — Arquitetura distribuída com 2x ESP32-C3 (ESP-NOW), Firebase RTDB e App Android (Kotlin/Compose)

---

## 1. Visão Geral do Sistema

O projeto consiste em um sistema distribuído de cronometragem competitiva estilo Fórmula 1 (*drag race* para dois veículos simultâneos) composto por três camadas desacopladas:

1. **Camada Embarcada (2x ESP32-C3 Super Mini — C++17 / PlatformIO):**
   * **Pórtico de Largada (`env:gate_start` / Mestre):** Controla o botão de início, a sequência luminosa do semáforo (Vermelho, Amarelo com atraso aleatório e Verde), os sensores óticos de largada (`START_A` e `START_B`), a detecção de queima de largada (*false start*), a referência temporal única (`millis()`) e o envio dos resultados à nuvem.
   * **Pórtico de Chegada (`env:gate_finish` / Nó Sensor):** Monitora os sensores óticos finais (`FINISH_A` e `FINISH_B`) com filtro de *debounce* e transmite eventos instantâneos ao pórtico de largada via protocolo ponto a ponto **ESP-NOW**.
2. **Camada de Nuvem (Google Firebase Realtime Database):** Armazena o estado da última bateria em `/latest_race` e o histórico em `/races`, entregando atualizações em tempo real via WebSocket.
3. **Camada de Apresentação Móvel (Android — Kotlin / Jetpack Compose / MVVM):** Consome os dados do Firebase, calcula a classificação final, os intervalos competitivos (*gap* em segundos) e aplica penalidades de desclassificação (`DSQ`) por queima de largada.

---

## 2. Registro de Decisões Arquiteturais (ADR / Changelog)

| ID | Decisão Técnica | Justificativa de Engenharia |
| :--- | :--- | :--- |
| **ADR-01** | **Remoção da classe `RaceTimer`** | O cronômetro simples fazia sentido apenas no protótipo de 1 carro disparado pelo sensor. No sistema competitivo de 2 carros, o marco zero ($t_0 = \text{greenTargetMs}$) é o acendimento da luz verde. Como um veículo pode largar *antes* da luz verde (gerando reação negativa $\Delta t < 0$) e há quatro eventos assíncronos ancorados no mesmo $t_0$, subtrair `now - greenTargetMs` diretamente na máquina de estados (`RaceController`) elimina estado redundante (princípio YAGNI). |
| **ADR-02** | **Separação em 2 ESP32-C3 via ESP-NOW** | Como os pórticos de largada e chegada ficam fisicamente distantes na pista, dividiu-se o firmware em dois papéis (`gate_start` e `gate_finish`) usando protocolo proprietário **ESP-NOW** (latência de $1\text{ ms}$ a $2\text{ ms}$ direto na camada MAC IEEE 802.11), evitando cabos longos e o *jitter* de protocolos TCP/IP. |
| **ADR-03** | **Monorepo PlatformIO com Build Condicional** | Ambos os firmwares residem em `firmware/` utilizando ambientes distintos no `platformio.ini` (`-D ROLE_START_GATE` e `-D ROLE_FINISH_GATE`). Isso garante fonte única de verdade para o protocolo binário (`EspNowProtocol.h`) e isola a biblioteca pesada do Firebase apenas no ESP32 da largada. |
| **ADR-04** | **Base Temporal Única no Nó Mestre** | Dois microcontroladores não possuem cristais osciladores sincronizados. O ESP32 da chegada atua estritamente orientado a eventos (sem enviar *timestamp* local), e o ESP32 da largada calcula todos os tempos usando seu próprio contador `millis()`. |
| **ADR-05** | **Nó fixo `/latest_race` no Firebase** | Consultar `/races` com `limitToLast(1)` sem índice numérico causava falha de ordenação lexicográfica (`"race_9500" > "race_12000"`). Publicar no nó fixo `/latest_race` garante leitura em $O(1)$ pelo aplicativo Android. |
| **ADR-06** | **Refatoração Android MVVM + Compose** | Atualização do `RaceResult.kt` (`@Keep`, `Locale.US`, regras de empate e dupla queima), gerenciamento de ciclo de vida do listener no `RaceRepository`/`RaceViewModel` (`onCleared()`) e exibição do placar F1 (`F1TelemetryRow`) na `MainActivity.kt`. |

---

## 3. Diagramas de Arquitetura e Comportamento

### 3.1 Topologia Distribuída do Sistema

```mermaid
flowchart TB
    subgraph SG_FINISH["Pórtico de Chegada — ESP32-C3 #2 (env:gate_finish)"]
        HW_FIN["Sensores Ópticos HW-201<br/>FINISH_A (GPIO0) | FINISH_B (GPIO1)"]
        FGC["FinishGateController<br/>(Debounce 1500 ms)"]
        ESPNOW_TX["EspNowManager (Sender)<br/>Sincronismo de Canal Wi-Fi"]
        HW_FIN -->|"Sinal Digital (3,3V)"| FGC
        FGC -->|"sendFinishEvent(lane)"| ESPNOW_TX
    end

    subgraph SG_START["Pórtico de Largada — ESP32-C3 #1 / Mestre (env:gate_start)"]
        HW_START["Sensores HW-201 (GPIO0, GPIO1)<br/>Botão START (GPIO3)<br/>Semáforo LEDs (GPIO4, GPIO5, GPIO6)"]
        ESPNOW_RX["EspNowManager (Receiver)<br/>Callback ISR + Deduplicação"]
        RC["RaceController<br/>Máquina de Estados e Referência t0"]
        FBM["FirebaseManager<br/>Serialização JSON"]

        HW_START <-->|"GPIO / Pull-up"| RC
        ESPNOW_RX -->|"consumeFinishA / B"| RC
        RC -->|"onRaceComplete(RaceData)"| FBM
    end

    subgraph SG_CLOUD["Nuvem — Google Firebase"]
        RTDB[("Firebase Realtime Database<br/>/latest_race e /races")]
    end

    subgraph SG_APP["Aplicativo Móvel — Android (Kotlin / Jetpack Compose)"]
        REPO["RaceRepository<br/>ValueEventListener (/latest_race)"]
        VM["RaceViewModel<br/>StateFlow&lt;RaceResult?&gt;"]
        MODEL["RaceResult.getStandings()<br/>Cálculo de Gap F1 e Regras DSQ"]
        UI["MainActivity / RaceDashboard<br/>F1TelemetryRow"]

        REPO --> VM
        VM --> MODEL
        MODEL --> UI
    end

    ESPNOW_TX ==>|"ESP-NOW 2,4 GHz<br/>FinishEventPacket (Latência ~1-2 ms)"| ESPNOW_RX
    FBM ==>|"HTTPS / TLS (Wi-Fi)"| RTDB
    RTDB ==>|"WebSocket Push em Tempo Real"| REPO
```

### 3.2 Diagrama de Sequência Temporal de uma Bateria

```mermaid
sequenceDiagram
    autonumber
    actor Op as Operador / Pilotos
    participant Chegada as ESP32 Chegada (#2)
    participant Largada as ESP32 Largada (#1)
    participant Cloud as Firebase RTDB
    participant App as App Android (MVVM)

    Note over Chegada,Largada: Fase 1 — Inicialização e Pareamento de Rádio
    Largada->>Cloud: Conecta ao Wi-Fi (Canal CH) e autentica
    Chegada->>Chegada: WiFi.scanNetworks() descobre canal CH do roteador
    Chegada->>Chegada: Trava rádio ESP-NOW no mesmo canal CH

    Note over Op,Largada: Fase 2 — Procedimento de Largada
    Op->>Largada: Posiciona Carros A/B (LOW) e pressiona BTN_START
    Largada->>Largada: Acende LED Vermelho (1000 ms)
    Largada->>Largada: Acende LED Amarelo (intervalo aleatório 1,0s a 2,5s)
    Note over Largada: Define marco zero: t0 = greenTargetMs

    opt Queima de Largada (Carro move antes do Verde)
        Op->>Largada: Carro cruza START_A/B antes de greenTargetMs
        Largada->>Largada: false_start = true | reaction_ms = now - t0 (< 0)
    end

    Largada->>Largada: Acende LED Verde (Início oficial da prova)

    Note over Op,Largada: Fase 3 — Reação e Percurso
    Op->>Largada: Carro A e Carro B deixam sensores START_A e START_B
    Largada->>Largada: Registra reaction_ms = now - t0 (se largada limpa)

    Note over Chegada,Largada: Fase 4 — Cruzamento da Linha de Chegada
    Op->>Chegada: Carro A corta feixe FINISH_A (HIGH para LOW)
    Chegada->>Largada: Envia FinishEventPacket(CAR_A, seq) via ESP-NOW
    Largada->>Largada: rxNow = millis() -> carA_total_ms = rxNow - t0

    Op->>Chegada: Carro B corta feixe FINISH_B (HIGH para LOW)
    Chegada->>Largada: Envia FinishEventPacket(CAR_B, seq) via ESP-NOW
    Largada->>Largada: rxNow = millis() -> carB_total_ms = rxNow - t0

    Note over Largada,App: Fase 5 — Telemetria e Classificação
    Largada->>Largada: Apaga LED Verde e encerra bateria (FINISHED)
    Largada->>Cloud: Grava JSON em /latest_race e /races/race_<id>
    Cloud-->>App: Dispara onDataChange(DataSnapshot)
    App->>App: RaceResult.getStandings() calcula P1, Gap (+X.XXX s) ou DSQ
    App->>Op: Atualiza placar F1TelemetryRow na tela
```

### 3.3 Máquina de Estados Finitos (`RaceController`)

```mermaid
stateDiagram-v2
    [*] --> IDLE : begin()

    IDLE --> COUNTDOWN_RED : BTN_START pressionado\ne START_A == LOW\ne START_B == LOW

    COUNTDOWN_RED --> COUNTDOWN_YELLOW : now - stateStartMs >= 1000 ms\n[Sorteia yellowDuration 1000..2500 ms]
    COUNTDOWN_RED --> COUNTDOWN_RED : checkFalseStart()

    COUNTDOWN_YELLOW --> RACING : now >= greenTargetMs\n[Acende LED Verde / Limpa fila ESP-NOW]
    COUNTDOWN_YELLOW --> COUNTDOWN_YELLOW : checkFalseStart()

    RACING --> FINISHED : carA_finished && carB_finished\n[Apaga LED Verde / Publica no Firebase]
    RACING --> RACING : Calcula reaction_ms e\nconsome pacotes ESP-NOW de chegada

    FINISHED --> IDLE : now - raceFinishedMs >= 5000 ms\n[Aguarda nova bateria]
```

---

## 4. Estratégia de Sincronismo Temporal sem Relógio Compartilhado

1. **Assimetria de Osciladores:** Cristais internos dos ESP32-C3 sofrem deriva térmica ($\pm 10\text{ ppm}$ a $\pm 50\text{ ppm}$) e são energizados em instantes distintos. Subtrair *timestamps* gerados em placas diferentes ($t_{\text{ESP2}} - t_{\text{ESP1}}$) introduziria erro sistemático, enquanto protocolos NTP via Wi-Fi adicionariam *jitter* de $10\text{ ms}$ a $100\text{ ms}$.
2. **Base Temporal Única (*Centralized Timestamping*):** Define-se $t_0 = \text{greenTargetMs}$ no contador `millis()` do ESP32 da Largada:
   * **Tempo de Reação:** $\Delta t_{\text{reação}, i} = t_{\text{largada}, i} - t_0$ (valores negativos indicam queima de largada).
   * **Tempo Total de Prova:** $T_{\text{total}, i} = t_{\text{rx}, i} - t_0 = (t_{\text{cruzamento}, i} + \delta_{\text{tx}, i}) - t_0$, onde $\delta_{\text{tx}, i} \approx 1\text{ a }2\text{ ms}$ é a latência do ESP-NOW.
3. **Cancelamento Diferencial no *Gap*:** Como ambos os pacotes atravessam o mesmo enlace de radiofrequência sob condições idênticas ($\delta_{\text{tx}, A} \approx \delta_{\text{tx}, B}$), o atraso de transmissão se anula no cálculo da diferença de chegada:
   $$\Delta T_{\text{gap}} = \left\vert{} T_{\text{total}, A} - T_{\text{total}, B} \right\vert{} = \left\vert{} (t_{\text{cruzamento}, A} - t_{\text{cruzamento}, B}) + (\delta_{\text{tx}, A} - \delta_{\text{tx}, B}) \right\vert{}$$
4. **Coexistência Wi-Fi + ESP-NOW:** Como o transceptor de $2{,}4\text{ GHz}$ do ESP32-C3 é único, o nó de chegada realiza uma varredura passiva (`WiFi.scanNetworks()`) na inicialização para descobrir o canal do roteador ao qual o nó de largada está conectado e fixa seu rádio no mesmo canal. Seções críticas atômicas (`noInterrupts()` / `interrupts()`) protegem a leitura dos *timestamps* capturados na interrupção `onDataRecv`.

---

## 5. Hardware, Pinagem e Cuidados Elétricos

### 5.1 Tabela de Pinagem — Pórtico de Largada (`ESP32-C3 #1`)

| Componente | Terminal | Pino ESP32-C3 | Modo / Observação |
| :--- | :--- | :--- | :--- |
| **Sensor HW-201 (Carro A)** | `VCC` / `GND` / `OUT` | `3V3` / `GND` / **`GPIO0`** | `INPUT_PULLUP` (`LOW` = carro alinhado) |
| **Sensor HW-201 (Carro B)** | `VCC` / `GND` / `OUT` | `3V3` / `GND` / **`GPIO1`** | `INPUT_PULLUP` (`LOW` = carro alinhado) |
| **Botão START** | Terminal 1 / Terminal 2 | **`GPIO3`** / `GND` | `INPUT_PULLUP` (`LOW` = acionado) |
| **LED Vermelho** | Ânodo (+) / Cátodo (-) | **`GPIO4`** (resistor $220\,\Omega$) / `GND` | `OUTPUT` — Fase inicial ($1{,}0\text{ s}$) |
| **LED Amarelo** | Ânodo (+) / Cátodo (-) | **`GPIO5`** (resistor $220\,\Omega$) / `GND` | `OUTPUT` — Atraso aleatório ($1{,}0\text{ s}$ a $2{,}5\text{ s}$) |
| **LED Verde** | Ânodo (+) / Cátodo (-) | **`GPIO6`** (resistor $220\,\Omega$) / `GND` | `OUTPUT` — Define o marco zero $t_0$ |

### 5.2 Tabela de Pinagem — Pórtico de Chegada (`ESP32-C3 #2`)

| Componente | Terminal | Pino ESP32-C3 | Modo / Observação |
| :--- | :--- | :--- | :--- |
| **Sensor HW-201 (Chegada A)** | `VCC` / `GND` / `OUT` | `3V3` / `GND` / **`GPIO0`** | `INPUT_PULLUP` (borda `HIGH -> LOW` dispara pacote `CAR_A`) |
| **Sensor HW-201 (Chegada B)** | `VCC` / `GND` / `OUT` | `3V3` / `GND` / **`GPIO1`** | `INPUT_PULLUP` (borda `HIGH -> LOW` dispara pacote `CAR_B`) |

### 5.3 Proteções Elétricas Adotadas
* **Alimentação dos sensores em `3V3`:** O comparador LM393 do módulo HW-201 possui *pull-up* interno vinculado ao pino `VCC`. Alimentá-lo em `3V3` garante nível lógico alto de $3{,}3\text{ V}$ compatível com as entradas do ESP32-C3 (evitando sobretensão de $5\text{ V}$).
* **Limitação de corrente nos LEDs:** Resistores de $220\,\Omega$ em série limitam a corrente em $\approx 5{,}9\text{ mA}$ por pino ($I = \frac{3{,}3 - 2{,}0}{220}$), preservando a capacidade máxima de $12\text{ mA}$ das GPIOs.
* **Evitação de *Strapping Pins*:** Os pinos `GPIO2`, `GPIO8` e `GPIO9` foram deixados livres para impedir que o estado inicial dos sensores altere o modo de *boot* do ESP32-C3.

---

## 6. Contratos de Dados

### 6.1 Pacote Binário ESP-NOW (`EspNowProtocol.h` — 6 bytes)

```cpp
struct __attribute__((packed)) FinishEventPacket {
    uint8_t magic = 0xA5;   // Validação de integridade do quadro
    uint8_t lane = 0;       // 1 = CAR_A, 2 = CAR_B
    uint32_t sequence = 0;  // Contador monotônico contra duplicatas
};
```

### 6.2 Esquema JSON no Firebase Realtime Database (`/latest_race`)

```json
{
  "device_id": "esp32c3_gate_01",
  "race_event": "drag_2cars",
  "race_status": "FINISHED",
  "carA_reaction_ms": 185,
  "carA_total_ms": 4320,
  "carA_false_start": false,
  "carB_reaction_ms": 240,
  "carB_total_ms": 4512,
  "carB_false_start": false
}
```

---

## 7. Regras de Classificação no Aplicativo Android (`RaceResult.kt`)

O aplicativo segue a arquitetura **MVVM** com fluxo unidirecional de dados (`RaceRepository` $\rightarrow$ `RaceViewModel` $\rightarrow$ `MainActivity`). O método `RaceResult.getStandings()` aplica três regras determinísticas:

1. **Dupla Queima de Largada (`carA_false_start && carB_false_start`):** Ambos os veículos cometeram infração, mas desclassifica-se (`DSQ (Queimou 1º)`) aquele com o menor tempo de reação negativo (quem queimou primeiro).
2. **Queima Simples (`carA_false_start || carB_false_start`):** O infrator recebe status `DSQ (Queimou)` e o adversário vence com seu tempo total formatado em `Locale.US` (`%.3f s`).
3. **Largada Limpa:** Ordena pelo menor `total_ms`. O líder exibe o tempo absoluto (`X.XXX s`) e o segundo colocado exibe a diferença competitiva (`+X.XXX s` ou `EMPATE (+0.000 s)`).