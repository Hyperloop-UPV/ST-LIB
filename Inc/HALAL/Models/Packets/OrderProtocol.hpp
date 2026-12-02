#pragma once
#include "HALAL/Models/Packets/Packet.hpp"
#include <array>
#include <cstddef>
class Order;

class OrderProtocol {
public:
    static constexpr size_t MAX_SOCKETS = 16;

    virtual ~OrderProtocol() = default;
    virtual bool send_order(Order& order) = 0;
    // Fixed-size static registry to avoid heap allocations
    static std::array<OrderProtocol*, MAX_SOCKETS> sockets;
    static size_t socket_count;

    static void add_socket(OrderProtocol* socket) {
        for (size_t i = 0; i < socket_count; ++i) {
            if (sockets[i] == socket) {
                return;
            }
        }
        if (socket_count < MAX_SOCKETS) {
            sockets[socket_count++] = socket;
        }
    }

    static void remove_socket(OrderProtocol* socket) {
        for (size_t i = 0; i < socket_count; ++i) {
            if (sockets[i] == socket) {
                for (size_t j = i + 1; j < socket_count; ++j) {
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
