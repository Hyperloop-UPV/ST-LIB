#pragma once
#include "HALAL/Models/Packets/Packet.hpp"
#include "HALAL/Services/Communication/Ethernet/LWIP/Ethernet.hpp"
#include "HALAL/Services/Communication/Ethernet/LWIP/EthernetNode.hpp"

#ifdef HAL_ETH_MODULE_ENABLED
#define PBUF_POOL_MEMORY_DESC_POSITION 8

class DatagramSocket {
public:
    struct udp_pcb* udp_control_block = nullptr;

    IPV4 local_ip;
    uint32_t local_port;
    IPV4 remote_ip;
    uint32_t remote_port;
    bool is_disconnected = true;
    DatagramSocket();
    DatagramSocket(DatagramSocket&& other);
    DatagramSocket(IPV4 local_ip, uint32_t local_port, IPV4 remote_ip, uint32_t remote_port);
    DatagramSocket(EthernetNode local_node, EthernetNode remote_node);
    ~DatagramSocket();

    void operator=(DatagramSocket&&);

    void reconnect();

    static void receive_callback(
        void* args,
        struct udp_pcb* udp_control_block,
        struct pbuf* packet_buffer,
        const ip_addr_t* remote_address,
        u16_t port
    );
    bool send_packet(Packet& packet) {
        if (is_disconnected || udp_control_block == nullptr) {
            return false;
        }
        const uint16_t packet_id = packet.get_id();
        const size_t payload_size = packet.get_size();
        const size_t frame_size = sizeof(packet_id) + payload_size;
        if (frame_size > UINT16_MAX) {
            return false;
        }
        uint8_t* packet_buffer = packet.build();
        if (payload_size > 0 && packet_buffer == nullptr) {
            return false;
        }

        struct pbuf* tx_buffer = pbuf_alloc(PBUF_TRANSPORT, frame_size, PBUF_RAM);
        if (tx_buffer == nullptr) {
            return false;
        }
        if (pbuf_take(tx_buffer, &packet_id, sizeof(packet_id)) != ERR_OK) {
            pbuf_free(tx_buffer);
            return false;
        }
        if (payload_size > 0 &&
            pbuf_take_at(tx_buffer, packet_buffer, payload_size, sizeof(packet_id)) != ERR_OK) {
            pbuf_free(tx_buffer);
            return false;
        }
        err_t send_error = udp_send(udp_control_block, tx_buffer);
        pbuf_free(tx_buffer);

        return send_error == ERR_OK;
    }

    void close();
};

#endif
