#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>

#include <gtest/gtest.h>

#include "HALAL/Models/DMA/DMA2.hpp"
#include "HALAL/Models/UART/UART2.hpp"
#include "MockedDrivers/NVIC.hpp"
#include "MockedDrivers/mocked_hal_dma.hpp"
#include "MockedDrivers/mocked_hal_uart.hpp"

extern uint32_t SystemCoreClock;
namespace ST_LIB::TestPanicReporter {
void reset();
void set_fail_on_error(bool enabled);
extern int call_count;
} // namespace ST_LIB::TestPanicReporter

namespace {

using namespace ST_LIB;
using UARTPeripheral = UARTDomain::UARTPeripheral;
using BaudRate = UARTConfigTypes::BaudRate;
using Mode = UARTConfigTypes::Mode;
using Oversampling = UARTConfigTypes::Oversampling;
using Parity = UARTConfigTypes::Parity;
using StopBits = UARTConfigTypes::StopBits;
using UARTConfig = UARTConfigTypes::UARTConfig;
using WordLength = UARTConfigTypes::WordLength;

// =============================================================================
// Compile-time checks: Peripheral descriptors, Pin AFs, DMA concepts, 9-bit
// =============================================================================

static_assert(UARTDomain::usart1.index == 0 && UARTDomain::usart1.apb == UARTDomain::APBBus::APB2);
static_assert(UARTDomain::usart3.index == 2 && UARTDomain::usart3.apb == UARTDomain::APBBus::APB1);
static_assert(UARTDomain::uart9.index == 8 && UARTDomain::uart9.apb == UARTDomain::APBBus::APB2);
static_assert(UARTDomain::uart9.dma == DMADomain::Peripheral::uart9);
static_assert(UARTDomain::uart9.irqn == UART9_IRQn);
static_assert(UARTDomain::uart9.base == UART9_BASE);
static_assert(
    UARTDomain::usart10.index == 9 && UARTDomain::usart10.apb == UARTDomain::APBBus::APB2
);
static_assert(!std::is_default_constructible_v<UARTPeripheral>);

static_assert(
    UARTDomain::get_af(PE2, UARTDomain::usart10, UARTDomain::PinDirection::RX) ==
    GPIODomain::AlternateFunction::AF4
);
static_assert(
    UARTDomain::get_af(PE3, UARTDomain::usart10, UARTDomain::PinDirection::TX) ==
    GPIODomain::AlternateFunction::AF11
);
static_assert(
    UARTDomain::get_af(PD15, UARTDomain::uart9, UARTDomain::PinDirection::TX) ==
    GPIODomain::AlternateFunction::AF11
);
static_assert(
    UARTDomain::get_af(PD14, UARTDomain::uart9, UARTDomain::PinDirection::RX) ==
    GPIODomain::AlternateFunction::AF11
);

consteval UARTConfig make_uart_cfg(
    BaudRate baud = BaudRate::BAUD_115200,
    WordLength wl = WordLength::SIZE_8BIT,
    Parity parity = Parity::NONE,
    Mode mode = Mode::TX_RX,
    Oversampling os = Oversampling::BITS_16
) {
    UARTConfig cfg{};
    cfg.baud_rate = baud;
    cfg.word_length = wl;
    cfg.stop_bits = StopBits::STOP_1;
    cfg.parity = parity;
    cfg.mode = mode;
    cfg.oversampling = os;
    return cfg;
}

inline constexpr UARTDomain::
    Device<DMADomain::Stream::dma1_stream0, DMADomain::Stream::dma1_stream1>
        uart9_dma_dev{UARTDomain::uart9, PD15, PD14, make_uart_cfg()};

inline constexpr UARTDomain::Device<>
    uart9_nodma_dev{UARTDomain::uart9, PD15, PD14, make_uart_cfg()};

inline constexpr UARTDomain::
    Device<DMADomain::Stream::dma1_stream0, DMADomain::Stream::dma1_stream1>
        uart9_9bit_dev{
            UARTDomain::uart9,
            PD15,
            PD14,
            make_uart_cfg(BaudRate::BAUD_115200, WordLength::SIZE_9BIT, Parity::NONE)
};

inline constexpr UARTDomain::
    Device<DMADomain::Stream::dma1_stream0, DMADomain::Stream::dma1_stream1>
        uart9_9bit_even_dev{
            UARTDomain::uart9,
            PD15,
            PD14,
            make_uart_cfg(BaudRate::BAUD_115200, WordLength::SIZE_9BIT, Parity::EVEN)
};

using FullDmaWrapper = UARTDomain::UARTWrapper<uart9_dma_dev>;
using NoDmaWrapper = UARTDomain::UARTWrapper<uart9_nodma_dev>;
using NineBitDmaWrapper = UARTDomain::UARTWrapper<uart9_9bit_dev>;
using NineBitEvenWrapper = UARTDomain::UARTWrapper<uart9_9bit_even_dev>;

static_assert(FullDmaWrapper::has_rx_dma && FullDmaWrapper::has_tx_dma);
static_assert(!NoDmaWrapper::has_rx_dma && !NoDmaWrapper::has_tx_dma);
static_assert(FullDmaWrapper::frame_bytes == 1U);
static_assert(NineBitDmaWrapper::frame_bytes == 2U);
static_assert(NineBitEvenWrapper::frame_bytes == 1U);
static_assert(FullDmaWrapper::max_transfer_bytes == 65535U);
static_assert(NineBitDmaWrapper::max_transfer_bytes == 131070U);

// Helper concepts (dependent type W required for SFINAE inside requires-expressions)
template <typename W>
concept HasSendDmaBytes = requires(W& w, const uint8_t* p) { w.send_DMA(p, 4U); };
template <typename W>
concept HasReceiveDmaBytes = requires(W& w, uint8_t* p) { w.receive_DMA(p, 4U); };
template <typename W>
concept HasReceiveIdleDma = requires(W& w, uint8_t* p) { w.receive_until_idle_DMA(p, 4U); };
template <typename W>
concept HasCircularRx = requires(W& w, uint8_t* p) { w.start_circular_receive(p, 4U); };
template <typename W>
concept HasAvailable = requires(W& w) { w.available(); };
template <typename W>
concept HasReadByte = requires(W& w) { w.read_byte(); };
template <typename W>
concept CanSendNullptr = requires(W& w) { w.send(nullptr); };
template <typename W>
concept CanSendDmaNullptr = requires(W& w) { w.send_DMA(nullptr); };
template <typename W>
concept CanSendDmaRvalue = requires(W& w) { w.send_DMA(uint32_t{42}); };
template <typename W>
concept CanSendDmaStringViewRvalue = requires(W& w) { w.send_DMA(std::string_view("ok")); };
template <typename W>
concept CanSendString = requires(W& w) { w.send("hello"); };
template <typename W>
concept CanSendDmaString = requires(W& w) { w.send_DMA("hello"); };
template <typename W>
concept CanSendLiteralWithInt = requires(W& w) { w.send("hello", 50U); };
template <typename W>
concept CanSendStringViewWithTimeout = requires(W& w) { w.send(std::string_view("hello"), 50U); };
template <typename W>
concept CanSendMutableCharArrayWithLen = requires(W& w, char (&buf)[16]) { w.send(buf, 8U); };
template <typename W>
concept CanReceiveIdleDmaNullptr =
    requires(W& w, uint8_t* p) { w.receive_until_idle_DMA(p, 16U, nullptr); };

// DMA methods must be constrained out at compile time when DMA streams are absent
static_assert(!HasSendDmaBytes<NoDmaWrapper>);
static_assert(!HasReceiveDmaBytes<NoDmaWrapper>);
static_assert(!HasReceiveIdleDma<NoDmaWrapper>);
static_assert(!HasCircularRx<NoDmaWrapper>);
static_assert(!HasAvailable<NoDmaWrapper>);
static_assert(!HasReadByte<NoDmaWrapper>);

// Literal nullptr and rvalue DMA sends must be disallowed at compile time
static_assert(!CanSendNullptr<FullDmaWrapper>);
static_assert(!CanSendDmaNullptr<FullDmaWrapper>);
static_assert(!CanSendDmaRvalue<FullDmaWrapper>);
static_assert(CanSendDmaStringViewRvalue<FullDmaWrapper>);

// 9-bit / no-parity mode disables string_view and byte circular RX APIs
static_assert(!CanSendString<NineBitDmaWrapper>);
static_assert(!CanSendDmaString<NineBitDmaWrapper>);
static_assert(!HasCircularRx<NineBitDmaWrapper>);

// Ambiguous 2-arg send("literal", 50) must be rejected at compile time (prevents Flash OOB read)
static_assert(!CanSendLiteralWithInt<FullDmaWrapper>);
static_assert(CanSendStringViewWithTimeout<FullDmaWrapper>);
static_assert(CanSendMutableCharArrayWithLen<FullDmaWrapper>);

// receive_until_idle_DMA(buf, len, nullptr) must resolve unambiguously
static_assert(CanReceiveIdleDmaNullptr<FullDmaWrapper>);

constexpr std::array<UARTDomain::Entry, 1> compile_time_uart_entries{{
    {.peripheral = UARTDomain::uart9, .dma_rx_idx = 0, .dma_tx_idx = 1, .config = make_uart_cfg()},
}};
constexpr auto compile_time_uart_cfg =
    UARTDomain::build<1>(std::span<const UARTDomain::Entry, 1>{compile_time_uart_entries});
static_assert(compile_time_uart_cfg[0].peripheral == UARTDomain::uart9);

constexpr std::array<DMADomain::Entry, 2> dma_entries{{
    {.instance = DMADomain::Peripheral::uart9,
     .stream = DMADomain::Stream::dma1_stream0,
     .irqn = DMA1_Stream0_IRQn,
     .id = 0},
    {.instance = DMADomain::Peripheral::uart9,
     .stream = DMADomain::Stream::dma1_stream1,
     .irqn = DMA1_Stream1_IRQn,
     .id = 1},
}};
constexpr auto dma_cfg = DMADomain::build<2>(std::span<const DMADomain::Entry, 2>{dma_entries});

void clear_nvic_enables() {
    for (auto& reg : NVIC->ISER) {
        reg = 0U;
    }
}

void clear_dma_irq_table() {
    for (auto& slot : dma_irq_table) {
        slot = nullptr;
    }
}

// Globals for C-style callback testing
std::size_t g_idle_cb_count = 0;
std::size_t g_idle_cb_last_size = 0;
FullDmaWrapper* g_rearm_wrapper = nullptr;
uint8_t* g_rearm_buf = nullptr;
std::size_t g_rearm_len = 0;
bool g_rearm_result = false;

void test_idle_callback(std::size_t bytes) {
    g_idle_cb_count++;
    g_idle_cb_last_size = bytes;
    if (g_rearm_wrapper != nullptr) {
        auto* w = g_rearm_wrapper;
        g_rearm_wrapper = nullptr; // Rearm once
        g_rearm_result = w->receive_until_idle_DMA(g_rearm_buf, g_rearm_len, test_idle_callback);
    }
}

} // namespace

