#include "HALAL/Models/UART/UART2.hpp"

extern "C" {

/**
 * =========================================
 *               IRQ Handlers
 * =========================================
 */

void USART1_IRQHandler(void) {
    auto inst = ST_LIB::UARTDomain::uart_instances[0];
    if (inst == nullptr) [[unlikely]] {
        PANIC("USART1 IRQ Handler called but instance is null");
        return;
    }
    HAL_UART_IRQHandler(&inst->huart);
}

void USART2_IRQHandler(void) {
    auto inst = ST_LIB::UARTDomain::uart_instances[1];
    if (inst == nullptr) [[unlikely]] {
        PANIC("USART2 IRQ Handler called but instance is null");
        return;
    }
    HAL_UART_IRQHandler(&inst->huart);
}

void USART3_IRQHandler(void) {
    auto inst = ST_LIB::UARTDomain::uart_instances[2];
    if (inst == nullptr) [[unlikely]] {
        PANIC("USART3 IRQ Handler called but instance is null");
        return;
    }
    HAL_UART_IRQHandler(&inst->huart);
}

void UART4_IRQHandler(void) {
    auto inst = ST_LIB::UARTDomain::uart_instances[3];
    if (inst == nullptr) [[unlikely]] {
        PANIC("UART4 IRQ Handler called but instance is null");
        return;
    }
    HAL_UART_IRQHandler(&inst->huart);
}

void UART5_IRQHandler(void) {
    auto inst = ST_LIB::UARTDomain::uart_instances[4];
    if (inst == nullptr) [[unlikely]] {
        PANIC("UART5 IRQ Handler called but instance is null");
        return;
    }
    HAL_UART_IRQHandler(&inst->huart);
}

void USART6_IRQHandler(void) {
    auto inst = ST_LIB::UARTDomain::uart_instances[5];
    if (inst == nullptr) [[unlikely]] {
        PANIC("USART6 IRQ Handler called but instance is null");
        return;
    }
    HAL_UART_IRQHandler(&inst->huart);
}

void UART7_IRQHandler(void) {
    auto inst = ST_LIB::UARTDomain::uart_instances[6];
    if (inst == nullptr) [[unlikely]] {
        PANIC("UART7 IRQ Handler called but instance is null");
        return;
    }
    HAL_UART_IRQHandler(&inst->huart);
}

void UART8_IRQHandler(void) {
    auto inst = ST_LIB::UARTDomain::uart_instances[7];
    if (inst == nullptr) [[unlikely]] {
        PANIC("UART8 IRQ Handler called but instance is null");
        return;
    }
    HAL_UART_IRQHandler(&inst->huart);
}

void UART9_IRQHandler(void) {
    auto inst = ST_LIB::UARTDomain::uart_instances[8];
    if (inst == nullptr) [[unlikely]] {
        PANIC("UART9 IRQ Handler called but instance is null");
        return;
    }
    HAL_UART_IRQHandler(&inst->huart);
}

void USART10_IRQHandler(void) {
    auto inst = ST_LIB::UARTDomain::uart_instances[9];
    if (inst == nullptr) [[unlikely]] {
        PANIC("USART10 IRQ Handler called but instance is null");
        return;
    }
    HAL_UART_IRQHandler(&inst->huart);
}

/**
 * =========================================
 *               HAL Callbacks
 * =========================================
 */

void HAL_UART_TxCpltCallback(UART_HandleTypeDef* huart) {
    auto& uart_instances = ST_LIB::UARTDomain::uart_instances;

    for (auto* inst : uart_instances) {
        if (inst != nullptr && &inst->huart == huart) {
            if (inst->tx_operation_flag != nullptr) {
                *(inst->tx_operation_flag) = true;
                inst->tx_operation_flag = nullptr;
            }
            return;
        }
    }

    PANIC("UART Tx Callback called but instance is null");
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef* huart) {
    auto& uart_instances = ST_LIB::UARTDomain::uart_instances;

    for (auto* inst : uart_instances) {
        if (inst != nullptr && &inst->huart == huart) {
            if (inst->circular_rx.is_active) {
                inst->circular_rx.write_cycles = inst->circular_rx.write_cycles + 1;
            }
            if (inst->rx_operation_flag != nullptr) {
                *(inst->rx_operation_flag) = true;
                inst->rx_operation_flag = nullptr;
            }
            return;
        }
    }

    PANIC("UART Rx Callback called but instance is null");
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef* huart, uint16_t Size) {
    // We ignore half transfer event.
    if (HAL_UARTEx_GetRxEventType(huart) == HAL_UART_RXEVENT_HT) {
        return;
    }

    auto& uart_instances = ST_LIB::UARTDomain::uart_instances;

    for (auto* inst : uart_instances) {
        if (inst != nullptr && &inst->huart == huart) {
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

            // Clean DMA for next operation.
            HAL_UART_AbortReceive(huart);

            if (cb != nullptr) {
                cb(bytes);
            }
            return;
        }
    }

    PANIC("UART RxEvent Callback called but instance is null");
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef* huart) {
    auto& uart_instances = ST_LIB::UARTDomain::uart_instances;

    uint32_t error_code = huart->ErrorCode;
    ST_LIB::UARTDomain::Instance* inst = nullptr;
    uint32_t inst_idx = 0;

    for (std::size_t i = 0; i < ST_LIB::UARTDomain::max_instances; ++i) {
        if (uart_instances[i] != nullptr && &uart_instances[i]->huart == huart) {
            inst = uart_instances[i];
            inst_idx = static_cast<uint32_t>(i);
            break;
        }
    }

    if (inst == nullptr) {
        PANIC("UART Error Callback called but instance is null");
        return;
    }

    if (!inst->recover(error_code)) {
        PANIC(
            "UART instance %lu failed with error 0x%08lX (recovery failed, total errors: %lu)",
            inst_idx,
            error_code,
            inst->errors.total
        );
    }
}

} // extern "C"
