#pragma once
#include "HALAL/Models/Packets/Packet.hpp"
#include <cstdint>
class Order;

extern const uint16_t MaxNumSockets;

class OrderProtocol {
public:
    virtual ~OrderProtocol() = default;
    virtual bool send_order(Order& order) = 0;
    static OrderProtocol* sockets[];
    static uint16_t socket_count;

    static void add_socket(OrderProtocol* socket) {
        for (uint16_t i = 0; i < socket_count; ++i) {
            if (sockets[i] == socket) {
                return;
            }
        }
        if (socket_count < MaxNumSockets) {
            sockets[socket_count++] = socket;
        }
    }

    static void remove_socket(OrderProtocol* socket) {
        for (uint16_t i = 0; i < socket_count; ++i) {
            if (sockets[i] == socket) {
                for (uint16_t j = i + 1; j < socket_count; ++j) {
                    sockets[j - 1] = sockets[j];
                }
                sockets[--socket_count] = nullptr;
                return;
            }
        }
    }

    friend class ServerSocket;
    friend class Socket;
};