class UART2Test : public ::testing::Test {
protected:
    void SetUp() override {
        SystemCoreClock = 137'500'000U; // Real STM32H723ZG PCLK1/PCLK2 frequency
        RCC->APB1LENR = 0U;
        RCC->APB2ENR = 0U;
        *UART9 = {};
        *USART10 = {};
        ST_LIB::MockedHAL::uart_reset();
        ST_LIB::MockedHAL::dma_reset();
        ST_LIB::TestPanicReporter::reset();
        clear_nvic_enables();
        clear_dma_irq_table();
        for (auto& inst : UARTDomain::uart_instances) {
            inst = nullptr;
        }
        g_idle_cb_count = 0;
        g_idle_cb_last_size = 0;
        g_rearm_wrapper = nullptr;
        g_rearm_buf = nullptr;
        g_rearm_len = 0;
        g_rearm_result = false;

        DMADomain::Init<2>::init(dma_cfg);
    }

    UARTDomain::Instance& init_uart9(
        UARTConfig config = make_uart_cfg(),
        std::optional<std::size_t> dma_rx_idx = 0,
        std::optional<std::size_t> dma_tx_idx = 1
    ) {
        const std::array<UARTDomain::Config, 1> cfgs{{
            {.peripheral = UARTDomain::uart9,
             .dma_rx_idx = dma_rx_idx,
             .dma_tx_idx = dma_tx_idx,
             .config = config},
        }};
        UARTDomain::Init<1>::init(
            cfgs,
            std::span<DMADomain::Instance>(DMADomain::Init<2>::instances)
        );
        return UARTDomain::Init<1>::instances[0];
    }
};

