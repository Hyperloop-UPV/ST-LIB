#include "MockedDrivers/mocked_hal_uart.hpp"

#include <array>
#include <vector>

namespace {

constexpr std::size_t kUartOpCount =
    static_cast<std::size_t>(ST_LIB::MockedHAL::UARTOperation::DMAAbortIT) + 1U;

struct UARTState {
    HAL_StatusTypeDef next_status = HAL_OK;
    HAL_StatusTypeDef init_status = HAL_OK;
    std::array<std::size_t, kUartOpCount> calls{};
    std::vector<uint8_t> rx_pattern{};
    std::vector<uint8_t> last_tx{};
    std::size_t last_size_elements = 0;
    uint16_t idle_rx_len = 0;
    UART_HandleTypeDef* last_handle = nullptr;
    HAL_UART_StateTypeDef last_gstate_at_init = HAL_UART_STATE_RESET;
};

UARTState g_state{};

std::size_t frame_bytes(const UART_HandleTypeDef* huart) {
    if (huart == nullptr) {
        return 1U;
    }
    if (huart->Init.WordLength == UART_WORDLENGTH_9B && huart->Init.Parity == UART_PARITY_NONE) {
        return 2U;
    }
    return 1U;
}

void store_tx(const uint8_t* src, std::size_t size_bytes) {
    g_state.last_tx.assign(size_bytes, 0);
    if (src == nullptr || size_bytes == 0) {
        return;
    }
    for (std::size_t i = 0; i < size_bytes; ++i) {
        g_state.last_tx[i] = src[i];
    }
}

void fill_rx(uint8_t* dst, std::size_t size_bytes) {
    if (dst == nullptr || size_bytes == 0) {
        return;
    }
    if (g_state.rx_pattern.empty()) {
        for (std::size_t i = 0; i < size_bytes; ++i) {
            dst[i] = 0;
        }
        return;
    }
    for (std::size_t i = 0; i < size_bytes; ++i) {
        dst[i] = g_state.rx_pattern[i % g_state.rx_pattern.size()];
    }
}

void count(ST_LIB::MockedHAL::UARTOperation op) { g_state.calls[static_cast<std::size_t>(op)]++; }

} // namespace

namespace ST_LIB::MockedHAL {

void uart_reset() { g_state = {}; }
void uart_set_status(HAL_StatusTypeDef status) { g_state.next_status = status; }
void uart_set_init_status(HAL_StatusTypeDef status) { g_state.init_status = status; }
void uart_set_rx_pattern(std::span<const uint8_t> pattern) {
    g_state.rx_pattern.assign(pattern.begin(), pattern.end());
}
void uart_set_idle_rx_len(uint16_t len) { g_state.idle_rx_len = len; }

std::size_t uart_get_call_count(UARTOperation op) {
    return g_state.calls[static_cast<std::size_t>(op)];
}
std::size_t uart_get_last_size_elements() { return g_state.last_size_elements; }
const uint8_t* uart_get_last_tx_data() { return g_state.last_tx.data(); }
std::size_t uart_get_last_tx_size_bytes() { return g_state.last_tx.size(); }
UART_HandleTypeDef* uart_get_last_handle() { return g_state.last_handle; }
HAL_UART_StateTypeDef uart_get_last_gstate_at_init() { return g_state.last_gstate_at_init; }

} // namespace ST_LIB::MockedHAL

