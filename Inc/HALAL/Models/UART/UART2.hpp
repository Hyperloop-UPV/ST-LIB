/*
 * UART2.hpp
 *
 *  Created on: 9 nov. 2026
 *      Author: Gabri
 */

#ifndef UART2_HPP
#define UART2_HPP

#include "hal_wrapper.h"
#include "C++Utilities/CppImports.hpp"
#include "HALAL/Models/GPIO.hpp"
#include "HALAL/Models/Pin.hpp"
#include "ErrorHandler/ErrorHandler.hpp"
#include "HALAL/Models/DMA/DMA2.hpp"
#include "HALAL/Models/UART/UARTConfig.hpp"

#include <atomic>
#include <limits>
#include <optional>
#include <string_view>
#include <type_traits>
#include <utility>

extern "C" {
void USART1_IRQHandler(void);
void USART2_IRQHandler(void);
void USART3_IRQHandler(void);
void UART4_IRQHandler(void);
void UART5_IRQHandler(void);
void USART6_IRQHandler(void);
void UART7_IRQHandler(void);
void UART8_IRQHandler(void);
void UART9_IRQHandler(void);
void USART10_IRQHandler(void);

void HAL_UART_TxCpltCallback(UART_HandleTypeDef* huart);
void HAL_UART_RxCpltCallback(UART_HandleTypeDef* huart);
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef* huart, uint16_t Size);
void HAL_UART_ErrorCallback(UART_HandleTypeDef* huart);
}

namespace ST_LIB {
extern void compile_error(const char* msg);

struct UARTDomain;

namespace detail {

enum class UARTAPBBus : uint8_t { APB1, APB2 };

struct UARTPeripheralDescriptor {
    uint8_t index;
    uintptr_t base;
#ifdef SIM_ON
    USART_TypeDef* const* sim_reg;
#endif
    DMADomain::Peripheral dma;
    IRQn_Type irqn;
    UARTAPBBus apb;
    uint32_t rcc_en_bit;

    USART_TypeDef* regs() const {
#ifndef SIM_ON
        return reinterpret_cast<USART_TypeDef*>(base);
#else
        return *sim_reg;
#endif
    }

    constexpr bool operator==(const UARTPeripheralDescriptor&) const = default;

private:
    friend struct ST_LIB::UARTDomain;
    consteval UARTPeripheralDescriptor(
        uint8_t idx,
        uintptr_t reg_base,
#ifdef SIM_ON
        USART_TypeDef* const* sim_reg_ptr,
#endif
        DMADomain::Peripheral dma_periph,
        IRQn_Type irq,
        UARTAPBBus bus,
        uint32_t rcc_bit
    )
        : index{idx}, base{reg_base},
#ifdef SIM_ON
          sim_reg{sim_reg_ptr},
#endif
          dma{dma_periph}, irqn{irq}, apb{bus}, rcc_en_bit{rcc_bit} {
    }
};

template <typename T>
concept uart_scalar_or_struct =
    std::is_trivially_copyable_v<std::remove_volatile_t<T>> &&
    (!std::is_array_v<std::remove_cvref_t<T>>) && (!std::is_pointer_v<std::remove_cvref_t<T>>) &&
    (!std::is_null_pointer_v<std::remove_cvref_t<T>>) &&
    (!requires { std::declval<T>().size_bytes(); });

} // namespace detail

#ifdef SIM_ON
#define STLIB_UART_SIM_REG(reg) , &reg
#else
#define STLIB_UART_SIM_REG(reg)
#endif

struct UARTDomain {
    using APBBus = detail::UARTAPBBus;
    using UARTPeripheral = detail::UARTPeripheralDescriptor;

    static constexpr UARTPeripheral usart1{
        0,
        USART1_BASE STLIB_UART_SIM_REG(USART1),
        DMADomain::Peripheral::usart1,
        USART1_IRQn,
        APBBus::APB2,
        RCC_APB2ENR_USART1EN
    };
    static constexpr UARTPeripheral usart2{
        1,
        USART2_BASE STLIB_UART_SIM_REG(USART2),
        DMADomain::Peripheral::usart2,
        USART2_IRQn,
        APBBus::APB1,
        RCC_APB1LENR_USART2EN
    };
    static constexpr UARTPeripheral usart3{
        2,
        USART3_BASE STLIB_UART_SIM_REG(USART3),
        DMADomain::Peripheral::usart3,
        USART3_IRQn,
        APBBus::APB1,
        RCC_APB1LENR_USART3EN
    };
    static constexpr UARTPeripheral uart4{
        3,
        UART4_BASE STLIB_UART_SIM_REG(UART4),
        DMADomain::Peripheral::uart4,
        UART4_IRQn,
        APBBus::APB1,
        RCC_APB1LENR_UART4EN
    };
    static constexpr UARTPeripheral uart5{
        4,
        UART5_BASE STLIB_UART_SIM_REG(UART5),
        DMADomain::Peripheral::uart5,
        UART5_IRQn,
        APBBus::APB1,
        RCC_APB1LENR_UART5EN
    };
    static constexpr UARTPeripheral usart6{
        5,
        USART6_BASE STLIB_UART_SIM_REG(USART6),
        DMADomain::Peripheral::usart6,
        USART6_IRQn,
        APBBus::APB2,
        RCC_APB2ENR_USART6EN
    };
    static constexpr UARTPeripheral uart7{
        6,
        UART7_BASE STLIB_UART_SIM_REG(UART7),
        DMADomain::Peripheral::uart7,
        UART7_IRQn,
        APBBus::APB1,
        RCC_APB1LENR_UART7EN
    };
    static constexpr UARTPeripheral uart8{
        7,
        UART8_BASE STLIB_UART_SIM_REG(UART8),
        DMADomain::Peripheral::uart8,
        UART8_IRQn,
        APBBus::APB1,
        RCC_APB1LENR_UART8EN
    };
    static constexpr UARTPeripheral uart9{
        8,
        UART9_BASE STLIB_UART_SIM_REG(UART9),
        DMADomain::Peripheral::uart9,
        UART9_IRQn,
        APBBus::APB2,
        RCC_APB2ENR_UART9EN
    };
    static constexpr UARTPeripheral usart10{
        9,
        USART10_BASE STLIB_UART_SIM_REG(USART10),
        DMADomain::Peripheral::usart10,
        USART10_IRQn,
        APBBus::APB2,
        RCC_APB2ENR_USART10EN
    };

#undef STLIB_UART_SIM_REG

    enum class PinDirection : uint8_t { TX, RX };

    using AF = GPIODomain::AlternateFunction;
    using enum GPIODomain::AlternateFunction;
    using Pin = GPIODomain::Pin;

    struct UartPinMap {
        UARTPeripheral peripheral;
        Pin pin;
        PinDirection direction;
        AF af;
    };