// =============================================================================
// Initialization tests
// =============================================================================

TEST_F(UART2Test, Init8BitConfiguresClockBypassesMspLinksNormalDmaAndRegistersBeforeNvic) {
    auto& inst = init_uart9();

    auto* huart = ST_LIB::MockedHAL::uart_get_last_handle();
    ASSERT_NE(huart, nullptr);
    EXPECT_EQ(huart->Instance, UART9);
    EXPECT_NE(RCC->APB2ENR & RCC_APB2ENR_UART9EN, 0U);
    EXPECT_EQ(huart->Init.BaudRate, 115200U);
    EXPECT_EQ(huart->Init.ClockPrescaler, UART_PRESCALER_DIV1);
    EXPECT_EQ(ST_LIB::MockedHAL::uart_get_last_gstate_at_init(), HAL_UART_STATE_READY);

    ASSERT_EQ(huart->hdmarx, &DMADomain::Init<2>::instances[0].dma);
    ASSERT_EQ(huart->hdmatx, &DMADomain::Init<2>::instances[1].dma);
    EXPECT_EQ(huart->hdmarx->Parent, huart);
    EXPECT_EQ(huart->hdmatx->Parent, huart);
    EXPECT_EQ(huart->hdmarx->Init.Mode, DMA_NORMAL);
    EXPECT_EQ(huart->hdmatx->Init.Mode, DMA_NORMAL);
    EXPECT_EQ(huart->hdmarx->Init.PeriphDataAlignment, DMA_PDATAALIGN_BYTE);
    EXPECT_EQ(huart->hdmatx->Init.PeriphDataAlignment, DMA_PDATAALIGN_BYTE);

    // 8-bit mode should NOT redundantly call HAL_DMA_Init beyond DMADomain::Init (2 calls)
    EXPECT_EQ(ST_LIB::MockedHAL::dma_get_call_count(ST_LIB::MockedHAL::DMAOperation::Init), 2U);
    EXPECT_EQ(UARTDomain::uart_instances[8], &inst);
    EXPECT_EQ(NVIC_GetEnableIRQ(UART9_IRQn), 1U);
}

TEST_F(UART2Test, Init9BitNoParityReconfiguresDmaToHalfWord) {
    init_uart9(make_uart_cfg(BaudRate::BAUD_115200, WordLength::SIZE_9BIT, Parity::NONE));

    auto* huart = ST_LIB::MockedHAL::uart_get_last_handle();
    ASSERT_NE(huart, nullptr);
    EXPECT_EQ(huart->hdmarx->Init.PeriphDataAlignment, DMA_PDATAALIGN_HALFWORD);
    EXPECT_EQ(huart->hdmarx->Init.MemDataAlignment, DMA_MDATAALIGN_HALFWORD);
    EXPECT_EQ(huart->hdmatx->Init.PeriphDataAlignment, DMA_PDATAALIGN_HALFWORD);
    EXPECT_EQ(huart->hdmatx->Init.MemDataAlignment, DMA_MDATAALIGN_HALFWORD);
    EXPECT_EQ(ST_LIB::MockedHAL::dma_get_call_count(ST_LIB::MockedHAL::DMAOperation::Init), 4U);
}