extern "C" {

HAL_StatusTypeDef HAL_UART_Init(UART_HandleTypeDef* huart) {
    count(ST_LIB::MockedHAL::UARTOperation::Init);
    g_state.last_handle = huart;
    if (huart == nullptr) {
        return HAL_ERROR;
    }
    g_state.last_gstate_at_init = huart->gState;
    if (g_state.init_status != HAL_OK) {
        huart->gState = HAL_UART_STATE_BUSY;
        return g_state.init_status;
    }
    huart->gState = HAL_UART_STATE_READY;
    huart->RxState = HAL_UART_STATE_READY;
    huart->ErrorCode = HAL_UART_ERROR_NONE;
    huart->ReceptionType = HAL_UART_RECEPTION_STANDARD;
    huart->RxEventType = HAL_UART_RXEVENT_TC;
    return HAL_OK;
}

HAL_StatusTypeDef HAL_UART_DeInit(UART_HandleTypeDef* huart) {
    count(ST_LIB::MockedHAL::UARTOperation::DeInit);
    g_state.last_handle = huart;
    if (huart == nullptr) {
        return HAL_ERROR;
    }
    huart->gState = HAL_UART_STATE_RESET;
    huart->RxState = HAL_UART_STATE_RESET;
    return HAL_OK;
}

HAL_StatusTypeDef HAL_UART_Abort(UART_HandleTypeDef* huart) {
    count(ST_LIB::MockedHAL::UARTOperation::Abort);
    g_state.last_handle = huart;
    if (huart == nullptr) {
        return HAL_ERROR;
    }
    huart->gState = HAL_UART_STATE_READY;
    huart->RxState = HAL_UART_STATE_READY;
    huart->ReceptionType = HAL_UART_RECEPTION_STANDARD;
    if (huart->hdmatx != nullptr) {
        huart->hdmatx->State = HAL_DMA_STATE_READY;
    }
    if (huart->hdmarx != nullptr) {
        huart->hdmarx->State = HAL_DMA_STATE_READY;
    }
    return HAL_OK;
}

HAL_StatusTypeDef HAL_UART_AbortTransmit(UART_HandleTypeDef* huart) {
    count(ST_LIB::MockedHAL::UARTOperation::AbortTransmit);
    g_state.last_handle = huart;
    if (huart == nullptr) {
        return HAL_ERROR;
    }
    huart->gState = HAL_UART_STATE_READY;
    if (huart->hdmatx != nullptr) {
        huart->hdmatx->State = HAL_DMA_STATE_READY;
    }
    return HAL_OK;
}

HAL_StatusTypeDef HAL_UART_AbortReceive(UART_HandleTypeDef* huart) {
    count(ST_LIB::MockedHAL::UARTOperation::AbortReceive);
    g_state.last_handle = huart;
    if (huart == nullptr) {
        return HAL_ERROR;
    }
    huart->RxState = HAL_UART_STATE_READY;
    huart->ReceptionType = HAL_UART_RECEPTION_STANDARD;
    if (huart->hdmarx != nullptr) {
        huart->hdmarx->State = HAL_DMA_STATE_READY;
    }
    return HAL_OK;
}

HAL_StatusTypeDef HAL_UART_Transmit(
    UART_HandleTypeDef* huart,
    const uint8_t* pData,
    uint16_t Size,
    uint32_t Timeout
) {
    (void)Timeout;
    count(ST_LIB::MockedHAL::UARTOperation::Transmit);
    g_state.last_handle = huart;
    if (huart == nullptr) {
        return HAL_ERROR;
    }
    if (huart->gState != HAL_UART_STATE_READY) {
        return HAL_BUSY;
    }
    if (pData == nullptr || Size == 0U) {
        return HAL_ERROR;
    }
    g_state.last_size_elements = Size;
    store_tx(pData, static_cast<std::size_t>(Size) * frame_bytes(huart));
    return g_state.next_status;
}

HAL_StatusTypeDef
HAL_UART_Receive(UART_HandleTypeDef* huart, uint8_t* pData, uint16_t Size, uint32_t Timeout) {
    (void)Timeout;
    count(ST_LIB::MockedHAL::UARTOperation::Receive);
    g_state.last_handle = huart;
    if (huart == nullptr) {
        return HAL_ERROR;
    }
    if (huart->RxState != HAL_UART_STATE_READY) {
        return HAL_BUSY;
    }
    if (pData == nullptr || Size == 0U) {
        return HAL_ERROR;
    }
    g_state.last_size_elements = Size;
    fill_rx(pData, static_cast<std::size_t>(Size) * frame_bytes(huart));
    return g_state.next_status;
}

HAL_StatusTypeDef
HAL_UART_Transmit_DMA(UART_HandleTypeDef* huart, const uint8_t* pData, uint16_t Size) {
    count(ST_LIB::MockedHAL::UARTOperation::TransmitDMA);
    g_state.last_handle = huart;
    if (huart == nullptr) {
        return HAL_ERROR;
    }
    if (huart->gState != HAL_UART_STATE_READY) {
        return HAL_BUSY;
    }
    if (pData == nullptr || Size == 0U) {
        return HAL_ERROR;
    }
    g_state.last_size_elements = Size;
    store_tx(pData, static_cast<std::size_t>(Size) * frame_bytes(huart));
    if (g_state.next_status == HAL_OK) {
        huart->gState = HAL_UART_STATE_BUSY_TX;
        if (huart->hdmatx != nullptr) {
            huart->hdmatx->State = HAL_DMA_STATE_BUSY;
        }
    }
    return g_state.next_status;
}

HAL_StatusTypeDef HAL_UART_Receive_DMA(UART_HandleTypeDef* huart, uint8_t* pData, uint16_t Size) {
    count(ST_LIB::MockedHAL::UARTOperation::ReceiveDMA);
    g_state.last_handle = huart;
    if (huart == nullptr) {
        return HAL_ERROR;
    }
    if (huart->RxState != HAL_UART_STATE_READY) {
        return HAL_BUSY;
    }
    if (pData == nullptr || Size == 0U) {
        return HAL_ERROR;
    }
    g_state.last_size_elements = Size;
    if (g_state.next_status == HAL_OK) {
        huart->RxState = HAL_UART_STATE_BUSY_RX;
        huart->ReceptionType = HAL_UART_RECEPTION_STANDARD;
        if (huart->hdmarx != nullptr) {
            huart->hdmarx->State = HAL_DMA_STATE_BUSY;
            huart->hdmarx->MockTcFlag = 0U;
            if (huart->hdmarx->Instance != nullptr) {
                huart->hdmarx->Instance->NDTR = Size;
                huart->hdmarx->Instance->CR |= DMA_IT_HT | DMA_IT_TC;
            }
        }
    }
    return g_state.next_status;
}

HAL_StatusTypeDef HAL_UARTEx_ReceiveToIdle(
    UART_HandleTypeDef* huart,
    uint8_t* pData,
    uint16_t Size,
    uint16_t* RxLen,
    uint32_t Timeout
) {
    (void)Timeout;
    count(ST_LIB::MockedHAL::UARTOperation::ReceiveToIdle);
    g_state.last_handle = huart;
    if (huart == nullptr) {
        return HAL_ERROR;
    }
    if (huart->RxState != HAL_UART_STATE_READY) {
        return HAL_BUSY;
    }
    if (pData == nullptr || Size == 0U || RxLen == nullptr) {
        return HAL_ERROR;
    }
    g_state.last_size_elements = Size;
    if (g_state.next_status == HAL_OK) {
        const uint16_t len =
            (g_state.idle_rx_len > 0U && g_state.idle_rx_len <= Size) ? g_state.idle_rx_len : Size;
        *RxLen = len;
        fill_rx(pData, static_cast<std::size_t>(len) * frame_bytes(huart));
    } else {
        *RxLen = 0U;
    }
    return g_state.next_status;
}

HAL_StatusTypeDef
HAL_UARTEx_ReceiveToIdle_DMA(UART_HandleTypeDef* huart, uint8_t* pData, uint16_t Size) {
    count(ST_LIB::MockedHAL::UARTOperation::ReceiveToIdleDMA);
    g_state.last_handle = huart;
    if (huart == nullptr) {
        return HAL_ERROR;
    }
    if (huart->RxState != HAL_UART_STATE_READY) {
        return HAL_BUSY;
    }
    if (pData == nullptr || Size == 0U) {
        return HAL_ERROR;
    }
    g_state.last_size_elements = Size;
    if (g_state.next_status == HAL_OK) {
        huart->RxState = HAL_UART_STATE_BUSY_RX;
        huart->ReceptionType = HAL_UART_RECEPTION_TOIDLE;
        if (huart->hdmarx != nullptr) {
            huart->hdmarx->State = HAL_DMA_STATE_BUSY;
            huart->hdmarx->MockTcFlag = 0U;
            if (huart->hdmarx->Instance != nullptr) {
                huart->hdmarx->Instance->NDTR = Size;
                huart->hdmarx->Instance->CR |= DMA_IT_HT | DMA_IT_TC;
            }
        }
    }
    return g_state.next_status;
}

HAL_UART_RxEventTypeTypeDef HAL_UARTEx_GetRxEventType(const UART_HandleTypeDef* huart) {
    return (huart != nullptr) ? huart->RxEventType : HAL_UART_RXEVENT_TC;
}

void HAL_UART_IRQHandler(UART_HandleTypeDef* huart) {
    count(ST_LIB::MockedHAL::UARTOperation::IRQHandler);
    g_state.last_handle = huart;
}

HAL_StatusTypeDef HAL_DMA_Abort_IT(DMA_HandleTypeDef* hdma) {
    count(ST_LIB::MockedHAL::UARTOperation::DMAAbortIT);
    if (hdma == nullptr) {
        return HAL_ERROR;
    }
    hdma->State = HAL_DMA_STATE_READY;
    return HAL_OK;
}

} // extern "C"
