#include "HALAL/Models/Packets/Packet.hpp"

void Packet::parse_data(uint8_t* raw_data, size_t raw_size) {
    if (raw_data == nullptr || raw_size < sizeof(uint16_t)) {
        return;
    }
    auto packet = Packet::get_packet(Packet::get_id(raw_data));
    if (packet != nullptr && raw_size >= sizeof(uint16_t) + packet->get_size()) {
        packet->parse(raw_data);
    }
}