TEST_F(UART2Test, InitLowBaudAutomaticallySelectsPrescalerAt137MHz) {
    init_uart9(make_uart_cfg(static_cast<BaudRate>(1200U)));
    auto* huart = ST_LIB::MockedHAL::uart_get_last_handle();
    ASSERT_NE(huart, nullptr);
    EXPECT_EQ(huart->Init.BaudRate, 1200U);
    EXPECT_EQ(huart->Init.ClockPrescaler, UART_PRESCALER_DIV2);
}

TEST_F(UART2Test, InitFailurePanicsDoesNotRegisterOrEnableNvicAndContinuesLoop) {
    ST_LIB::TestPanicReporter::set_fail_on_error(false);
    ST_LIB::MockedHAL::uart_set_init_status(HAL_ERROR);

    const std::array<UARTDomain::Config, 2> cfgs{{
        {.peripheral = UARTDomain::uart9,
         .dma_rx_idx = 0,
         .dma_tx_idx = 1,
         .config = make_uart_cfg()},
        {.peripheral = UARTDomain::usart10,
         .dma_rx_idx = std::nullopt,
         .dma_tx_idx = std::nullopt,
         .config = make_uart_cfg()},
    }};
    UARTDomain::Init<2>::init(cfgs, std::span<DMADomain::Instance>(DMADomain::Init<2>::instances));

    // Loop must continue past index 0 so both failures are reported
    EXPECT_EQ(ST_LIB::TestPanicReporter::call_count, 2);
    EXPECT_EQ(UARTDomain::uart_instances[8], nullptr);
    EXPECT_EQ(UARTDomain::uart_instances[9], nullptr);
    EXPECT_EQ(NVIC_GetEnableIRQ(UART9_IRQn), 0U);
    EXPECT_EQ(NVIC_GetEnableIRQ(USART10_IRQn), 0U);
}

// =============================================================================
// Blocking TX / RX / ReceiveToIdle tests
// =============================================================================

TEST_F(UART2Test, BlockingSendReceiveAndIdleValidateSizesTimeoutsAndNullptr) {
    auto& inst = init_uart9();
    FullDmaWrapper uart(inst);

    // String send excludes null terminator
    EXPECT_TRUE(uart.send("hello"));
    EXPECT_EQ(ST_LIB::MockedHAL::uart_get_last_size_elements(), 5U);
    EXPECT_EQ(ST_LIB::MockedHAL::uart_get_last_tx_size_bytes(), 5U);
    EXPECT_EQ(std::memcmp(ST_LIB::MockedHAL::uart_get_last_tx_data(), "hello", 5U), 0);

    // Empty string and size 0 return false cleanly without PANIC
    EXPECT_FALSE(uart.send(""));
    EXPECT_FALSE(uart.send(std::string_view{}));
    uint8_t dummy[8]{1, 2, 3, 4, 5, 6, 7, 8};
    // Passing C-array + length must match (const volatile void*, size_t), NOT (const T&, timeout)
    EXPECT_TRUE(uart.send(dummy, 3U));
    EXPECT_EQ(ST_LIB::MockedHAL::uart_get_last_size_elements(), 3U);
    EXPECT_FALSE(uart.send(dummy, 0U));
    EXPECT_FALSE(uart.receive(dummy, 0U));
    std::size_t rx_bytes = 99U;
    EXPECT_FALSE(uart.receive_until_idle(dummy, 0U, rx_bytes));
    EXPECT_EQ(rx_bytes, 0U);
    EXPECT_EQ(ST_LIB::TestPanicReporter::call_count, 0);

    // Runtime nullptr delegates to HAL -> HAL_ERROR -> PANIC
    ST_LIB::TestPanicReporter::set_fail_on_error(false);
    const void* null_src = nullptr;
    void* null_dst = nullptr;
    EXPECT_FALSE(uart.send(null_src, 4U));
    EXPECT_EQ(ST_LIB::TestPanicReporter::call_count, 1);
    EXPECT_FALSE(uart.receive(null_dst, 4U));
    EXPECT_EQ(ST_LIB::TestPanicReporter::call_count, 2);

    // Oversized transfer triggers PANIC
    EXPECT_FALSE(uart.send(dummy, 70000U));
    EXPECT_EQ(ST_LIB::TestPanicReporter::call_count, 3);

    // Blocking receive and receive_until_idle return false on timeout WITHOUT PANIC
    ST_LIB::TestPanicReporter::reset();
    ST_LIB::MockedHAL::uart_set_status(HAL_TIMEOUT);
    EXPECT_FALSE(uart.receive(dummy, 4U, 10U));
    rx_bytes = 42U;
    EXPECT_FALSE(uart.receive_until_idle(dummy, 8U, rx_bytes, 10U));
    EXPECT_EQ(rx_bytes, 0U);
    EXPECT_EQ(ST_LIB::TestPanicReporter::call_count, 0);

    // Successful receive_until_idle reports exact byte count
    ST_LIB::MockedHAL::uart_set_status(HAL_OK);
    const std::array<uint8_t, 3> pattern{0x11, 0x22, 0x33};
    ST_LIB::MockedHAL::uart_set_rx_pattern(pattern);
    ST_LIB::MockedHAL::uart_set_idle_rx_len(5U);
    EXPECT_TRUE(uart.receive_until_idle(dummy, sizeof(dummy), rx_bytes, 50U));
    EXPECT_EQ(rx_bytes, 5U);
    EXPECT_EQ(dummy[0], 0x11);
    EXPECT_EQ(dummy[1], 0x22);
    EXPECT_EQ(dummy[2], 0x33);
    EXPECT_EQ(dummy[3], 0x11);
    EXPECT_EQ(dummy[4], 0x22);
}

