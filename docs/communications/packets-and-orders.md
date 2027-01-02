# Packets and Orders

This document describes the zero-copy `Packet` and `Order` model in `ST-LIB` for UDP telemetry and TCP command handling.

---

## 1. Overview

`Packet` and `Order` are lightweight, non-polymorphic classes

- **`Packet`** (`Inc/HALAL/Models/Packets/Packet.hpp`): binds a 16-bit ID to a contiguous, packed C++ struct in memory for zero-copy
- **`Order`** (`Inc/HALAL/Models/Packets/Order.hpp`): wraps a `Packet` via composition and adds a `void (*callback)(void)` and `remote_ip` tracking for TCP commands.
- **`OrderProtocol`** (`Inc/HALAL/Models/Packets/OrderProtocol.hpp`): abstract TCP socket interface implemented by `Socket` and `ServerSocket`.

### Wire Frame Format

Both UDP (`DatagramSocket`) and TCP (`Socket` / `ServerSocket`) prepend the 2-byte packet/order ID before the raw payload bytes:

```text
+------------------+------------------------------+
|  id (uint16_t)   |   payload (data_size bytes)  |
|     2 bytes      |       0 .. N bytes           |
+------------------+------------------------------+
```

- `Packet::build()` / `Order::build()` returns a direct pointer to the payload buffer (zero-copy; ID is prepended by the socket layer).
- `Packet::get_size()` / `Order::get_size()` returns the **payload size only** (excluding the 2-byte ID).
- On receive, `Packet::parse()` copies `data_size` bytes starting at offset `+2` (`sizeof(uint16_t)`).

---

## 2. Required User / ADJ-Generated Definitions

The static lookup arrays are declared `extern` in `ST-LIB` so that board/ADJ code generation controls their exact capacities without recompiling `ST-LIB`:

```cpp
#include "ST-LIB.hpp"

const uint16_t MaxTypesPackets = 2;
Packet* Packet::PacketPtrWarehouse[MaxTypesPackets] = {};

const uint16_t MaxNumOrders = 4; // Include +2 slots if using StateOrder
Order* Order::OrderPtrWarehouse[MaxNumOrders] = {};

const uint16_t MaxNumSockets = 2;
OrderProtocol* OrderProtocol::sockets[MaxNumSockets] = {};
```

- `PacketPtrWarehouse` stores **only** `Packet` instances registered via `Packet::init(...)`.
- `OrderPtrWarehouse` stores **only** `Order` instances registered via `Order::init(...)`.
- `Packet` and `Order` use separate registries, so a UDP `Packet` and a TCP `Order` will not collide or consume each other's slots.

---

## 3. Using `Packet` (UDP Telemetry)

### 3.1 Declare Packed Data and Empty `Packet`

Structs bound to `Packet` **must be packed** (`__attribute__((packed))`) and **trivially copyable** (no `std::string`, `std::vector`, or raw pointers — enforced at compile time via `static_assert`):

```cpp
struct __attribute__((packed)) TelemetryData {
    float temperature;
    uint32_t rpm;
};

TelemetryData telemetry{};
Packet telemetry_packet{}; // No constructor side effects
```

### 3.2 Initialize and Send

Call `init(...)` explicitly during startup (e.g., in `main()` or `Comms::init()`):

```cpp
// Template overload deduces sizeof(TelemetryData) automatically:
bool ok = telemetry_packet.init(100, &telemetry);

// Raw buffer / empty payload overload:
// telemetry_packet.init(100, raw_ptr, raw_size);

// Send over UDP:
udp_socket.send_packet(telemetry_packet);
```

- Calling `init(...)` returns `false` if `PacketPtrWarehouse` is full (`count >= MaxTypesPackets`) or if `data == nullptr && data_size > 0`.
- Re-calling `init(...)` on an already-registered `Packet` updates its `id`/`data`/`data_size` in place without consuming another slot.

### 3.3 Receiving UDP Packets

`DatagramSocket::receive_callback` calls `Packet::parse_data(raw_data, raw_size)` automatically:

1. Reads the 2-byte `id` safely via `memcpy` (`Packet::get_id(raw_data)`).
2. Looks up the matching `Packet*` in `PacketPtrWarehouse`.
3. Verifies `raw_size >= sizeof(uint16_t) + packet->get_size()` before unpacking payload bytes into `data`.

---

## 4. Using `Order` (TCP Commands)

### 4.1 Declare and Initialize

```cpp
struct __attribute__((packed)) SpeedCommand {
    uint16_t target_rpm;
};

SpeedCommand speed_cmd{};
Order speed_order{};
Order stop_order{};

void on_speed_command() {
    // speed_cmd.target_rpm is already updated
    const char* sender = Order::get_ip();
    (void)sender;
}

void on_stop() {
    // Handle zero-payload command
}

void init_orders() {
    speed_order.init(200, on_speed_command, &speed_cmd); // With callback + struct
    stop_order.init(201, on_stop);                       // Zero-payload order (ID + callback only)
    // speed_order.init(200, &speed_cmd);                // Without callback (can set later via set_callback)
}
```

### 4.2 Sending and Receiving Orders

- **Send:** `tcp_socket.send_order(speed_order);` (works for both `Socket` and `ServerSocket`).
- **Receive:** `TcpOrderStreamParser::process` reassembles incoming TCP bytes, checks `sizeof(uint16_t) + order->get_size()`, records the sender IP (`Order::store_ip_order(...)`), unpacks the payload, and invokes `order->process()`.

---

## 5. `StateOrder` and `ForwardOrder`

### `StateOrder` (`Inc/ST-LIB_LOW/StateMachine/StateOrder.hpp`)

Used by `StateMachine` to notify the Control Station which order IDs become active (`ADD_STATE_ORDERS = 5`) or inactive (`REMOVE_STATE_ORDERS = 6`) on state transitions:

- Wire payload: `[count (uint16_t)][id_0 (uint16_t)]...[id_{count-1} (uint16_t)]` (up to `StateOrder::MAX_STATE_ORDERS = 64` IDs in a static buffer).
- Call `StateOrder::set_socket(tcp_socket);` before starting state transitions.
- Reserve **+2** entries in `MaxNumOrders` when `StateOrder` is used.

### `ForwardOrder` (`Inc/HALAL/Models/Packets/ForwardOrder.hpp`)

Wraps an `Order` and a target `Socket*` so a board can forward a received order frame to another peer:

```cpp
ForwardOrder fwd{};

void on_forward() {
    fwd.forward();
}

// During init:
fwd.init(300, peer_socket, on_forward, &forwarded_struct);
```

`fwd.forward()` delegates to `forwarding_socket->send_order(order)`, ensuring each forwarded frame uses a dedicated lwIP `pbuf` and respects connection and TX queue limits.

