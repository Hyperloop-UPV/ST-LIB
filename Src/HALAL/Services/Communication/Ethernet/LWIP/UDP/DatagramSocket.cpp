/*
 * DatagramSocket.cpp
 *
 *  Created on: 2 nov. 2022
 *      Author: stefa
 */

#include "HALAL/Services/Communication/Ethernet/LWIP/UDP/DatagramSocket.hpp"
#include "ErrorHandler/ErrorHandler.hpp"

#ifdef HAL_ETH_MODULE_ENABLED

DatagramSocket::DatagramSocket() = default;

DatagramSocket::DatagramSocket(DatagramSocket&& other)
    : udp_control_block(other.udp_control_block), local_ip(move(other.local_ip)),
      local_port(other.local_port), remote_ip(move(other.remote_ip)),
      remote_port(other.remote_port), is_disconnected(other.is_disconnected) {
    other.udp_control_block = nullptr;
    other.is_disconnected = true;
}

DatagramSocket::DatagramSocket(
    IPV4 local_ip,
    uint32_t local_port,
    IPV4 remote_ip,
    uint32_t remote_port
)
    : local_ip(local_ip), local_port(local_port), remote_ip(remote_ip), remote_port(remote_port) {
    if (not Ethernet::is_running) {
        PANIC("Cannot declare UDP socket before Ethernet::start()");
        return;
    }
    udp_control_block = udp_new();
    if (udp_control_block == nullptr) {
        PANIC("Cannot allocate UDP control block");
        return;
    }
    err_t error = udp_bind(udp_control_block, &local_ip.address, local_port);

    if (error == ERR_OK) {
        udp_recv(udp_control_block, receive_callback, nullptr);
        udp_connect(udp_control_block, &remote_ip.address, remote_port);
        is_disconnected = false;
        Ethernet::update();
    } else {
        udp_remove(udp_control_block);
        udp_control_block = nullptr;
        is_disconnected = true;
        PANIC("Error binding UDP socket");
    }
}

DatagramSocket::DatagramSocket(EthernetNode local_node, EthernetNode remote_node)
    : DatagramSocket(local_node.ip, local_node.port, remote_node.ip, remote_node.port) {}

DatagramSocket::~DatagramSocket() {
    if (not is_disconnected)
        close();
}

void DatagramSocket::operator=(DatagramSocket&& other) {
    if (this == &other) {
        return;
    }
    close();

    udp_control_block = other.udp_control_block;
    local_ip = move(other.local_ip);
    local_port = other.local_port;
    remote_ip = move(other.remote_ip);
    remote_port = other.remote_port;
    is_disconnected = other.is_disconnected;

    other.udp_control_block = nullptr;
    other.is_disconnected = true;
}

void DatagramSocket::reconnect() {
    if (not Ethernet::is_running) {
        is_disconnected = true;
        return;
    }

    if (udp_control_block != nullptr) {
        udp_disconnect(udp_control_block);
        udp_remove(udp_control_block);
        udp_control_block = nullptr;
    }

    udp_control_block = udp_new();
    if (udp_control_block == nullptr) {
        is_disconnected = true;
        return;
    }

    is_disconnected = true;
    err_t error = udp_bind(udp_control_block, &local_ip.address, local_port);

    if (error == ERR_OK) {
        udp_recv(udp_control_block, receive_callback, nullptr);
        udp_connect(udp_control_block, &remote_ip.address, remote_port);
        is_disconnected = false;
        Ethernet::update();
    } else {
        udp_remove(udp_control_block);
        udp_control_block = nullptr;
        is_disconnected = true;
        PANIC("Error binding UDP socket");
    }
}

void DatagramSocket::close() {
    if (udp_control_block != nullptr) {
        udp_disconnect(udp_control_block);
        udp_remove(udp_control_block);
        udp_control_block = nullptr;
    }
    is_disconnected = true;
}

void DatagramSocket::receive_callback(
    void* args,
    struct udp_pcb* udp_control_block,
    struct pbuf* packet_buffer,
    const ip_addr_t* remote_address,
    u16_t port
) {
    (void)args;
    (void)udp_control_block;
    (void)remote_address;
    (void)port;

    if (packet_buffer == nullptr) {
        return;
    }

    if (packet_buffer->tot_len >= sizeof(uint16_t)) {
        if (packet_buffer->len == packet_buffer->tot_len && packet_buffer->payload != nullptr) {
            Packet::parse_data(
                static_cast<uint8_t*>(packet_buffer->payload),
                packet_buffer->tot_len
            );
        } else {
            vector<uint8_t> data(packet_buffer->tot_len);
            if (pbuf_copy_partial(packet_buffer, data.data(), packet_buffer->tot_len, 0) ==
                static_cast<u16_t>(packet_buffer->tot_len)) {
                Packet::parse_data(data.data(), packet_buffer->tot_len);
            }
        }
    }

    pbuf_free(packet_buffer);
}

#endif
