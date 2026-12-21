# Protections, Faults, and Diagnostics

This document describes how protections, faults, and TCP diagnostic messages work in `ST-LIB` (ADJv3 model).

Reference test project with working examples and macros:
[`ADJv3-Protections-template-project/Core/Src/main.cpp`](https://github.com/Hyperloop-UPV/ADJv3-Protections-template-project/blob/main/Core/Src/main.cpp)

---

## 1. How to Use

### 1.1 Runtime Flow

```mermaid
flowchart TD
    A["Declare protections with ProtectionPacket::create_protection(...) or macros"] --> B["Declare Board(FaultPolicyT, eth_def, protections...)"]
    B --> C["Board::init()"]
    C --> D["while (1)"]
    D --> E["FaultController::check_transitions()"]
    D --> F["Board::evaluate_protections()"]
    D --> G["Diagnostics::Hub::flush()"]
    G --> H["ProtectionPacket::make() + tcp_client_send()"]
    H --> I["PacketTransport::send() over TCP"]
```

The application integration contract is:

```cpp
Board<FaultPolicyT, dev0, dev1, ...>
```

Where:

- `FaultPolicyT` is always the first template argument:
  - `DefaultFaultPolicy` — no nested machine, no custom fault callback
  - `FaultPolicyNoMachine<on_fault_enter>` — custom `FAULT` entry callback, no nested machine
  - `FaultPolicy<app_machine, on_fault_enter>` — nested operational state machine + `FAULT` entry callback
- `dev0, dev1, ...` are compile-time board declarations (hardware requests such as `eth_def`, LEDs, and protection requests).

---

### 1.2 Declaring Protections

The primary API for declaring protections is `ST_LIB::ProtectionPacket::create_protection`:

```cpp
ST_LIB::ProtectionPacket::create_protection<protection_id, measurement>(
    Protections::RuleKind kind,
    bool doFault,
    uint64_t cooldown_micros,
    T firstCriticalValue,
    T secondCriticalValue = {}
)
```

Parameters:

- `protection_id`: 16-bit ID packed as `(position << 13) | (measurement_id & 0x1FFF)`:
  - bits `[12:0]` = `measurement_id`
  - bits `[15:13]` = `position` (slot/type)
- `measurement`: global/static variable being monitored
- `kind`: `BELOW`, `ABOVE`, `RANGE`, `EQUALS`, or `NOT_EQUALS`
- `doFault`: `true` triggers global `FAULT`, `false` emits a `WARNING`
- `cooldown_micros`:
  - `0` -> instant rule (`Rules::below`, `Rules::above`, `Rules::range`, `Rules::equals`, `Rules::not_equals`, or `*_warning` when `doFault == false`)
  - `> 0` -> time accumulation rule (`Rules::time_accumulation`, triggers only if the condition holds continuously for `cooldown_micros` microseconds)
- `firstCriticalValue` (and `secondCriticalValue` for `RANGE`): threshold value(s)

---

### 1.3 Helper Macros (from `ADJv3-Protections-template-project`)

In [`ADJv3-Protections-template-project/Core/Src/main.cpp`](https://github.com/Hyperloop-UPV/ADJv3-Protections-template-project/blob/main/Core/Src/main.cpp), protections can be declared concisely using these macros:

```cpp
// For BELOW, ABOVE, EQUALS, NOT_EQUALS
#define Macro_create_protect(name_prote, ID_MEASURAMENT, VAR_TO_MEASUREMENT, \
                             TYPE_PROT, WARNING_OR_FAULT, TIME_US, UNIC_CRITICAL_VAL) \
    inline constexpr auto name_prote =                                        \
        ST_LIB::ProtectionPacket::create_protection<                          \
            (1 << 13) | (ID_MEASURAMENT),                                     \
            VAR_TO_MEASUREMENT>(                                              \
            Protections::RuleKind::TYPE_PROT,                                 \
            WARNING_OR_FAULT,                                                 \
            TIME_US,                                                          \
            UNIC_CRITICAL_VAL)

// For RANGE (two bounds: FIRST_CRITICAL_VAL and LAST_CRITICAL_VAL)
#define Macro_create_range_protect(name_prote, ID_MEASUREMENT, VAR_TO_MEASUREMENT, \
                                   WARNING_OR_FAULT, TIME_US,                       \
                                   FIRST_CRITICAL_VAL, LAST_CRITICAL_VAL)           \
    inline constexpr auto name_prote =                                              \
        ST_LIB::ProtectionPacket::create_protection<                                \
            (1 << 13) | (ID_MEASUREMENT),                                           \
            VAR_TO_MEASUREMENT>(                                                    \
            Protections::RuleKind::RANGE,                                           \
            WARNING_OR_FAULT,                                                       \
            TIME_US,                                                                \
            FIRST_CRITICAL_VAL,                                                     \
            LAST_CRITICAL_VAL)
```

---

### 1.4 Full Working Example

```cpp
#include "ST-LIB.hpp"
#include "ST-LIB_HIGH/Protections/ProtectionMessages.hpp"
#include "ST-LIB_HIGH/Protections/ProtectionTypes.hpp"
#include "ST-LIB_HIGH/Messages/Messages.hpp"

float bus_voltage = 13.0f;
float x_val = 0.0f;
bool emergency_stop = false;

Macro_create_protect(voltage_prot, 1005, bus_voltage, BELOW, true, 100000, 12.0f);
Macro_create_protect(stop_prot, 1004, emergency_stop, EQUALS, true, 0, true);
Macro_create_range_protect(x_prot, 1003, x_val, true, 1000000, 0.0f, 10.0f);

constexpr ST_LIB::DigitalOutputDomain::DigitalOutput led_def{ST_LIB::PB0};
ST_LIB::DigitalOutputDomain::Instance* led = nullptr;

void on_fault_enter() {
    if (led != nullptr) {
        led->toggle();
    }
}

using MainBoard = ST_LIB::Board<
    ST_LIB::FaultPolicyNoMachine<on_fault_enter>,
    led_def,
    voltage_prot,
    stop_prot,
    x_prot>;

int main() {
    MainBoard::init();
    led = &MainBoard::instance_of<led_def>();

    // Standalone TCP message (INFO / WARNING / FAULT / PANIC)
    ST_LIB::create_message(ST_LIB::MessageKind::INFO, "main", "Board ready");

    while (1) {
        MainBoard::evaluate_protections();
        Diagnostics::Hub::flush();
    }
}
```

---

### 1.5 Standalone Messages (`MessagePacket`)

In addition to protection packets, custom text messages can be sent over TCP via `ST_LIB::create_message`:

```cpp
ST_LIB::create_message(ST_LIB::MessageKind::INFO,    "origin", "message text");
ST_LIB::create_message(ST_LIB::MessageKind::WARNING, "origin", "message text");
ST_LIB::create_message(ST_LIB::MessageKind::FAULT,   "origin", "message text");
ST_LIB::create_message(ST_LIB::MessageKind::PANIC,   "origin", "message text");
```

Default `MessageKind` packet IDs: `FAULT = 10`, `WARNING = 11`, `INFO = 12`, `PANIC = 13`.

---

## 2. Architecture

```mermaid
flowchart LR
    P["ProtectionPacket::create_protection(...)"] --> A["ProtectionEngine"]
    A --> B["FaultController::request_fault(...)"]
    A --> C["Diagnostics::Hub"]
    D["PANIC / FAULT"] --> B
    E["WARNING / INFO"] --> C
    B --> C
    C --> H["DiagnosticSink"]
    H --> U["UART"]
    H --> T["ProtectionPacket::make() + tcp_client_send()"]
    M["MessagePacket::create_message(...)"] --> PT["PacketTransport::send()"]
    T --> PT
    S["ServerSocket (LWIP tcp_pcb)"] -.-> PT
    PT --> NET["TCP Backend"]
```

### Packet & Transport Components

- **`ProtectionPacket`** (`Inc/ST-LIB_HIGH/Protections/ProtectionMessages.hpp`):
  - `create_protection<protection_id, measurement>(...)` — builds compile-time protection requests.
  - `make(...)` — packs the 16-bit ID (`(position << 13) | (measurement_id & 0x1FFF)`) and payload size.
  - `tcp_client_send(...)` — fills the RTC timestamp (when enabled), copies the sample value, and sends via `PacketTransport::send(...)`.
- **`MessagePacket`** (`Inc/ST-LIB_HIGH/Messages/Messages.hpp`):
  - Packs ID, RTC timestamp, origin (max 48 bytes), and message (max 320 bytes), and sends via `PacketTransport::send(...)`.
- **`PacketTransport`** (`Inc/ST-LIB_HIGH/Transport/PacketTransport.hpp`):
  - Shared TCP transport bound to the active `ServerSocket` LWIP `tcp_pcb`.
