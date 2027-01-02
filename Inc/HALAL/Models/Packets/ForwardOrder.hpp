#pragma once
/*
 * ForwardOrder.hpp
 *
 * Receives an Order and forwards its full frame ([id][payload]) to another TCP Socket.
 */

#include "HALAL/Models/Packets/Order.hpp"
#include "HALAL/Services/Communication/Ethernet/LWIP/TCP/Socket.hpp"

#ifdef HAL_ETH_MODULE_ENABLED

class ForwardOrder {
public:
    Order order{};
    Socket* forwarding_socket = nullptr;

    bool init(
        uint16_t id,
        Socket& forwarder,
        void (*callback)(void) = nullptr,
        void* data = nullptr,
        size_t data_size = 0
    ) {
        forwarding_socket = &forwarder;
        return order.init(id, callback, data, data_size);
    }

    template <typename T>
    bool init(uint16_t id, Socket& forwarder, void (*callback)(void), T* data_struct) {
        forwarding_socket = &forwarder;
        return order.init(id, callback, data_struct);
    }

    bool forward() {
        if (forwarding_socket == nullptr) {
            return false;
        }
        return forwarding_socket->send_order(order);
    }
};

#endif