TEST_F(UART2Test, Blocking9BitModeUsesHalfwordCountsAndChecksAlignment) {
    auto& inst =
        init_uart9(make_uart_cfg(BaudRate::BAUD_115200, WordLength::SIZE_9BIT, Parity::NONE));
    NineBitDmaWrapper uart(inst);

    uint16_t word = 0x01A5U;
    EXPECT_TRUE(uart.send(word));
    EXPECT_EQ(ST_LIB::MockedHAL::uart_get_last_size_elements(), 1U);
    EXPECT_EQ(ST_LIB::MockedHAL::uart_get_last_tx_size_bytes(), 2U);

    // Odd byte count in 9-bit / no-parity mode must PANIC
    ST_LIB::TestPanicReporter::set_fail_on_error(false);
    uint8_t odd_buf[3]{};
    EXPECT_FALSE(uart.send(odd_buf, 3U));
    EXPECT_EQ(ST_LIB::TestPanicReporter::call_count, 1);

    // receive_until_idle converts HAL element count to byte count (* 2)
    ST_LIB::TestPanicReporter::reset();
    std::array<uint16_t, 8> rx16{};
    ST_LIB::MockedHAL::uart_set_idle_rx_len(3U); // 3 halfwords = 6 bytes
    std::size_t rx_bytes = 0U;
    EXPECT_TRUE(uart.receive_until_idle(rx16.data(), sizeof(rx16), rx_bytes));
    EXPECT_EQ(ST_LIB::MockedHAL::uart_get_last_size_elements(), 8U);
    EXPECT_EQ(rx_bytes, 6U);
}

// =============================================================================
// DMA TX / RX / ReceiveToIdle_DMA tests
// =============================================================================

TEST_F(UART2Test, SendAndReceiveDMAPreserveActiveFlagsAndDisableHalfTransfer) {
    auto& inst = init_uart9();
    FullDmaWrapper uart(inst);
    auto* huart = ST_LIB::MockedHAL::uart_get_last_handle();
    ASSERT_NE(huart, nullptr);

    volatile bool tx_done1 = false;
    volatile bool tx_done2 = false;
    EXPECT_TRUE(uart.send_DMA("first", &tx_done1));
    EXPECT_TRUE(uart.is_tx_busy());

    // Busy call must return false WITHOUT clobbering tx_done1
    EXPECT_FALSE(uart.send_DMA("second", &tx_done2));
    EXPECT_EQ(ST_LIB::TestPanicReporter::call_count, 0);

    // Complete first TX
    huart->gState = HAL_UART_STATE_READY;
    HAL_UART_TxCpltCallback(huart);
    EXPECT_TRUE(tx_done1);
    EXPECT_FALSE(tx_done2);

    // Empty string_view DMA send returns false without PANIC
    EXPECT_FALSE(uart.send_DMA(""));
    EXPECT_EQ(ST_LIB::TestPanicReporter::call_count, 0);

    // Single-shot RX DMA stays DMA_NORMAL, disables DMA_IT_HT, and preserves flag on busy
    std::array<uint8_t, 16> rx_buf{};
    volatile bool rx_done1 = false;
    volatile bool rx_done2 = false;
    EXPECT_TRUE(uart.receive_DMA(rx_buf.data(), rx_buf.size(), &rx_done1));
    EXPECT_EQ(huart->hdmarx->Init.Mode, DMA_NORMAL);
    EXPECT_EQ(huart->hdmarx->Instance->CR & DMA_IT_HT, 0U);
    EXPECT_TRUE(uart.is_rx_busy());

    EXPECT_FALSE(uart.receive_DMA(rx_buf.data(), rx_buf.size(), &rx_done2));

    huart->RxState = HAL_UART_STATE_READY;
    HAL_UART_RxCpltCallback(huart);
    EXPECT_TRUE(rx_done1);
    EXPECT_FALSE(rx_done2);
}

TEST_F(UART2Test, ReceiveUntilIdleDMAHandlesCallbackRearmNullptrAndIgnoresHtOrZero) {
    auto& inst = init_uart9();
    FullDmaWrapper uart(inst);
    auto* huart = ST_LIB::MockedHAL::uart_get_last_handle();
    ASSERT_NE(huart, nullptr);

    std::array<uint8_t, 32> buf{};

    // Unambiguous nullptr call
    EXPECT_TRUE(uart.receive_until_idle_DMA(buf.data(), buf.size(), nullptr));
    EXPECT_EQ(huart->hdmarx->Instance->CR & DMA_IT_HT, 0U);
    EXPECT_TRUE(uart.abort_rx());

    // Start with callback + re-arm inside callback
    g_rearm_wrapper = &uart;
    g_rearm_buf = buf.data();
    g_rearm_len = buf.size();
    EXPECT_TRUE(uart.receive_until_idle_DMA(buf.data(), buf.size(), test_idle_callback));

    // Half-transfer event must be ignored
    huart->RxEventType = HAL_UART_RXEVENT_HT;
    HAL_UARTEx_RxEventCallback(huart, 16U);
    EXPECT_EQ(g_idle_cb_count, 0U);

    // Zero-length IDLE event must be ignored
    huart->RxEventType = HAL_UART_RXEVENT_IDLE;
    HAL_UARTEx_RxEventCallback(huart, 0U);
    EXPECT_EQ(g_idle_cb_count, 0U);

    // Real IDLE event with 11 bytes: HAL already transitioned RxState to READY in Normal mode
    const auto abort_rx_before =
        ST_LIB::MockedHAL::uart_get_call_count(ST_LIB::MockedHAL::UARTOperation::AbortReceive);
    huart->RxState = HAL_UART_STATE_READY;
    huart->RxEventType = HAL_UART_RXEVENT_IDLE;
    HAL_UARTEx_RxEventCallback(huart, 11U);

    // Callback fired, NO blocking HAL_UART_AbortReceive called from ISR, re-arm succeeded!
    EXPECT_EQ(g_idle_cb_count, 1U);
    EXPECT_EQ(g_idle_cb_last_size, 11U);
    EXPECT_EQ(
        ST_LIB::MockedHAL::uart_get_call_count(ST_LIB::MockedHAL::UARTOperation::AbortReceive),
        abort_rx_before
    );
    EXPECT_TRUE(g_rearm_result);
    EXPECT_TRUE(uart.is_rx_busy());
}

