#include "StateMachine/StateOrder.hpp"

OrderProtocol* StateOrder::informer_socket = nullptr;
uint16_t StateOrder::state_orders_ids_size = 0;
std::span<uint16_t> StateOrder::state_orders_ids;
uint8_t StateOrder::payload_buffer[sizeof(uint16_t) + StateOrder::MAX_STATE_ORDERS * sizeof(uint16_t)] = {};
Order StateOrder::add_state_orders_order{};
Order StateOrder::remove_state_orders_order{};
