#pragma once

#include "HALAL/Services/Communication/Ethernet/LWIP/TCP/Socket.hpp"
#include "HALAL/Models/Packets/Order.hpp"

class ForwardOrder {
public:
    Order order;
    Socket& forwarding_socket;
    struct pbuf* packet = nullptr;
    ForwardOrder(uint16_t id, Socket& forwarder, void* data = nullptr, size_t data_size = 0)
        : order(id, nullptr, data, data_size), forwarding_socket(forwarder) {}

    template <typename T>
    ForwardOrder(uint16_t id, Socket& forwarder, T* data_struct)
        : order(id, nullptr, static_cast<void*>(data_struct), sizeof(T)),
          forwarding_socket(forwarder) {}

    void process() {}

    void parse(OrderProtocol* socket, uint8_t* data) {
        (void)socket;
        if (packet == nullptr) {
            packet = pbuf_alloc(PBUF_TRANSPORT, order.get_size(), PBUF_RAM);
            if (packet == nullptr) {
                return;
            }
        }
        pbuf_ref(packet); // Keep buffer alive
        pbuf_take(packet, data, order.get_size());
        forwarding_socket.tx_packet_buffer.push(packet);
        forwarding_socket.send();
    }
};