    static constexpr std::array uart_pin_mappings{
        UartPinMap{usart1, PA9, PinDirection::TX, AF7},
        UartPinMap{usart1, PA10, PinDirection::RX, AF7},
        UartPinMap{usart1, PB6, PinDirection::TX, AF7},
        UartPinMap{usart1, PB7, PinDirection::RX, AF7},
        UartPinMap{usart1, PB14, PinDirection::TX, AF4},
        UartPinMap{usart1, PB15, PinDirection::RX, AF4},

        UartPinMap{usart2, PA2, PinDirection::TX, AF7},
        UartPinMap{usart2, PA3, PinDirection::RX, AF7},
        UartPinMap{usart2, PD5, PinDirection::TX, AF7},
        UartPinMap{usart2, PD6, PinDirection::RX, AF7},

        UartPinMap{usart3, PB10, PinDirection::TX, AF7},
        UartPinMap{usart3, PB11, PinDirection::RX, AF7},
        UartPinMap{usart3, PC10, PinDirection::TX, AF7},
        UartPinMap{usart3, PC11, PinDirection::RX, AF7},
        UartPinMap{usart3, PD8, PinDirection::TX, AF7},
        UartPinMap{usart3, PD9, PinDirection::RX, AF7},

        UartPinMap{uart4, PA0, PinDirection::TX, AF8},
        UartPinMap{uart4, PA1, PinDirection::RX, AF8},
        UartPinMap{uart4, PA12, PinDirection::TX, AF6},
        UartPinMap{uart4, PA11, PinDirection::RX, AF6},
        UartPinMap{uart4, PB9, PinDirection::TX, AF8},
        UartPinMap{uart4, PB8, PinDirection::RX, AF8},
        UartPinMap{uart4, PC10, PinDirection::TX, AF8},
        UartPinMap{uart4, PC11, PinDirection::RX, AF8},
        UartPinMap{uart4, PD1, PinDirection::TX, AF8},
        UartPinMap{uart4, PD0, PinDirection::RX, AF8},

        UartPinMap{uart5, PB6, PinDirection::TX, AF14},
        UartPinMap{uart5, PB5, PinDirection::RX, AF14},
        UartPinMap{uart5, PB13, PinDirection::TX, AF14},
        UartPinMap{uart5, PB12, PinDirection::RX, AF14},
        UartPinMap{uart5, PC12, PinDirection::TX, AF8},
        UartPinMap{uart5, PD2, PinDirection::RX, AF8},

        UartPinMap{usart6, PC6, PinDirection::TX, AF7},
        UartPinMap{usart6, PC7, PinDirection::RX, AF7},
        UartPinMap{usart6, PG14, PinDirection::TX, AF7},
        UartPinMap{usart6, PG9, PinDirection::RX, AF7},

        UartPinMap{uart7, PA15, PinDirection::TX, AF11},
        UartPinMap{uart7, PA8, PinDirection::RX, AF11},
        UartPinMap{uart7, PB4, PinDirection::TX, AF11},
        UartPinMap{uart7, PB3, PinDirection::RX, AF11},
        UartPinMap{uart7, PE8, PinDirection::TX, AF7},
        UartPinMap{uart7, PE7, PinDirection::RX, AF7},
        UartPinMap{uart7, PF7, PinDirection::TX, AF7},
        UartPinMap{uart7, PF6, PinDirection::RX, AF7},

        UartPinMap{uart8, PE1, PinDirection::TX, AF8},
        UartPinMap{uart8, PE0, PinDirection::RX, AF8},

        UartPinMap{uart9, PD15, PinDirection::TX, AF11},
        UartPinMap{uart9, PD14, PinDirection::RX, AF11},
        UartPinMap{uart9, PG1, PinDirection::TX, AF11},
        UartPinMap{uart9, PG0, PinDirection::RX, AF11},

        UartPinMap{usart10, PE3, PinDirection::TX, AF11},
        UartPinMap{usart10, PE2, PinDirection::RX, AF4},
        UartPinMap{usart10, PG12, PinDirection::TX, AF4},
        UartPinMap{usart10, PG11, PinDirection::RX, AF4},
    };

    static consteval AF get_af(const Pin& pin, UARTPeripheral peripheral, PinDirection direction) {
        for (const auto& entry : uart_pin_mappings) {
            if (entry.peripheral == peripheral && entry.pin == pin &&
                entry.direction == direction) {
                return entry.af;
            }
        }

        compile_error(
            direction == PinDirection::TX
                ? "Selected TX pin is not valid for the specified UART peripheral"
                : "Selected RX pin is not valid for the specified UART peripheral"
        );
        return NO_AF;
    }

    using UARTConfig = UARTConfigTypes::UARTConfig;

    struct Entry {
        UARTPeripheral peripheral{usart1};
        std::optional<std::size_t> dma_rx_idx{std::nullopt};
        std::optional<std::size_t> dma_tx_idx{std::nullopt};
        UARTConfig config{};
    };

    using Config = Entry;

    static consteval GPIODomain::GPIO
    make_gpio(const Pin& pin, UARTPeripheral peripheral, PinDirection direction) {
        return GPIODomain::GPIO(
            pin,
            GPIODomain::OperationMode::ALT_PP,
            GPIODomain::Pull::Up,
            GPIODomain::Speed::VeryHigh,
            get_af(pin, peripheral, direction)
        );
    }

    /** @brief Compile-time UART device declaration with optional RX/TX DMA streams. */
    template <
        DMADomain::Stream dma_rx_stream = DMADomain::Stream::none,
        DMADomain::Stream dma_tx_stream = DMADomain::Stream::none>
    struct Device {
        using domain = UARTDomain;

        static constexpr bool has_rx_dma = (dma_rx_stream != DMADomain::Stream::none);
        static constexpr bool has_tx_dma = (dma_tx_stream != DMADomain::Stream::none);

        UARTPeripheral peripheral;
        UARTConfig config;

        GPIODomain::GPIO tx_gpio;
        GPIODomain::GPIO rx_gpio;

        DMADomain::DMA<dma_rx_stream, dma_tx_stream> dma_rx_tx;

        /** @brief Validates UART pins, direction, DMA mode, and configuration at compile time. */
        consteval Device(
            UARTPeripheral periph,
            GPIODomain::Pin tx,
            GPIODomain::Pin rx,
            UARTConfig conf = UARTConfig{}
        )
            : peripheral{periph}, config{conf}, tx_gpio(make_gpio(tx, periph, PinDirection::TX)),
              rx_gpio(make_gpio(rx, periph, PinDirection::RX)), dma_rx_tx(periph.dma) {
            config.validate();

            if (has_rx_dma && config.mode == UARTConfigTypes::Mode::TX) {
                compile_error("RX DMA stream cannot be configured when UART mode is TX-only");
            }
            if (has_tx_dma && config.mode == UARTConfigTypes::Mode::RX) {
                compile_error("TX DMA stream cannot be configured when UART mode is RX-only");
            }
        }