TEST_F(UART2Test, ReceiveUntilIdleDMA9BitReportsByteCount) {
    auto& inst =
        init_uart9(make_uart_cfg(BaudRate::BAUD_115200, WordLength::SIZE_9BIT, Parity::NONE));
    NineBitDmaWrapper uart(inst);
    auto* huart = ST_LIB::MockedHAL::uart_get_last_handle();
    ASSERT_NE(huart, nullptr);

    std::array<uint16_t, 16> buf{};
    volatile bool done = false;
    volatile std::size_t rx_bytes = 0U;
    EXPECT_TRUE(uart.receive_until_idle_DMA(buf.data(), sizeof(buf), &done, &rx_bytes));
    EXPECT_EQ(ST_LIB::MockedHAL::uart_get_last_size_elements(), 16U);

    huart->RxState = HAL_UART_STATE_READY;
    huart->RxEventType = HAL_UART_RXEVENT_IDLE;
    HAL_UARTEx_RxEventCallback(huart, 5U); // 5 halfwords -> 10 bytes
    EXPECT_TRUE(done);
    EXPECT_EQ(rx_bytes, 10U);
}

// =============================================================================
// Circular DMA RX tests
// =============================================================================

TEST_F(UART2Test, CircularRxSwitchesModeHandlesWrapPendingTcifAndOverflowClear) {
    auto& inst = init_uart9();
    FullDmaWrapper uart(inst);
    auto* huart = ST_LIB::MockedHAL::uart_get_last_handle();
    ASSERT_NE(huart, nullptr);

    constexpr std::size_t kCap = 8U;
    volatile uint8_t ring[kCap]{};

    EXPECT_TRUE(uart.start_circular_receive(ring, kCap));
    EXPECT_TRUE(uart.is_circular_rx_active());
    EXPECT_EQ(huart->hdmarx->Init.Mode, DMA_CIRCULAR);
    EXPECT_EQ(huart->hdmarx->Instance->CR & DMA_IT_HT, 0U);
    EXPECT_EQ(uart.available(), 0U);
    EXPECT_FALSE(uart.peek().has_value());

    // Attempting single-shot receive_DMA while circular RX is active must fail without clobbering
    uint8_t other[4]{};
    EXPECT_FALSE(uart.receive_DMA(other, sizeof(other)));
    EXPECT_TRUE(uart.is_circular_rx_active());

    // Simulate DMA receiving 5 bytes ('A'..'E')
    for (std::size_t i = 0; i < 5U; ++i) {
        ring[i] = static_cast<uint8_t>('A' + i);
    }
    huart->hdmarx->Instance->NDTR = kCap - 5U; // 3 remaining
    EXPECT_EQ(uart.available(), 5U);
    EXPECT_EQ(uart.peek(), static_cast<uint8_t>('A'));
    EXPECT_EQ(uart.read_byte(), static_cast<uint8_t>('A'));
    EXPECT_EQ(uart.available(), 4U);

    // Read 2 bytes ('B', 'C'), leaving read_index = 3 ('D', 'E' unread)
    uint8_t out[8]{};
    EXPECT_EQ(uart.read(out, 2U), 2U);
    EXPECT_EQ(out[0], 'B');
    EXPECT_EQ(out[1], 'C');
    EXPECT_EQ(uart.available(), 2U);

    // Simulate DMA wrapping to end of buffer ('F', 'G', 'H'): TCIF set BEFORE ISR runs!
    ring[5] = 'F';
    ring[6] = 'G';
    ring[7] = 'H';
    huart->hdmarx->Instance->NDTR = kCap; // Hardware reloaded NDTR
    huart->hdmarx->MockTcFlag = 1U;       // TCIF pending, ISR hasn't executed yet!

    // Pending TCIF must be accounted for seamlessly (5 bytes unread: D,E,F,G,H)
    EXPECT_EQ(uart.available(), 5U);

    // Now DMA ISR clears TCIF and invokes HAL_UART_RxCpltCallback -> write_cycles++
    huart->hdmarx->MockTcFlag = 0U;
    HAL_UART_RxCpltCallback(huart);
    EXPECT_EQ(uart.available(), 5U);

    // DMA writes 2 more bytes after wrap ('I', 'J' at indices 0, 1) -> 7 unread total
    ring[0] = 'I';
    ring[1] = 'J';
    huart->hdmarx->Instance->NDTR = kCap - 2U;
    EXPECT_EQ(uart.available(), 7U);

    // Contiguous 2-chunk read across wrap boundary
    EXPECT_EQ(uart.read(out, 7U), 7U);
    EXPECT_EQ(std::memcmp(out, "DEFGHIJ", 7U), 0);
    EXPECT_EQ(uart.available(), 0U);
    EXPECT_FALSE(uart.has_circular_buffer_overflow());

    // Simulate overflow: DMA wraps twice without reads
    for (std::size_t i = 0; i < kCap; ++i) {
        ring[i] = static_cast<uint8_t>('0' + i);
    }
    HAL_UART_RxCpltCallback(huart);            // cycle +1
    HAL_UART_RxCpltCallback(huart);            // cycle +2 (unread > cap!)
    huart->hdmarx->Instance->NDTR = kCap - 2U; // write_idx = 2

    EXPECT_TRUE(uart.has_circular_buffer_overflow());
    EXPECT_EQ(uart.available(), kCap);

    // clear_circular_buffer_overflow() must resync and IMMEDIATELY clear overflow state
    uart.clear_circular_buffer_overflow();
    EXPECT_FALSE(uart.has_circular_buffer_overflow());
    EXPECT_EQ(uart.available(), kCap);
    // Oldest surviving byte starts at write_idx = 2 ('2')
    EXPECT_EQ(uart.peek(), static_cast<uint8_t>('2'));

    // Stop circular RX -> next receive_DMA must restore DMA_NORMAL
    EXPECT_TRUE(uart.stop_circular_receive());
    EXPECT_FALSE(uart.is_circular_rx_active());
    EXPECT_TRUE(uart.receive_DMA(other, sizeof(other)));
    EXPECT_EQ(huart->hdmarx->Init.Mode, DMA_NORMAL);
}

