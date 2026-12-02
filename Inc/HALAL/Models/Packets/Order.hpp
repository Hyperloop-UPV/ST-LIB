#pragma once
/*
 * Order.hpp
 *
 *  Recreated on: 24 nov. 2026
 *      Author: aleks
 */

#include <cstdint>
#include <cstddef>
#include "HALAL/Models/Packets/Packet.hpp"

class OrderProtocol; // Forward declaration for network socket interface

extern const uint16_t MaxNumOrders; // Defined in user code

class Order : public Packet {
public:
    void (*callback)(void) = nullptr;
    inline static const char* remote_ip = nullptr;

    // Defined in user code
    static Order* OrderPtrWarehouse[];
    inline static uint16_t count = 0;

    Order(
        uint16_t id = {},
        void (*callback)(void) = nullptr,
        void* data = nullptr,
        size_t data_size = {}
    )
        : Packet(id, data, data_size), callback(callback) {
        if (count < MaxNumOrders) {
            OrderPtrWarehouse[count++] = this;
        }
    }

    // Overload without callback
    Order(uint16_t id, void* data, size_t data_size = {}) : Packet(id, data, data_size) {
        if (count < MaxNumOrders) {
            OrderPtrWarehouse[count++] = this;
        }
    }

    template <typename T>
    Order(uint16_t id, void (*callback)(void), T* data_struct)
        : Order(id, callback, static_cast<void*>(data_struct), sizeof(T)) {}

    template <typename T>
    Order(uint16_t id, T* data_struct) : Order(id, static_cast<void*>(data_struct), sizeof(T)) {}

    void set_callback(void (*callback)(void)) { this->callback = callback; }

    void process() {
        if (callback != nullptr) {
            callback();
        }
    }

    void parse(OrderProtocol* socket, uint8_t* data) {
        Packet::parse(data); // Delegate payload unpacking to Packet
    }

    void reset_for_receive() {}

    // Static methods
    static void store_ip_order(const char* ip) { remote_ip = ip; }
    static Order* get_order(uint16_t id) {
        for (uint16_t i = 0; i < count; ++i) {
            if (OrderPtrWarehouse[i]->id == id) {
                return OrderPtrWarehouse[i];
            }
        }
        return nullptr;
    }

    static void process_by_id(uint16_t id) {
        Order* order = get_order(id);
        if (order != nullptr) {
            order->process();
        }
    }

    static void process_data(OrderProtocol* socket, uint8_t* data);
};
