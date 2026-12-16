#include "HALAL/Models/UART/UART2.hpp"

extern "C" {

void USART1_IRQHandler(void) { ST_LIB::UARTDomain::dispatch_irq(0, "USART1"); }
void USART2_IRQHandler(void) { ST_LIB::UARTDomain::dispatch_irq(1, "USART2"); }
void USART3_IRQHandler(void) { ST_LIB::UARTDomain::dispatch_irq(2, "USART3"); }
void UART4_IRQHandler(void) { ST_LIB::UARTDomain::dispatch_irq(3, "UART4"); }
void UART5_IRQHandler(void) { ST_LIB::UARTDomain::dispatch_irq(4, "UART5"); }
void USART6_IRQHandler(void) { ST_LIB::UARTDomain::dispatch_irq(5, "USART6"); }
void UART7_IRQHandler(void) { ST_LIB::UARTDomain::dispatch_irq(6, "UART7"); }
void UART8_IRQHandler(void) { ST_LIB::UARTDomain::dispatch_irq(7, "UART8"); }
void UART9_IRQHandler(void) { ST_LIB::UARTDomain::dispatch_irq(8, "UART9"); }
void USART10_IRQHandler(void) { ST_LIB::UARTDomain::dispatch_irq(9, "USART10"); }

void HAL_UART_TxCpltCallback(UART_HandleTypeDef* huart) {
    auto* inst = ST_LIB::UARTDomain::find_instance(huart);
    if (inst == nullptr) [[unlikely]] {
        PANIC("UART Tx Callback called but instance is null");
        return;
    }
    if (inst->tx_operation_flag != nullptr) {
        *(inst->tx_operation_flag) = true;
        inst->tx_operation_flag = nullptr;
    }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef* huart) {
    auto* inst = ST_LIB::UARTDomain::find_instance(huart);
    if (inst == nullptr) [[unlikely]] {
        PANIC("UART Rx Callback called but instance is null");
        return;
    }
    if (inst->circular_rx.is_active) {
        inst->circular_rx.write_cycles = inst->circular_rx.write_cycles + 1U;
    }
    if (inst->rx_operation_flag != nullptr) {
        *(inst->rx_operation_flag) = true;
        inst->rx_operation_flag = nullptr;
    }
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef* huart, uint16_t Size) {
    if (HAL_UARTEx_GetRxEventType(huart) == HAL_UART_RXEVENT_HT || Size == 0U) {
        return;
    }

    auto* inst = ST_LIB::UARTDomain::find_instance(huart);
    if (inst == nullptr) [[unlikely]] {
        PANIC("UART RxEvent Callback called but instance is null");
        return;
    }

    const std::size_t bytes = static_cast<std::size_t>(Size) * inst->frame_bytes;
    if (inst->rx_idle_size != nullptr) {
        *(inst->rx_idle_size) = bytes;
        inst->rx_idle_size = nullptr;
    }
    if (inst->rx_idle_flag != nullptr) {
        *(inst->rx_idle_flag) = true;
        inst->rx_idle_flag = nullptr;
    }

    auto cb = inst->rx_idle_callback;
    inst->rx_idle_callback = nullptr;

    if (cb != nullptr) {
        cb(bytes);
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef* huart) {
    auto* inst = ST_LIB::UARTDomain::find_instance(huart);
    if (inst == nullptr) [[unlikely]] {
        PANIC("UART Error Callback called but instance is null");
        return;
    }

    inst->handle_error_isr(huart->ErrorCode);
}

} // extern "C"