        template <class Ctx> consteval std::size_t inscribe(Ctx& ctx) const {
            Entry e{};
            e.peripheral = peripheral;

            (void)tx_gpio.inscribe(ctx);
            (void)rx_gpio.inscribe(ctx);

            e.config = config;

            if constexpr (has_rx_dma) {
                e.dma_rx_idx = ctx.template add<DMADomain>(dma_rx_tx.e[0], &dma_rx_tx);
            } else {
                e.dma_rx_idx = std::nullopt;
            }

            if constexpr (has_tx_dma) {
                e.dma_tx_idx = ctx.template add<DMADomain>(dma_rx_tx.e[1], &dma_rx_tx);
            } else {
                e.dma_tx_idx = std::nullopt;
            }

            return ctx.template add<UARTDomain>(e, this);
        }
    };

    static constexpr std::size_t max_instances{10};

    static inline std::optional<uint32_t>
    select_prescaler(APBBus apb, uint32_t baud, uint32_t oversampling) {
        if (baud == 0U) {
            return std::nullopt;
        }

        const uint32_t pclk =
            (apb == APBBus::APB2) ? HAL_RCC_GetPCLK2Freq() : HAL_RCC_GetPCLK1Freq();

        static constexpr std::array<uint16_t, 12> kPrescalerDivs{
            1,
            2,
            4,
            6,
            8,
            10,
            12,
            16,
            32,
            64,
            128,
            256,
        };

        const uint64_t scaled_clk =
            (oversampling == UART_OVERSAMPLING_8) ? (2ULL * pclk) : (1ULL * pclk);

        constexpr uint64_t min_usartdiv = 16;
        constexpr uint64_t max_usartdiv = 0xFFFF;

        for (uint32_t i = 0; i < kPrescalerDivs.size(); ++i) {
            const uint64_t clk_pres = scaled_clk / kPrescalerDivs[i];
            const uint64_t usartdiv = (clk_pres + (baud / 2U)) / baud;

            if (usartdiv < min_usartdiv) {
                return std::nullopt;
            }
            if (usartdiv <= max_usartdiv) {
                return i;
            }
        }

        return std::nullopt;
    }

    static inline void enable_uart_clock(const UARTPeripheral& peripheral) {
        RCC_PeriphCLKInitTypeDef periph_clk_init{};
        if (peripheral.apb == APBBus::APB2) {
            periph_clk_init.PeriphClockSelection = RCC_PERIPHCLK_USART16910;
            periph_clk_init.Usart16ClockSelection = RCC_USART16910CLKSOURCE_D2PCLK2;
        } else {
            periph_clk_init.PeriphClockSelection = RCC_PERIPHCLK_USART234578;
            periph_clk_init.Usart234578ClockSelection = RCC_USART234578CLKSOURCE_D2PCLK1;
        }
        if (HAL_RCCEx_PeriphCLKConfig(&periph_clk_init) != HAL_OK) {
            PANIC("Unable to configure UART kernel clock");
        }

        volatile uint32_t& enr = (peripheral.apb == APBBus::APB2) ? RCC->APB2ENR : RCC->APB1LENR;
        enr = enr | peripheral.rcc_en_bit;
        [[maybe_unused]] volatile uint32_t tmpreg = enr & peripheral.rcc_en_bit;
    }

    template <std::size_t N> struct Init;
    template <auto& device_request> struct UARTWrapper;

    /** @brief Breakdown of UART hardware and DMA error counters. */
    struct ErrorCounters {
        uint32_t total{0};
        uint32_t parity{0};
        uint32_t noise{0};
        uint32_t framing{0};
        uint32_t overrun{0};
        uint32_t dma{0};
        uint32_t receiver_timeout{0};
    };

    struct ScopedIrqLock {
#ifndef SIM_ON
        uint32_t primask;
        ScopedIrqLock() : primask(__get_PRIMASK()) { __disable_irq(); }
        ~ScopedIrqLock() { __set_PRIMASK(primask); }
#else
        ScopedIrqLock() = default;
        ~ScopedIrqLock() = default;
#endif
        ScopedIrqLock(const ScopedIrqLock&) = delete;
        ScopedIrqLock& operator=(const ScopedIrqLock&) = delete;
    };

    struct Instance {
        friend struct UARTDomain;
        template <std::size_t> friend struct Init;
        template <auto&> friend struct UARTWrapper;

        friend void ::USART1_IRQHandler(void);
        friend void ::USART2_IRQHandler(void);
        friend void ::USART3_IRQHandler(void);
        friend void ::UART4_IRQHandler(void);
        friend void ::UART5_IRQHandler(void);
        friend void ::USART6_IRQHandler(void);
        friend void ::UART7_IRQHandler(void);
        friend void ::UART8_IRQHandler(void);
        friend void ::UART9_IRQHandler(void);
        friend void ::USART10_IRQHandler(void);
        friend void ::HAL_UART_TxCpltCallback(UART_HandleTypeDef* huart);
        friend void ::HAL_UART_RxCpltCallback(UART_HandleTypeDef* huart);
        friend void ::HAL_UARTEx_RxEventCallback(UART_HandleTypeDef* huart, uint16_t Size);
        friend void ::HAL_UART_ErrorCallback(UART_HandleTypeDef* huart);

    private:
        UART_HandleTypeDef huart{};
        uint8_t frame_bytes{1};

        struct VolatileErrorCounters {
            volatile uint32_t total{0};
            volatile uint32_t parity{0};
            volatile uint32_t noise{0};
            volatile uint32_t framing{0};
            volatile uint32_t overrun{0};
            volatile uint32_t dma{0};
            volatile uint32_t receiver_timeout{0};

            void reset() {
                total = 0;
                parity = 0;
                noise = 0;
                framing = 0;
                overrun = 0;
                dma = 0;
                receiver_timeout = 0;
            }

            ErrorCounters snapshot() const {
                return {total, parity, noise, framing, overrun, dma, receiver_timeout};
            }
        } errors{};

        volatile uint32_t last_error_code{HAL_UART_ERROR_NONE};
        volatile bool was_aborted{false};

        volatile bool* tx_operation_flag{nullptr};
        volatile bool* rx_operation_flag{nullptr};
        volatile bool* rx_idle_flag{nullptr};
        volatile std::size_t* rx_idle_size{nullptr};
        void (*rx_idle_callback)(std::size_t){nullptr};

        struct CircularRxState {
            volatile uint8_t* buffer{nullptr};
            std::size_t capacity{0};
            volatile std::size_t read_index{0};
            volatile uint32_t write_cycles{0};
            volatile uint32_t read_cycles{0};
            volatile bool buffer_overflow{false};
            volatile bool is_active{false};
        } circular_rx{};

        void clear_rx_state() {
            rx_operation_flag = nullptr;
            rx_idle_flag = nullptr;
            rx_idle_size = nullptr;
            rx_idle_callback = nullptr;
            circular_rx.is_active = false;
            circular_rx.read_index = 0;
            circular_rx.write_cycles = 0;
            circular_rx.read_cycles = 0;
        }