// =============================================================================
// Dynamic baud rate, error handling, recovery, and IRQ tests
// =============================================================================

TEST_F(UART2Test, SetBaudRateSelectsPrescalerRejectsInvalidAndRollsBackOnFailure) {
    auto& inst = init_uart9();
    FullDmaWrapper uart(inst);
    auto* huart = ST_LIB::MockedHAL::uart_get_last_handle();
    ASSERT_NE(huart, nullptr);

    // Valid low baud selects DIV2 at 137.5 MHz
    EXPECT_TRUE(uart.set_baud_rate(1200U));
    EXPECT_EQ(uart.get_baud_rate(), 1200U);
    EXPECT_EQ(huart->Init.ClockPrescaler, UART_PRESCALER_DIV2);

    // Invalid bauds (0 and > PCLK/16) return false WITHOUT PANIC and WITHOUT calling abort()
    const auto abort_before =
        ST_LIB::MockedHAL::uart_get_call_count(ST_LIB::MockedHAL::UARTOperation::Abort);
    EXPECT_FALSE(uart.set_baud_rate(0U));
    EXPECT_FALSE(uart.set_baud_rate(10'000'000U));
    EXPECT_EQ(uart.get_baud_rate(), 1200U);
    EXPECT_EQ(huart->Init.ClockPrescaler, UART_PRESCALER_DIV2);
    EXPECT_EQ(ST_LIB::TestPanicReporter::call_count, 0);
    EXPECT_EQ(
        ST_LIB::MockedHAL::uart_get_call_count(ST_LIB::MockedHAL::UARTOperation::Abort),
        abort_before
    );

    // Rollback if HAL_UART_Init fails
    ST_LIB::MockedHAL::uart_set_init_status(HAL_ERROR);
    EXPECT_FALSE(uart.set_baud_rate(BaudRate::BAUD_921600));
    EXPECT_EQ(uart.get_baud_rate(), 1200U);
    EXPECT_EQ(huart->Init.ClockPrescaler, UART_PRESCALER_DIV2);
}

