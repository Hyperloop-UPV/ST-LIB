#pragma once

#include "hal_wrapper.h"

#include <cstddef>
#include <cstdint>
#include <span>

namespace ST_LIB::MockedHAL {

enum class UARTOperation : uint8_t {
    Init = 0,
    DeInit,
    Abort,
    AbortTransmit,
    AbortReceive,
    Transmit,
    Receive,
    TransmitDMA,
    ReceiveDMA,
    ReceiveToIdle,
    ReceiveToIdleDMA,
    IRQHandler,
    DMAAbortIT,
};

void uart_reset();

void uart_set_status(HAL_StatusTypeDef status);
void uart_set_init_status(HAL_StatusTypeDef status);
void uart_set_rx_pattern(std::span<const uint8_t> pattern);
void uart_set_idle_rx_len(uint16_t len);

std::size_t uart_get_call_count(UARTOperation op);
std::size_t uart_get_last_size_elements();
const uint8_t* uart_get_last_tx_data();
std::size_t uart_get_last_tx_size_bytes();
UART_HandleTypeDef* uart_get_last_handle();
HAL_UART_StateTypeDef uart_get_last_gstate_at_init();

} // namespace ST_LIB::MockedHAL