        void handle_error_isr(uint32_t error_code) {
            errors.total = errors.total + 1U;
            last_error_code = error_code;

            if (error_code & HAL_UART_ERROR_PE)
                errors.parity = errors.parity + 1U;
            if (error_code & HAL_UART_ERROR_NE)
                errors.noise = errors.noise + 1U;
            if (error_code & HAL_UART_ERROR_FE)
                errors.framing = errors.framing + 1U;
            if (error_code & HAL_UART_ERROR_ORE)
                errors.overrun = errors.overrun + 1U;
            if (error_code & HAL_UART_ERROR_DMA)
                errors.dma = errors.dma + 1U;
            if (error_code & HAL_UART_ERROR_RTO)
                errors.receiver_timeout = errors.receiver_timeout + 1U;

            was_aborted = true;
            clear_rx_state();

            CLEAR_BIT(huart.Instance->CR3, USART_CR3_DMAR);
            if (huart.hdmarx != nullptr && huart.hdmarx->State == HAL_DMA_STATE_BUSY) {
                huart.hdmarx->XferAbortCallback = nullptr;
                (void)HAL_DMA_Abort_IT(huart.hdmarx);
            }

            if (error_code & HAL_UART_ERROR_DMA) {
                tx_operation_flag = nullptr;
                CLEAR_BIT(huart.Instance->CR3, USART_CR3_DMAT);
                if (huart.hdmatx != nullptr && huart.hdmatx->State == HAL_DMA_STATE_BUSY) {
                    huart.hdmatx->XferAbortCallback = nullptr;
                    (void)HAL_DMA_Abort_IT(huart.hdmatx);
                }
                huart.gState = HAL_UART_STATE_READY;
            }

            __HAL_UART_CLEAR_FLAG(
                &huart,
                UART_CLEAR_OREF | UART_CLEAR_NEF | UART_CLEAR_PEF | UART_CLEAR_FEF | UART_CLEAR_RTOF
            );
            __HAL_UART_SEND_REQ(&huart, UART_RXDATA_FLUSH_REQUEST);
            huart.RxState = HAL_UART_STATE_READY;
            huart.ReceptionType = HAL_UART_RECEPTION_STANDARD;
        }

        bool recover() {
            {
                ScopedIrqLock lock;
                tx_operation_flag = nullptr;
                clear_rx_state();
            }

            (void)HAL_UART_Abort(&huart);
            was_aborted = true;

            __HAL_UART_DISABLE(&huart);
            huart.Instance->CR1 = 0U;
            huart.Instance->CR2 = 0U;
            huart.Instance->CR3 = 0U;
            huart.Instance->ICR = 0xFFFFFFFFU;

            huart.Lock = HAL_UNLOCKED;
            huart.gState = HAL_UART_STATE_READY;
            huart.RxState = HAL_UART_STATE_READY;

            return HAL_UART_Init(&huart) == HAL_OK;
        }
    };

    static inline Instance* uart_instances[max_instances]{};

    static inline void dispatch_irq(std::size_t idx, const char* name) {
        auto* inst = uart_instances[idx];
        if (inst == nullptr) [[unlikely]] {
            PANIC("%s IRQ Handler called but instance is null", name);
            return;
        }
        HAL_UART_IRQHandler(&inst->huart);
    }

    static inline Instance* find_instance(const UART_HandleTypeDef* huart) {
        for (auto* inst : uart_instances) {
            if (inst != nullptr && &inst->huart == huart) {
                return inst;
            }
        }
        return nullptr;
    }

