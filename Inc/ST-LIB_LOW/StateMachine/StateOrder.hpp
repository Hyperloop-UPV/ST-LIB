#pragma once
#include <cstdint>
#include <cstring>
#include <span>
#include "HALAL/Models/Packets/Order.hpp"
#include "HALAL/Models/Packets/OrderProtocol.hpp"
#include "ErrorHandler/ErrorHandler.hpp"

class StateOrder {
public:
    enum StateOrdersID : uint16_t { ADD_STATE_ORDERS = 5, REMOVE_STATE_ORDERS = 6 };
    static constexpr size_t MAX_STATE_ORDERS = 64;

    static OrderProtocol* informer_socket;
    static uint16_t state_orders_ids_size;
    static std::span<uint16_t> state_orders_ids;
    static uint8_t payload_buffer[sizeof(uint16_t) + MAX_STATE_ORDERS * sizeof(uint16_t)];
    static Order remove_state_orders_order;
    static Order add_state_orders_order;

    static void set_socket(OrderProtocol& socket) { informer_socket = &socket; }

    static void add_state_orders(std::span<uint16_t> new_ids) {
        send_state_orders(add_state_orders_order, StateOrdersID::ADD_STATE_ORDERS, new_ids);
    }

    static void remove_state_orders(std::span<uint16_t> old_ids) {
        send_state_orders(remove_state_orders_order, StateOrdersID::REMOVE_STATE_ORDERS, old_ids);
    }

private:
    static void send_state_orders(Order& order, StateOrdersID order_id, std::span<uint16_t> ids) {
        if (informer_socket == nullptr) {
            PANIC("Informer Socket has not been set");
            return;
        }
        if (ids.size() > MAX_STATE_ORDERS) {
            PANIC("Too many state orders to fit in StateOrder payload buffer");
            return;
        }
        state_orders_ids = ids;
        state_orders_ids_size = static_cast<uint16_t>(ids.size());

        memcpy(payload_buffer, &state_orders_ids_size, sizeof(state_orders_ids_size));
        const size_t ids_bytes = ids.size_bytes();
        if (ids_bytes > 0) {
            memcpy(payload_buffer + sizeof(state_orders_ids_size), ids.data(), ids_bytes);
        }

        order.init(
            order_id,
            nullptr,
            payload_buffer,
            sizeof(state_orders_ids_size) + ids_bytes
        );
        informer_socket->send_order(order);
    }
};