TEST_F(UART2Test, ErrorCallbackIsNonBlockingPreservesTxOnRxErrorAndAbortsDmaOnDmaError) {
    auto& inst = init_uart9();
    FullDmaWrapper uart(inst);
    auto* huart = ST_LIB::MockedHAL::uart_get_last_handle();
    ASSERT_NE(huart, nullptr);

    std::array<uint8_t, 16> rx_buf{};
    volatile bool tx_done = false;
    volatile bool rx_done = false;
    EXPECT_TRUE(uart.send_DMA("tx_active", &tx_done));
    EXPECT_TRUE(uart.receive_DMA(rx_buf.data(), rx_buf.size(), &rx_done));

    const auto init_before =
        ST_LIB::MockedHAL::uart_get_call_count(ST_LIB::MockedHAL::UARTOperation::Init);
    const auto deinit_before =
        ST_LIB::MockedHAL::uart_get_call_count(ST_LIB::MockedHAL::UARTOperation::DeInit);
    const auto abort_before =
        ST_LIB::MockedHAL::uart_get_call_count(ST_LIB::MockedHAL::UARTOperation::Abort);

    // Trigger pure RX error (ORE + FE) while TX DMA is active
    huart->ErrorCode = HAL_UART_ERROR_ORE | HAL_UART_ERROR_FE;
    HAL_UART_ErrorCallback(huart);

    // Must NOT call blocking DeInit / Init / Abort from ISR!
    EXPECT_EQ(
        ST_LIB::MockedHAL::uart_get_call_count(ST_LIB::MockedHAL::UARTOperation::Init),
        init_before
    );
    EXPECT_EQ(
        ST_LIB::MockedHAL::uart_get_call_count(ST_LIB::MockedHAL::UARTOperation::DeInit),
        deinit_before
    );
    EXPECT_EQ(
        ST_LIB::MockedHAL::uart_get_call_count(ST_LIB::MockedHAL::UARTOperation::Abort),
        abort_before
    );

    const auto errs = uart.get_errors();
    EXPECT_EQ(errs.total, 1U);
    EXPECT_EQ(errs.overrun, 1U);
    EXPECT_EQ(errs.framing, 1U);
    EXPECT_EQ(uart.get_last_error_code(), HAL_UART_ERROR_ORE | HAL_UART_ERROR_FE);
    EXPECT_TRUE(uart.was_aborted());
    EXPECT_FALSE(uart.is_rx_busy());

    // RX DMA must be aborted cleanly via non-blocking HAL_DMA_Abort_IT, while TX stays busy!
    EXPECT_EQ(
        ST_LIB::MockedHAL::uart_get_call_count(ST_LIB::MockedHAL::UARTOperation::DMAAbortIT),
        1U
    );
    EXPECT_EQ(huart->hdmarx->State, HAL_DMA_STATE_READY);

    // Concurrent TX DMA must remain intact and still fire tx_done!
    EXPECT_TRUE(uart.is_tx_busy());
    huart->gState = HAL_UART_STATE_READY;
    HAL_UART_TxCpltCallback(huart);
    EXPECT_TRUE(tx_done);

    // Now test HAL_UART_ERROR_DMA with both TX and RX DMA active -> uses non-blocking
    // HAL_DMA_Abort_IT
    tx_done = false;
    EXPECT_TRUE(uart.send_DMA("tx_dma_err", &tx_done));
    EXPECT_TRUE(uart.receive_DMA(rx_buf.data(), rx_buf.size(), &rx_done));
    huart->Instance->CR3 = USART_CR3_DMAT | USART_CR3_DMAR;

    huart->ErrorCode = HAL_UART_ERROR_DMA;
    HAL_UART_ErrorCallback(huart);

    EXPECT_EQ(uart.get_dma_errors(), 1U);
    EXPECT_EQ(
        ST_LIB::MockedHAL::uart_get_call_count(ST_LIB::MockedHAL::UARTOperation::DMAAbortIT),
        3U
    );
    EXPECT_EQ(huart->Instance->CR3 & (USART_CR3_DMAT | USART_CR3_DMAR), 0U);
    EXPECT_FALSE(uart.is_tx_busy());
    EXPECT_FALSE(uart.is_rx_busy());

    uart.reset_errors();
    EXPECT_EQ(uart.get_error_count(), 0U);
    EXPECT_EQ(uart.get_last_error_code(), HAL_UART_ERROR_NONE);
}

TEST_F(UART2Test, AbortAndRecoverResetsRegistersWithoutDeInitOrInflatingErrorCount) {
    auto& inst = init_uart9();
    FullDmaWrapper uart(inst);
    auto* huart = ST_LIB::MockedHAL::uart_get_last_handle();
    ASSERT_NE(huart, nullptr);

    huart->Instance->CR1 = USART_CR1_UE | 0xCU;
    huart->Instance->CR2 = 0x10U;
    huart->Instance->CR3 = USART_CR3_DMAT | USART_CR3_DMAR;

    EXPECT_TRUE(uart.abort_and_recover());
    EXPECT_EQ(uart.get_error_count(), 0U);
    EXPECT_TRUE(uart.was_aborted());
    EXPECT_EQ(ST_LIB::MockedHAL::uart_get_call_count(ST_LIB::MockedHAL::UARTOperation::DeInit), 0U);
    EXPECT_EQ(ST_LIB::MockedHAL::uart_get_last_gstate_at_init(), HAL_UART_STATE_READY);
    EXPECT_EQ(huart->Instance->CR1, 0U);
    EXPECT_EQ(huart->Instance->CR2, 0U);
    EXPECT_EQ(huart->Instance->CR3, 0U);
    EXPECT_EQ(huart->Instance->ICR, 0xFFFFFFFFU);
}

TEST_F(UART2Test, IrqHandlerDispatchesAndPanicsWhenInstanceIsNull) {
    init_uart9();
    auto* huart = ST_LIB::MockedHAL::uart_get_last_handle();
    ASSERT_NE(huart, nullptr);

    const auto before =
        ST_LIB::MockedHAL::uart_get_call_count(ST_LIB::MockedHAL::UARTOperation::IRQHandler);
    UART9_IRQHandler();
    EXPECT_EQ(
        ST_LIB::MockedHAL::uart_get_call_count(ST_LIB::MockedHAL::UARTOperation::IRQHandler),
        before + 1U
    );
    EXPECT_EQ(ST_LIB::MockedHAL::uart_get_last_handle(), huart);

    // Uninitialized peripheral IRQ must PANIC cleanly
    ST_LIB::TestPanicReporter::set_fail_on_error(false);
    USART1_IRQHandler();
    EXPECT_EQ(ST_LIB::TestPanicReporter::call_count, 1);
}