    template <auto& device_request> struct UARTWrapper {
        static constexpr bool has_rx_dma = device_request.has_rx_dma;
        static constexpr bool has_tx_dma = device_request.has_tx_dma;
        static constexpr bool is_9bit_no_parity =
            (device_request.config.word_length == UARTConfigTypes::WordLength::SIZE_9BIT) &&
            (device_request.config.parity == UARTConfigTypes::Parity::NONE);
        static constexpr std::size_t frame_bytes = is_9bit_no_parity ? 2U : 1U;
        static constexpr std::size_t max_transfer_bytes =
            static_cast<std::size_t>(std::numeric_limits<uint16_t>::max()) * frame_bytes;

        UARTWrapper(Instance& instance) : uart_instance{instance} {}

        bool send(std::nullptr_t, uint32_t = 100) = delete;
        bool send_DMA(std::nullptr_t, volatile bool* = nullptr) = delete;
        template <typename T, std::size_t N>
            requires std::same_as<T, const char>
        bool send(T (&)[N], std::size_t) = delete;

        /** @brief Sends a string_view or std::string over UART (blocking). */
        template <typename StrT>
            requires(!is_9bit_no_parity) && (!std::is_pointer_v<std::remove_cvref_t<StrT>>) &&
                    (!std::is_array_v<std::remove_cvref_t<StrT>>) &&
                    std::convertible_to<const StrT&, std::string_view>
        bool send(const StrT& str, uint32_t timeout_ms = 100) {
            const std::string_view sv{str};
            if (!validate_transfer_size(sv.size())) {
                return false;
            }
            auto status = HAL_UART_Transmit(
                &uart_instance.huart,
                reinterpret_cast<const uint8_t*>(sv.data()),
                static_cast<uint16_t>(sv.size()),
                timeout_ms
            );
            return check_status(status, true);
        }

        /** @brief Sends a null-terminated C-string over UART with default 100 ms timeout. */
        bool send(const char* str)
            requires(!is_9bit_no_parity)
        {
            if (str == nullptr) {
                PANIC("UART send C-string pointer is null");
                return false;
            }
            return send(std::string_view(str), 100U);
        }

        /** @brief Sends a contiguous byte buffer over UART (blocking). */
        bool send(const volatile void* data, std::size_t size, uint32_t timeout_ms = 100) {
            if (!validate_transfer_size(size)) {
                return false;
            }
            auto status = HAL_UART_Transmit(
                &uart_instance.huart,
                reinterpret_cast<const uint8_t*>(const_cast<const void*>(data)),
                static_cast<uint16_t>(size / frame_bytes),
                timeout_ms
            );
            return check_status(status, true);
        }

        /** @brief Sends a trivially copyable value or struct over UART (blocking). */
        template <typename T>
            requires detail::uart_scalar_or_struct<T> && (!std::convertible_to<T, std::string_view>)
        bool send(const T& data, uint32_t timeout_ms = 100) {
            using element_type = std::remove_volatile_t<T>;
            validate_type_size<element_type>();
            auto status = HAL_UART_Transmit(
                &uart_instance.huart,
                reinterpret_cast<const uint8_t*>(const_cast<const element_type*>(&data)),
                static_cast<uint16_t>(sizeof(element_type) / frame_bytes),
                timeout_ms
            );
            return check_status(status, true);
        }

        /** @brief Receives a contiguous byte buffer over UART (blocking). */
        bool receive(volatile void* data, std::size_t size, uint32_t timeout_ms = 100) {
            if (!validate_transfer_size(size)) {
                return false;
            }
            auto status = HAL_UART_Receive(
                &uart_instance.huart,
                reinterpret_cast<uint8_t*>(const_cast<void*>(data)),
                static_cast<uint16_t>(size / frame_bytes),
                timeout_ms
            );
            return check_status(status, true);
        }

        /** @brief Receives a trivially copyable value or struct over UART (blocking). */
        template <typename T>
            requires detail::uart_scalar_or_struct<T> && (!std::is_const_v<T>)
        bool receive(T& data, uint32_t timeout_ms = 100) {
            using element_type = std::remove_volatile_t<T>;
            validate_type_size<element_type>();
            auto status = HAL_UART_Receive(
                &uart_instance.huart,
                reinterpret_cast<uint8_t*>(const_cast<element_type*>(&data)),
                static_cast<uint16_t>(sizeof(element_type) / frame_bytes),
                timeout_ms
            );
            return check_status(status, true);
        }

        /** @brief Sends a string via DMA (DMA-accessible memory, not DTCMRAM). */
        bool send_DMA(std::string_view str, volatile bool* operation_flag = nullptr)
            requires(has_tx_dma && !is_9bit_no_parity)
        {
            if (!validate_transfer_size(str.size())) {
                return false;
            }
            return start_transmit_dma(
                str.data(),
                static_cast<uint16_t>(str.size()),
                operation_flag
            );
        }

        /** @brief Sends a buffer via DMA (DMA-accessible memory, not DTCMRAM). */
        bool send_DMA(
            const volatile void* data,
            std::size_t size,
            volatile bool* operation_flag = nullptr
        )
            requires(has_tx_dma)
        {
            if (!validate_transfer_size(size)) {
                return false;
            }
            return start_transmit_dma(
                const_cast<const void*>(data),
                static_cast<uint16_t>(size / frame_bytes),
                operation_flag
            );
        }

        template <typename T>
        bool send_DMA(const T&& data, volatile bool* operation_flag = nullptr) = delete;

        /** @brief Sends a trivially copyable lvalue via DMA (not DTCMRAM). */
        template <typename T>
            requires has_tx_dma && detail::uart_scalar_or_struct<T> &&
                     (!std::convertible_to<T, std::string_view>)
        bool send_DMA(const T& data, volatile bool* operation_flag = nullptr) {
            using element_type = std::remove_volatile_t<T>;
            validate_type_size<element_type>();
            return start_transmit_dma(
                const_cast<const element_type*>(&data),
                static_cast<uint16_t>(sizeof(element_type) / frame_bytes),
                operation_flag
            );
        }

        /** @brief Receives a buffer via Normal-mode DMA (DMA-accessible memory). */
        bool
        receive_DMA(volatile void* data, std::size_t size, volatile bool* operation_flag = nullptr)
            requires(has_rx_dma)
        {
            if (!validate_transfer_size(size)) {
                return false;
            }
            return start_receive_dma(
                const_cast<void*>(data),
                static_cast<uint16_t>(size / frame_bytes),
                operation_flag
            );
        }

        /** @brief Receives a trivially copyable lvalue via Normal-mode DMA. */
        template <typename T>
            requires has_rx_dma && detail::uart_scalar_or_struct<T> && (!std::is_const_v<T>)
        bool receive_DMA(T& data, volatile bool* operation_flag = nullptr) {
            using element_type = std::remove_volatile_t<T>;
            validate_type_size<element_type>();
            return start_receive_dma(
                const_cast<element_type*>(&data),
                static_cast<uint16_t>(sizeof(element_type) / frame_bytes),
                operation_flag
            );
        }

        /** @brief Receives until an IDLE line event or buffer full (blocking). */
        bool receive_until_idle(
            volatile void* data,
            std::size_t size,
            std::size_t& bytes_received,
            uint32_t timeout_ms = 100
        ) {
            bytes_received = 0;
            if (!validate_transfer_size(size)) {
                return false;
            }
            uint16_t rx_len = 0;
            auto status = HAL_UARTEx_ReceiveToIdle(
                &uart_instance.huart,
                reinterpret_cast<uint8_t*>(const_cast<void*>(data)),
                static_cast<uint16_t>(size / frame_bytes),
                &rx_len,
                timeout_ms
            );
            bytes_received = static_cast<std::size_t>(rx_len) * frame_bytes;
            return check_status(status, true);
        }

        /** @brief Receives via Normal-mode DMA until IDLE or buffer full (flag/size output). */
        bool receive_until_idle_DMA(
            volatile void* data,
            std::size_t size,
            volatile bool* operation_flag = nullptr,
            volatile std::size_t* bytes_received = nullptr
        )
            requires(has_rx_dma)
        {
            return start_receive_until_idle_DMA(
                data,
                size,
                operation_flag,
                bytes_received,
                nullptr
            );
        }

        /** @brief Receives via Normal-mode DMA until IDLE or buffer full, invoking callback. */
        template <typename CallbackT>
            requires has_rx_dma && (!std::is_null_pointer_v<std::remove_cvref_t<CallbackT>>) &&
                     std::convertible_to<CallbackT, void (*)(std::size_t)>
        bool receive_until_idle_DMA(volatile void* data, std::size_t size, CallbackT callback) {
            void (*cb_ptr)(std::size_t) = callback;
            return start_receive_until_idle_DMA(data, size, nullptr, nullptr, cb_ptr);
        }

        /** @brief Starts circular DMA RX into a non-cached ring buffer (e.g. D1_NC_BSS). */
        bool start_circular_receive(volatile void* buffer, std::size_t size)
            requires(has_rx_dma && !is_9bit_no_parity)
        {
            if (!validate_transfer_size(size) || is_rx_busy() ||
                !ensure_rx_dma_mode(DMA_CIRCULAR)) {
                return false;
            }

            clear_stale_rx_errors();
            uart_instance.circular_rx.buffer = reinterpret_cast<volatile uint8_t*>(buffer);
            uart_instance.circular_rx.capacity = size;
            uart_instance.circular_rx.read_index = 0;
            uart_instance.circular_rx.write_cycles = 0;
            uart_instance.circular_rx.read_cycles = 0;
            uart_instance.circular_rx.buffer_overflow = false;
            uart_instance.circular_rx.is_active = true;
            uart_instance.rx_operation_flag = nullptr;

            auto status = HAL_UART_Receive_DMA(
                &uart_instance.huart,
                reinterpret_cast<uint8_t*>(const_cast<void*>(buffer)),
                static_cast<uint16_t>(size)
            );
            if (status == HAL_OK) {
                disable_dma_ht_it(uart_instance.huart.hdmarx);
            } else {
                uart_instance.circular_rx.is_active = false;
                uart_instance.circular_rx.buffer = nullptr;
                uart_instance.circular_rx.capacity = 0;
                if (status != HAL_BUSY) {
                    CLEAR_BIT(uart_instance.huart.Instance->CR3, USART_CR3_DMAR);
                }
            }
            return check_status(status);
        }

        /** @brief Returns whether circular DMA reception is active. */
        bool is_circular_rx_active() const
            requires(has_rx_dma)
        {
            return uart_instance.circular_rx.is_active;
        }

        /** @brief Returns true if unread bytes were overwritten in the circular buffer. */
        bool has_circular_buffer_overflow() const
            requires(has_rx_dma && !is_9bit_no_parity)
        {
            if (uart_instance.circular_rx.buffer_overflow) {
                return true;
            }
            if (!uart_instance.circular_rx.is_active) {
                return false;
            }
            return circular_snapshot().unread >
                   static_cast<int64_t>(uart_instance.circular_rx.capacity);
        }

        /** @brief Resynchronizes the read cursor if needed and clears the overflow flag. */
        void clear_circular_buffer_overflow()
            requires(has_rx_dma && !is_9bit_no_parity)
        {
            if (uart_instance.circular_rx.is_active) {
                (void)sync_circular_unread();
            }
            uart_instance.circular_rx.buffer_overflow = false;
        }

        /** @brief Returns the number of unread bytes available in the circular buffer. */
        std::size_t available() const
            requires(has_rx_dma && !is_9bit_no_parity)
        {
            if (!uart_instance.circular_rx.is_active) {
                return 0;
            }
            const auto snap = circular_snapshot();
            if (snap.unread <= 0) {
                return 0;
            }
            return static_cast<std::size_t>(std::min<uint64_t>(
                static_cast<uint64_t>(snap.unread),
                uart_instance.circular_rx.capacity
            ));
        }

        /** @brief Reads one byte from the circular buffer without blocking. */
        std::optional<uint8_t> read_byte()
            requires(has_rx_dma && !is_9bit_no_parity)
        {
            if (!uart_instance.circular_rx.is_active || sync_circular_unread() == 0) {
                return std::nullopt;
            }

            std::atomic_signal_fence(std::memory_order_acquire);
            uint8_t byte = uart_instance.circular_rx.buffer[uart_instance.circular_rx.read_index];
            advance_circular_read(1);
            return byte;
        }

        /** @brief Reads up to size unread bytes from the circular buffer into dest. */
        std::size_t read(volatile void* dest, std::size_t size)
            requires(has_rx_dma && !is_9bit_no_parity)
        {
            if (size == 0 || !uart_instance.circular_rx.is_active) {
                return 0;
            }
            if (dest == nullptr) {
                PANIC("UART circular read destination is null");
                return 0;
            }

            const std::size_t avail = sync_circular_unread();
            const std::size_t to_read = std::min(avail, size);
            if (to_read == 0) {
                return 0;
            }

            std::atomic_signal_fence(std::memory_order_acquire);
            const std::size_t cap = uart_instance.circular_rx.capacity;
            const std::size_t start = uart_instance.circular_rx.read_index;
            volatile uint8_t* out = reinterpret_cast<volatile uint8_t*>(dest);
            volatile uint8_t* src = uart_instance.circular_rx.buffer;

            const std::size_t first_chunk = std::min(to_read, cap - start);
            for (std::size_t i = 0; i < first_chunk; ++i) {
                out[i] = src[start + i];
            }
            const std::size_t second_chunk = to_read - first_chunk;
            for (std::size_t i = 0; i < second_chunk; ++i) {
                out[first_chunk + i] = src[i];
            }

            advance_circular_read(to_read);
            return to_read;
        }

        /** @brief Returns the next unread circular byte without consuming it. */
        std::optional<uint8_t> peek() const
            requires(has_rx_dma && !is_9bit_no_parity)
        {
            if (!uart_instance.circular_rx.is_active) {
                return std::nullopt;
            }

            const auto snap = circular_snapshot();
            if (snap.unread <= 0) {
                return std::nullopt;
            }

            std::atomic_signal_fence(std::memory_order_acquire);
            const std::size_t cap = uart_instance.circular_rx.capacity;
            const std::size_t idx = (snap.unread > static_cast<int64_t>(cap))
                                        ? snap.write_idx
                                        : uart_instance.circular_rx.read_index;
            return uart_instance.circular_rx.buffer[idx];
        }

        /** @brief Stops circular DMA reception. */
        bool stop_circular_receive()
            requires(has_rx_dma)
        {
            return abort_rx();
        }

        /** @brief Returns true if a transmission is currently active. */
        bool is_tx_busy() const { return uart_instance.huart.gState != HAL_UART_STATE_READY; }

        /** @brief Returns true if a reception is currently active. */
        bool is_rx_busy() const { return uart_instance.huart.RxState != HAL_UART_STATE_READY; }

        /** @brief Aborts active TX and RX transfers. */
        bool abort() {
            {
                ScopedIrqLock lock;
                uart_instance.tx_operation_flag = nullptr;
                uart_instance.clear_rx_state();
            }
            return HAL_UART_Abort(&uart_instance.huart) == HAL_OK;
        }

        /** @brief Aborts active TX transfer. */
        bool abort_tx() {
            {
                ScopedIrqLock lock;
                uart_instance.tx_operation_flag = nullptr;
            }
            return HAL_UART_AbortTransmit(&uart_instance.huart) == HAL_OK;
        }

        /** @brief Aborts active RX transfer. */
        bool abort_rx() {
            {
                ScopedIrqLock lock;
                uart_instance.clear_rx_state();
            }
            return HAL_UART_AbortReceive(&uart_instance.huart) == HAL_OK;
        }

        /** @brief Aborts active transfers and resets the UART peripheral. */
        bool abort_and_recover() { return uart_instance.recover(); }

        /** @brief Returns true if an operation was aborted since last clear. */
        bool was_aborted() const { return uart_instance.was_aborted; }

        /** @brief Clears the abort flag. */
        void clear_abort_flag() { uart_instance.was_aborted = false; }

        /** @brief Returns total recorded UART/DMA errors. */
        uint32_t get_error_count() const { return uart_instance.errors.total; }

        /** @brief Returns a coherent snapshot of all hardware and DMA error counters. */
        ErrorCounters get_errors() const {
            ScopedIrqLock lock;
            return uart_instance.errors.snapshot();
        }

        /** @brief Returns the last raw HAL UART error bitmask. */
        uint32_t get_last_error_code() const { return uart_instance.last_error_code; }

        /** @brief Individual hardware and DMA error counters. */
        uint32_t get_overrun_errors() const { return uart_instance.errors.overrun; }
        uint32_t get_framing_errors() const { return uart_instance.errors.framing; }
        uint32_t get_parity_errors() const { return uart_instance.errors.parity; }
        uint32_t get_noise_errors() const { return uart_instance.errors.noise; }
        uint32_t get_dma_errors() const { return uart_instance.errors.dma; }
        uint32_t get_timeout_errors() const { return uart_instance.errors.receiver_timeout; }

        /** @brief Resets all error counters and last error code atomically. */
        void reset_errors() {
            ScopedIrqLock lock;
            uart_instance.errors.reset();
            uart_instance.last_error_code = HAL_UART_ERROR_NONE;
        }

        /** @brief Changes baud rate dynamically, preserving previous settings on failure. */
        bool set_baud_rate(uint32_t baud) {
            auto presc = select_prescaler(
                device_request.peripheral.apb,
                baud,
                uart_instance.huart.Init.OverSampling
            );
            if (!presc.has_value()) {
                return false;
            }

            const uint32_t prev_baud = uart_instance.huart.Init.BaudRate;
            const uint32_t prev_presc = uart_instance.huart.Init.ClockPrescaler;

            abort();
            uart_instance.huart.Init.BaudRate = baud;
            uart_instance.huart.Init.ClockPrescaler = *presc;

            if (HAL_UART_Init(&uart_instance.huart) != HAL_OK) {
                uart_instance.huart.Init.BaudRate = prev_baud;
                uart_instance.huart.Init.ClockPrescaler = prev_presc;
                uart_instance.huart.gState = HAL_UART_STATE_READY;
                (void)HAL_UART_Init(&uart_instance.huart);
                return false;
            }
            return true;
        }

        /** @brief Changes baud rate dynamically using BaudRate enum. */
        bool set_baud_rate(UARTConfigTypes::BaudRate baud) {
            return set_baud_rate(static_cast<uint32_t>(baud));
        }

        /** @brief Returns the active baud rate in bits per second. */
        uint32_t get_baud_rate() const { return uart_instance.huart.Init.BaudRate; }

    private:
        Instance& uart_instance;

        template <typename T> static consteval void validate_type_size() {
            static_assert(
                sizeof(T) % frame_bytes == 0,
                "UART data size must be a multiple of frame size (2 bytes for 9-bit no-parity)"
            );
            static_assert(
                sizeof(T) <= max_transfer_bytes,
                "UART data size exceeds maximum single transfer length"
            );
        }

        bool validate_transfer_size(std::size_t size) const {
            if (size == 0U) {
                return false;
            }
            if constexpr (frame_bytes > 1U) {
                if (size % frame_bytes != 0U) {
                    PANIC(
                        "UART data size (%u) not aligned to frame size (%u)",
                        static_cast<unsigned>(size),
                        static_cast<unsigned>(frame_bytes)
                    );
                    return false;
                }
            }
            if (size > max_transfer_bytes) {
                PANIC(
                    "UART transfer size (%u) exceeds maximum (%u)",
                    static_cast<unsigned>(size),
                    static_cast<unsigned>(max_transfer_bytes)
                );
                return false;
            }
            return true;
        }

        struct CircularSnapshot {
            int64_t unread{0};
            std::size_t write_idx{0};
            uint32_t write_cycles{0};
        };

        static bool is_dma_tc_flag_set(DMA_HandleTypeDef* hdma) {
            return __HAL_DMA_GET_FLAG(hdma, __HAL_DMA_GET_TC_FLAG_INDEX(hdma)) != 0U;
        }

        CircularSnapshot circular_snapshot() const
            requires(has_rx_dma && !is_9bit_no_parity)
        {
            const std::size_t cap = uart_instance.circular_rx.capacity;
            uint32_t cycles_before = 0;
            uint32_t cycles_after = 0;
            bool tc_before = false;
            bool tc_after = false;
            std::size_t remaining = 0;
            do {
                cycles_before = uart_instance.circular_rx.write_cycles;
                tc_before = is_dma_tc_flag_set(uart_instance.huart.hdmarx);
                remaining = __HAL_DMA_GET_COUNTER(uart_instance.huart.hdmarx);
                tc_after = is_dma_tc_flag_set(uart_instance.huart.hdmarx);
                cycles_after = uart_instance.circular_rx.write_cycles;
            } while (cycles_before != cycles_after || tc_before != tc_after);

            const std::size_t write_idx = (remaining <= cap) ? (cap - remaining) % cap : 0U;
            const uint32_t effective_cycles = tc_before ? (cycles_before + 1U) : cycles_before;

            const uint32_t read_cycles = uart_instance.circular_rx.read_cycles;
            const std::size_t read_idx = uart_instance.circular_rx.read_index;
            const int32_t delta_cycles = static_cast<int32_t>(effective_cycles - read_cycles);
            const int64_t unread = static_cast<int64_t>(delta_cycles) * static_cast<int64_t>(cap) +
                                   static_cast<int64_t>(write_idx) - static_cast<int64_t>(read_idx);

            return CircularSnapshot{
                .unread = unread,
                .write_idx = write_idx,
                .write_cycles = effective_cycles,
            };
        }

        std::size_t sync_circular_unread()
            requires(has_rx_dma && !is_9bit_no_parity)
        {
            const std::size_t cap = uart_instance.circular_rx.capacity;
            const auto snap = circular_snapshot();
            if (snap.unread <= 0) {
                return 0;
            }

            if (snap.unread > static_cast<int64_t>(cap)) {
                uart_instance.circular_rx.buffer_overflow = true;
                uart_instance.circular_rx.read_cycles = snap.write_cycles - 1U;
                uart_instance.circular_rx.read_index = snap.write_idx;
                return cap;
            }

            return static_cast<std::size_t>(snap.unread);
        }

        void advance_circular_read(std::size_t count)
            requires(has_rx_dma && !is_9bit_no_parity)
        {
            std::size_t cap = uart_instance.circular_rx.capacity;
            std::size_t next_idx = uart_instance.circular_rx.read_index + count;
            if (next_idx >= cap) {
                uart_instance.circular_rx.read_cycles =
                    uart_instance.circular_rx.read_cycles + static_cast<uint32_t>(next_idx / cap);
                next_idx %= cap;
            }
            uart_instance.circular_rx.read_index = next_idx;
        }

        static void disable_dma_ht_it(DMA_HandleTypeDef* hdma) {
            auto* stream = static_cast<DMA_Stream_TypeDef*>(hdma->Instance);
            stream->CR = stream->CR & ~DMA_IT_HT;
        }

        void clear_stale_rx_errors() {
            if ((uart_instance.huart.Instance->ISR &
                 (USART_ISR_ORE | USART_ISR_FE | USART_ISR_NE | USART_ISR_PE)) != 0U) {
                __HAL_UART_CLEAR_FLAG(
                    &uart_instance.huart,
                    UART_CLEAR_OREF | UART_CLEAR_NEF | UART_CLEAR_PEF | UART_CLEAR_FEF
                );
                __HAL_UART_SEND_REQ(&uart_instance.huart, UART_RXDATA_FLUSH_REQUEST);
            }
        }

        bool ensure_rx_dma_mode(uint32_t mode)
            requires(has_rx_dma)
        {
            auto* hdmarx = uart_instance.huart.hdmarx;
            if (hdmarx->Init.Mode != mode) {
                hdmarx->Init.Mode = mode;
                if (HAL_DMA_Init(hdmarx) != HAL_OK) {
                    PANIC("Unable to reconfigure UART RX DMA mode");
                    return false;
                }
            }
            return true;
        }

        bool start_transmit_dma(const void* data, uint16_t count, volatile bool* operation_flag)
            requires(has_tx_dma)
        {
            if (is_tx_busy()) {
                return false;
            }
            uart_instance.tx_operation_flag = operation_flag;
            auto status = HAL_UART_Transmit_DMA(
                &uart_instance.huart,
                static_cast<const uint8_t*>(data),
                count
            );
            if (status != HAL_OK) {
                uart_instance.tx_operation_flag = nullptr;
            }
            return check_status(status);
        }

        bool start_receive_dma(void* data, uint16_t count, volatile bool* operation_flag)
            requires(has_rx_dma)
        {
            if (is_rx_busy() || !ensure_rx_dma_mode(DMA_NORMAL)) {
                return false;
            }
            clear_stale_rx_errors();
            uart_instance.rx_operation_flag = operation_flag;
            auto status =
                HAL_UART_Receive_DMA(&uart_instance.huart, static_cast<uint8_t*>(data), count);
            if (status == HAL_OK) {
                disable_dma_ht_it(uart_instance.huart.hdmarx);
            } else {
                uart_instance.rx_operation_flag = nullptr;
                if (status != HAL_BUSY) {
                    CLEAR_BIT(uart_instance.huart.Instance->CR3, USART_CR3_DMAR);
                }
            }
            return check_status(status);
        }

        bool start_receive_until_idle_DMA(
            volatile void* data,
            std::size_t size,
            volatile bool* operation_flag,
            volatile std::size_t* bytes_received,
            void (*callback)(std::size_t bytes_received)
        )
            requires(has_rx_dma)
        {
            if (!validate_transfer_size(size) || is_rx_busy() || !ensure_rx_dma_mode(DMA_NORMAL)) {
                return false;
            }

            clear_stale_rx_errors();
            uart_instance.rx_operation_flag = nullptr;
            uart_instance.rx_idle_flag = operation_flag;
            uart_instance.rx_idle_size = bytes_received;
            uart_instance.rx_idle_callback = callback;

            auto status = HAL_UARTEx_ReceiveToIdle_DMA(
                &uart_instance.huart,
                reinterpret_cast<uint8_t*>(const_cast<void*>(data)),
                static_cast<uint16_t>(size / frame_bytes)
            );
            if (status == HAL_OK) {
                disable_dma_ht_it(uart_instance.huart.hdmarx);
            } else {
                uart_instance.rx_idle_flag = nullptr;
                uart_instance.rx_idle_size = nullptr;
                uart_instance.rx_idle_callback = nullptr;
                if (status != HAL_BUSY) {
                    CLEAR_BIT(uart_instance.huart.Instance->CR3, USART_CR3_DMAR);
                }
            }
            return check_status(status);
        }

        bool check_status(HAL_StatusTypeDef status, bool allow_timeout = false) {
            if (status == HAL_OK)
                return true;
            if (status == HAL_BUSY)
                return false;
            if (allow_timeout && status == HAL_TIMEOUT)
                return false;
            PANIC("UART error status: %u", static_cast<uint8_t>(status));
            return false;
        }
    };

