#include "HALAL/Models/Packets/OrderProtocol.hpp"

std::array<OrderProtocol*, OrderProtocol::MAX_SOCKETS> OrderProtocol::sockets = {};
size_t OrderProtocol::socket_count = 0;
