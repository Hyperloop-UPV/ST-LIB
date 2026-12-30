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

Protections are compile-time board requests. A protection request:

- has a stable name encoded in the type
- reads from one sample source object or sample variable
- owns a fixed set of rules declared before runtime
- is passed to `Board<...>` with the rest of the board request objects

Rules are created through the factories in `Protections::Rules` and passed to
`Protections::protection<id, source>(...)`.

Available rule factories (each has a fault version, a `*_warning` version, and an optional `window_seconds` argument for time accumulation):

- `Rules::below(...)` / `Rules::below_warning(...)`
- `Rules::above(...)` / `Rules::above_warning(...)`
- `Rules::range(...)` / `Rules::range_warning(...)`
- `Rules::equals(...)` / `Rules::equals_warning(...)`
- `Rules::not_equals(...)` / `Rules::not_equals_warning(...)`

Rule factories return `std::expected`; `Protections::protection(...)` unwraps them while building
the compile-time declaration. Invalid declarations fail during build or constant evaluation instead
of creating a partial runtime registry.

Current rule signatures are:

```cpp
Rules::below(threshold)
Rules::below(threshold, window_seconds)
Rules::below_warning(threshold)
Rules::below_warning(threshold, window_seconds)

Rules::above(threshold)
Rules::above(threshold, window_seconds)
Rules::above_warning(threshold)
Rules::above_warning(threshold, window_seconds)

Rules::range(low, high)
Rules::range(low, high, window_seconds)
Rules::range_warning(low, high)
Rules::range_warning(low, high, window_seconds)

Rules::equals(value)
Rules::equals(value, window_seconds)
Rules::equals_warning(value)
Rules::equals_warning(value, window_seconds)

Rules::not_equals(value)
Rules::not_equals(value, window_seconds)
Rules::not_equals_warning(value)
Rules::not_equals_warning(value, window_seconds)
```

Timed rule overloads (`window_seconds > 0.0f`) have these semantics:

- they evaluate the rule's own condition (`BELOW`, `ABOVE`, `RANGE`, `EQUALS`, `NOT_EQUALS`)
- they measure continuous active time, not an integral over samples
- they reset the accumulated active time when the triggering condition clears
- they use `Scheduler::get_global_tick()`, so they do not depend on the `while (1)` iteration rate

### 1.3 Protection Lifecycle

Declare protections at namespace scope and pass them to `Board`.

The intended lifecycle is:

1. compile-time declaration
2. `Board::init()`
3. evaluation and flushing in the runtime loop

There is no runtime registration phase and no mutable protection registry. `Board` derives a
board-specific `ProtectionEngine` type from the protection requests it receives, initializes it from
`Board::init()`, and then starts the global fault runtime.

### 1.4 Typical Protection Example

```cpp
#include "ST-LIB.hpp"

using namespace ST_LIB;

constexpr auto led = DigitalOutputDomain::DigitalOutput(PF13);

constexpr uint16_t bus_voltage_id = 1001;
inline constexpr auto bus_voltage_protection = Protections::protection<bus_voltage_id, bus_voltage>(
    Protections::Rules::below(350.0f),
    Protections::Rules::below_warning(370.0f),
    Protections::Rules::above(420.0f, 0.5f)
);

using MainBoard = Board<DefaultFaultPolicy, bus_voltage_protection, led>;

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