    template <size_t N> static consteval array<Config, N> build(span<const Entry> entries) {
        array<Config, N> cfgs{};
        bool used_peripherals[max_instances] = {false};

        for (std::size_t i = 0; i < N; ++i) {
            cfgs[i] = entries[i];

            std::size_t idx = entries[i].peripheral.index;
            if (used_peripherals[idx]) {
                compile_error("UART peripheral already used");
            }
            used_peripherals[idx] = true;
        }

        return cfgs;
    }

    template <std::size_t N> struct Init {
        static inline std::array<Instance, N> instances{};

        static void
        init(std::span<const Config, N> cfgs, std::span<DMADomain::Instance> dma_peripherals) {
            for (std::size_t i = 0; i < N; ++i) {
                const auto& e = cfgs[i];
                auto& inst = instances[i];

                inst.huart = {};
                inst.errors.reset();
                inst.last_error_code = HAL_UART_ERROR_NONE;
                inst.was_aborted = false;
                inst.tx_operation_flag = nullptr;
                inst.clear_rx_state();
                inst.circular_rx.buffer = nullptr;
                inst.circular_rx.capacity = 0;
                inst.circular_rx.buffer_overflow = false;

                const bool is_9bit_np =
                    (e.config.word_length == UARTConfigTypes::WordLength::SIZE_9BIT) &&
                    (e.config.parity == UARTConfigTypes::Parity::NONE);
                inst.frame_bytes = is_9bit_np ? 2U : 1U;

                enable_uart_clock(e.peripheral);

                auto& huart = inst.huart;
                huart.Instance = e.peripheral.regs();

                auto link_dma = [&](std::optional<std::size_t> idx,
                                    DMA_HandleTypeDef*& slot) -> bool {
                    if (!idx.has_value()) {
                        return true;
                    }
                    auto& dma = dma_peripherals[*idx].dma;
                    slot = &dma;
                    dma.Parent = &huart;
                    if (is_9bit_np) {
                        dma.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
                        dma.Init.MemDataAlignment = DMA_MDATAALIGN_HALFWORD;
                        if (HAL_DMA_Init(slot) != HAL_OK) {
                            PANIC("Unable to init UART DMA for 9-bit mode");
                            return false;
                        }
                    }
                    return true;
                };

                if (!link_dma(e.dma_tx_idx, huart.hdmatx) ||
                    !link_dma(e.dma_rx_idx, huart.hdmarx)) {
                    continue;
                }

                const uint32_t baud = UARTConfigTypes::translate_baud_rate(e.config.baud_rate);
                const uint32_t oversampling =
                    UARTConfigTypes::translate_oversampling(e.config.oversampling);
                const auto presc = select_prescaler(e.peripheral.apb, baud, oversampling);
                if (!presc.has_value()) {
                    PANIC("Unsupported UART baud rate: %lu", static_cast<unsigned long>(baud));
                    continue;
                }

                huart.Init.BaudRate = baud;
                huart.Init.WordLength =
                    UARTConfigTypes::translate_word_length(e.config.word_length);
                huart.Init.StopBits = UARTConfigTypes::translate_stop_bits(e.config.stop_bits);
                huart.Init.Parity = UARTConfigTypes::translate_parity(e.config.parity);
                huart.Init.Mode = UARTConfigTypes::translate_mode(e.config.mode);
                huart.Init.OverSampling = oversampling;
                huart.Init.HwFlowCtl = UART_HWCONTROL_NONE;
                huart.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
                huart.Init.ClockPrescaler = *presc;
                huart.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;

                huart.Lock = HAL_UNLOCKED;
                huart.gState = HAL_UART_STATE_READY;

                if (HAL_UART_Init(&huart) != HAL_OK) {
                    PANIC("Unable to init UART peripheral");
                    continue;
                }

                uart_instances[e.peripheral.index] = &inst;

                if (e.dma_tx_idx.has_value() || e.dma_rx_idx.has_value()) {
                    HAL_NVIC_SetPriority(e.peripheral.irqn, 1, 0);
                    HAL_NVIC_EnableIRQ(e.peripheral.irqn);
                }
            }
        }
    };
};
} // namespace ST_LIB

#endif // UART2_HPP
