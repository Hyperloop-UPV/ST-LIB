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

#include <optional>
#include <string_view>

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

        UARTPeripheral peripheral;
        UARTConfig config;

        GPIODomain::GPIO tx_gpio;
        GPIODomain::GPIO rx_gpio;

        DMADomain::DMA<dma_rx_stream, dma_tx_stream> dma_rx_tx;

        /** @brief Validates UART pins, direction, and configuration at compile time. */
        consteval Device(
            UARTPeripheral periph,
            GPIODomain::Pin tx,
            GPIODomain::Pin rx,
            UARTConfig conf = UARTConfig{}
        )
            : peripheral{periph}, config{conf}, tx_gpio(make_gpio(tx, periph, PinDirection::TX)),
              rx_gpio(make_gpio(rx, periph, PinDirection::RX)), dma_rx_tx(periph.dma) {
            config.validate();
        }

        template <class Ctx> consteval std::size_t inscribe(Ctx& ctx) const {
            Entry e{};
            e.peripheral = peripheral;

            (void)tx_gpio.inscribe(ctx);
            (void)rx_gpio.inscribe(ctx);

            e.config = config;

            if constexpr (dma_rx_stream != DMADomain::Stream::none) {
                e.dma_rx_idx = ctx.template add<DMADomain>(dma_rx_tx.e[0], &dma_rx_tx);
            } else {
                e.dma_rx_idx = std::nullopt;
            }

            if constexpr (dma_tx_stream != DMADomain::Stream::none) {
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

    /**
     * @brief Detailed breakdown of UART hardware and DMA errors.
     */
    struct ErrorCounters {
        uint32_t total{0};            /**< Total error incidences recorded */
        uint32_t parity{0};           /**< Parity errors (PE) */
        uint32_t noise{0};            /**< Noise detection errors (NE / NF) */
        uint32_t framing{0};          /**< Framing errors (FE) */
        uint32_t overrun{0};          /**< Receiver overrun errors (ORE) */
        uint32_t dma{0};              /**< DMA transfer errors */
        uint32_t receiver_timeout{0}; /**< Receiver timeout errors (RTO) */
    };

    /**
     * @brief Run-time UART object.
     */
    struct Instance {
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

        ErrorCounters errors{};
        volatile uint32_t last_error_code{HAL_UART_ERROR_NONE};
        volatile bool was_aborted{false};

        volatile bool* tx_operation_flag{nullptr};
        volatile bool* rx_operation_flag{nullptr};
        volatile bool* rx_idle_flag{nullptr};
        volatile std::size_t* rx_idle_size{nullptr};
        void (*rx_idle_callback)(std::size_t){nullptr};

        struct CircularRxState {
            uint8_t* buffer{nullptr};
            std::size_t capacity{0};
            volatile std::size_t read_index{0};
            volatile uint32_t write_cycles{0};
            volatile uint32_t read_cycles{0};
            volatile bool overrun{false};
            volatile bool is_active{false};
        } circular_rx;

        bool recover(uint32_t error_code = HAL_UART_ERROR_NONE) {
            HAL_UART_Abort(&huart);

            // Record incidence breakdown
            errors.total++;
            last_error_code = error_code;

            if (error_code & HAL_UART_ERROR_PE)
                errors.parity++;
            if (error_code & HAL_UART_ERROR_NE)
                errors.noise++;
            if (error_code & HAL_UART_ERROR_FE)
                errors.framing++;
            if (error_code & HAL_UART_ERROR_ORE)
                errors.overrun++;
            if (error_code & HAL_UART_ERROR_DMA)
                errors.dma++;
            if (error_code & HAL_UART_ERROR_RTO)
                errors.receiver_timeout++;

            was_aborted = true;
            tx_operation_flag = nullptr;
            rx_operation_flag = nullptr;
            rx_idle_flag = nullptr;
            rx_idle_size = nullptr;
            rx_idle_callback = nullptr;
            circular_rx.is_active = false;
            circular_rx.read_index = 0;
            circular_rx.write_cycles = 0;
            circular_rx.read_cycles = 0;

            // Turn off
            auto status = HAL_UART_DeInit(&huart);
            if (status != HAL_OK)
                return false;

            // Turn on again
            status = HAL_UART_Init(&huart);
            if (status != HAL_OK)
                return false;

            return true;
        }
    };

    static inline Instance* uart_instances[max_instances]{};

    /**
     * =========================================
     *          Wrapper, public API
     * =========================================
     */

    template <auto& device_request> struct UARTWrapper {
        UARTWrapper(Instance& instance) : uart_instance{instance} {}

        /**
         * @brief Sends a text string over UART (excluding the \0 terminator).
         *
         * Accepts string literals, std::string_view, std::string, and const char*.
         */
        bool send(std::string_view str, uint32_t timeout_ms = 100) {
            auto status = HAL_UART_Transmit(
                &uart_instance.huart,
                reinterpret_cast<const uint8_t*>(str.data()),
                static_cast<uint16_t>(str.size()),
                timeout_ms
            );
            return check_status(status, true);
        }

        /**
         * @brief Sends a contiguous buffer of bytes over UART.
         */
        bool send(const volatile void* data, std::size_t size, uint32_t timeout_ms = 100) {
            if (data == nullptr || size == 0 || size > std::numeric_limits<uint16_t>::max()) {
                return false;
            }
            auto status = HAL_UART_Transmit(
                &uart_instance.huart,
                reinterpret_cast<const uint8_t*>(const_cast<const void*>(data)),
                static_cast<uint16_t>(size),
                timeout_ms
            );
            return check_status(status, true);
        }

        /**
         * @brief Sends a single trivially copyable variable or struct over UART.
         * @tparam Accepts primitives, POD structs (excluding strings, pointers,
         * and spans).
         */
        template <typename T>
            requires std::is_trivially_copyable_v<std::remove_volatile_t<T>> &&
                     (!std::is_pointer_v<std::remove_cvref_t<T>>) &&
                     (!std::is_null_pointer_v<std::remove_cvref_t<T>>) &&
                     (!std::convertible_to<T, std::string_view>) // Route to first send()
                     && (!requires { std::declval<T>().size_bytes(); })
        bool send(const T& data, uint32_t timeout_ms = 100) {
            using element_type = std::remove_volatile_t<T>;
            auto status = HAL_UART_Transmit(
                &uart_instance.huart,
                reinterpret_cast<const uint8_t*>(const_cast<const element_type*>(&data)),
                static_cast<uint16_t>(sizeof(element_type)), // Calculates size of struct
                timeout_ms
            );
            return check_status(status, true);
        }

        /**
         * @brief Receives a contiguous buffer of bytes over UART.
         */
        bool receive(volatile void* data, std::size_t size, uint32_t timeout_ms = 100) {
            if (data == nullptr || size == 0 || size > std::numeric_limits<uint16_t>::max()) {
                return false;
            }
            auto status = HAL_UART_Receive(
                &uart_instance.huart,
                reinterpret_cast<uint8_t*>(const_cast<void*>(data)),
                static_cast<uint16_t>(size),
                timeout_ms
            );
            return check_status(status, true);
        }

        /**
         * @brief Receives a single trivially copyable variable or struct over UART.
         * @tparam Accepts primitives and POD structs (excluding pointers and spans).
         */
        template <typename T>
            requires std::is_trivially_copyable_v<std::remove_volatile_t<T>> &&
                     (!std::is_const_v<T>) && (!std::is_pointer_v<std::remove_cvref_t<T>>) &&
                     (!std::is_null_pointer_v<std::remove_cvref_t<T>>) &&
                     (!requires { std::declval<T>().size_bytes(); })
        bool receive(T& data, uint32_t timeout_ms = 100) {
            using element_type = std::remove_volatile_t<T>;
            auto status = HAL_UART_Receive(
                &uart_instance.huart,
                reinterpret_cast<uint8_t*>(const_cast<element_type*>(&data)),
                static_cast<uint16_t>(sizeof(element_type)),
                timeout_ms
            );
            return check_status(status, true);
        }

        /**
         * @brief Sends a string over UART using DMA.
         */
        bool send_DMA(std::string_view str, volatile bool* operation_flag = nullptr) {
            if (uart_instance.huart.hdmatx == nullptr) {
                PANIC("send_DMA called but no TX DMA stream was configured");
                return false;
            }

            uart_instance.tx_operation_flag = operation_flag;

            auto status = HAL_UART_Transmit_DMA(
                &uart_instance.huart,
                reinterpret_cast<const uint8_t*>(str.data()),
                static_cast<uint16_t>(str.size())
            );
            return check_status(status);
        }

        /**
         * @brief Sends a contiguous buffer over UART using DMA.
         */
        bool send_DMA(
            const volatile void* data,
            std::size_t size,
            volatile bool* operation_flag = nullptr
        ) {
            if (uart_instance.huart.hdmatx == nullptr) {
                PANIC("send_DMA called but no TX DMA stream was configured");
                return false;
            }
            if (data == nullptr || size == 0 || size > std::numeric_limits<uint16_t>::max()) {
                return false;
            }

            uart_instance.tx_operation_flag = operation_flag;

            auto status = HAL_UART_Transmit_DMA(
                &uart_instance.huart,
                reinterpret_cast<const uint8_t*>(const_cast<const void*>(data)),
                static_cast<uint16_t>(size)
            );
            return check_status(status);
        }

        /**
         * @brief Sends a trivially copyable object over UART using DMA.
         */
        template <typename T>
            requires std::is_trivially_copyable_v<std::remove_volatile_t<T>> &&
                     (!std::is_pointer_v<std::remove_cvref_t<T>>) &&
                     (!std::is_null_pointer_v<std::remove_cvref_t<T>>) &&
                     (!std::convertible_to<T, std::string_view>) // Route to first send_DMA()
                     && (!requires { std::declval<T>().size_bytes(); })
        bool send_DMA(const T& data, volatile bool* operation_flag = nullptr) {
            if (uart_instance.huart.hdmatx == nullptr) {
                PANIC("send_DMA called but no TX DMA stream was configured");
                return false;
            }

            uart_instance.tx_operation_flag = operation_flag;

            using element_type = std::remove_volatile_t<T>;
            auto status = HAL_UART_Transmit_DMA(
                &uart_instance.huart,
                reinterpret_cast<const uint8_t*>(const_cast<const element_type*>(&data)),
                static_cast<uint16_t>(sizeof(element_type))
            );
            return check_status(status);
        }

        /**
         * @brief Receives a contiguous buffer over UART using DMA.
         */
        bool receive_DMA(
            volatile void* data,
            std::size_t size,
            volatile bool* operation_flag = nullptr
        ) {
            if (uart_instance.huart.hdmarx == nullptr) {
                PANIC("receive_DMA called but no RX DMA stream was configured");
                return false;
            }
            if (data == nullptr || size == 0 || size > std::numeric_limits<uint16_t>::max()) {
                return false;
            }
            uart_instance.circular_rx.is_active = false;
            uart_instance.rx_operation_flag = operation_flag;
            auto status = HAL_UART_Receive_DMA(
                &uart_instance.huart,
                reinterpret_cast<uint8_t*>(const_cast<void*>(data)),
                static_cast<uint16_t>(size)
            );
            return check_status(status);
        }

        /**
         * @brief Receives a trivially copyable object over UART using DMA.
         */
        template <typename T>
            requires std::is_trivially_copyable_v<std::remove_volatile_t<T>> &&
                     (!std::is_const_v<T>) && (!std::is_pointer_v<std::remove_cvref_t<T>>) &&
                     (!std::is_null_pointer_v<std::remove_cvref_t<T>>) &&
                     (!requires { std::declval<T>().size_bytes(); })
        bool receive_DMA(T& data, volatile bool* operation_flag = nullptr) {
            using element_type = std::remove_volatile_t<T>;
            if (uart_instance.huart.hdmarx == nullptr) {
                PANIC("receive_DMA called but no RX DMA stream was configured");
                return false;
            }
            uart_instance.circular_rx.is_active = false;
            uart_instance.rx_operation_flag = operation_flag;
            auto status = HAL_UART_Receive_DMA(
                &uart_instance.huart,
                reinterpret_cast<uint8_t*>(const_cast<element_type*>(&data)),
                static_cast<uint16_t>(sizeof(element_type))
            );
            return check_status(status);
        }

        // ===== Receive-To-Idle API =====

        /**
         * @brief Receives a variable-length buffer until an IDLE line event occurs or buffer is
         * full (blocking).
         */
        bool receive_until_idle(
            volatile void* data,
            std::size_t size,
            std::size_t& bytes_received,
            uint32_t timeout_ms = 100
        ) {
            if (data == nullptr || size == 0 || size > std::numeric_limits<uint16_t>::max()) {
                bytes_received = 0;
                return false;
            }
            uint16_t rx_len = 0;
            auto status = HAL_UARTEx_ReceiveToIdle(
                &uart_instance.huart,
                reinterpret_cast<uint8_t*>(const_cast<void*>(data)),
                static_cast<uint16_t>(size),
                &rx_len,
                timeout_ms
            );
            bytes_received = rx_len;
            return check_status(status);
        }

        /**
         * @brief Initiates non-blocking reception using DMA until an IDLE line event occurs or
         * buffer is full.
         */
        bool receive_until_idle_DMA(
            volatile void* data,
            std::size_t size,
            volatile bool* operation_flag = nullptr,
            volatile std::size_t* bytes_received = nullptr
        ) {
            return start_receive_until_idle_DMA(
                data,
                size,
                operation_flag,
                bytes_received,
                nullptr
            );
        }

        /**
         * @brief Initiates non-blocking reception using DMA but with a callback called upon IDLE
         * event or buffer full.
         */
        bool receive_until_idle_DMA(
            volatile void* data,
            std::size_t size,
            void (*callback)(std::size_t bytes_received)
        ) {
            return start_receive_until_idle_DMA(data, size, nullptr, nullptr, callback);
        }

        // ===== Circular DMA Reception API =====

        /**
         * @brief Starts circular DMA reception into a buffer.
                  Buffer MUST reside in non-cached RAM (e.g. .ram_d1_nc).
         */
        bool start_circular_receive(volatile void* buffer, std::size_t size) {
            if (uart_instance.huart.hdmarx == nullptr) {
                PANIC("start_circular_receive called but no RX DMA stream was configured");
                return false;
            }
            if (buffer == nullptr || size == 0 || size > std::numeric_limits<uint16_t>::max()) {
                return false;
            }

            uart_instance.circular_rx.buffer =
                reinterpret_cast<uint8_t*>(const_cast<void*>(buffer));
            uart_instance.circular_rx.capacity = size;
            uart_instance.circular_rx.read_index = 0;
            uart_instance.circular_rx.write_cycles = 0;
            uart_instance.circular_rx.read_cycles = 0;
            uart_instance.circular_rx.overrun = false;
            uart_instance.circular_rx.is_active = true;
            uart_instance.rx_operation_flag = nullptr;

            auto status = HAL_UART_Receive_DMA(
                &uart_instance.huart,
                uart_instance.circular_rx.buffer,
                static_cast<uint16_t>(uart_instance.circular_rx.capacity)
            );
            if (status != HAL_OK) {
                uart_instance.circular_rx.is_active = false;
            }
            return check_status(status);
        }

        /**
         * @brief Checks if circular DMA reception is currently active.
         */
        bool is_circular_rx_active() const { return uart_instance.circular_rx.is_active; }

        /**
         * @brief Checks if the circular RX buffer has experienced an overrun (DMA overwrote unread
         * bytes).
         */
        bool has_circular_overrun() const {
            if (uart_instance.circular_rx.overrun) {
                return true;
            }
            std::size_t cap = uart_instance.circular_rx.capacity;
            if (!uart_instance.circular_rx.is_active || uart_instance.huart.hdmarx == nullptr ||
                cap == 0) {
                return false;
            }
            auto [total_written, total_read] = circular_counters();
            return (total_written > total_read) && ((total_written - total_read) > cap);
        }

        /**
         * @brief Clears the circular RX buffer overrun flag.
         */
        void clear_circular_overrun() { uart_instance.circular_rx.overrun = false; }

        /**
         * @brief Returns the number of unread bytes currently available in the circular buffer.
         */
        std::size_t available() const {
            std::size_t cap = uart_instance.circular_rx.capacity;
            if (!uart_instance.circular_rx.is_active || uart_instance.huart.hdmarx == nullptr ||
                cap == 0) {
                return 0;
            }

            auto [total_written, total_read] = circular_counters();
            if (total_written <= total_read) {
                return 0;
            }

            return static_cast<std::size_t>(std::min<uint64_t>(total_written - total_read, cap));
        }

        /**
         * @brief Reads a single byte from the circular buffer without blocking.
         *
         * @return std::optional<uint8_t> The byte read, or std::nullopt if no bytes available.
         */
        std::optional<uint8_t> read_byte() {
            std::size_t cap = uart_instance.circular_rx.capacity;
            if (!uart_instance.circular_rx.is_active || uart_instance.huart.hdmarx == nullptr ||
                cap == 0) {
                return std::nullopt;
            }

            if (sync_circular_unread() == 0) {
                return std::nullopt;
            }

            uint8_t byte = uart_instance.circular_rx.buffer[uart_instance.circular_rx.read_index];
            advance_circular_read(1);
            return byte;
        }

        /**
         * @brief Clears DMA buffer until size and copies the value into the dest Buffer.
         *
         * @return Number of bytes actually read.
         */
        std::size_t read(volatile void* dest, std::size_t size) {
            std::size_t cap = uart_instance.circular_rx.capacity;
            if (dest == nullptr || size == 0 || !uart_instance.circular_rx.is_active ||
                uart_instance.huart.hdmarx == nullptr || cap == 0) {
                return 0;
            }

            std::size_t avail = sync_circular_unread();
            std::size_t to_read = std::min(avail, size);
            volatile uint8_t* out = reinterpret_cast<volatile uint8_t*>(dest);

            for (std::size_t i = 0; i < to_read; ++i) {
                out[i] = uart_instance.circular_rx.buffer[uart_instance.circular_rx.read_index];
                advance_circular_read(1);
            }

            return to_read;
        }

        /**
         * @brief Peeks at the next byte in the circular buffer without advancing the read pointer.
         */
        std::optional<uint8_t> peek() const {
            std::size_t cap = uart_instance.circular_rx.capacity;
            if (!uart_instance.circular_rx.is_active || uart_instance.huart.hdmarx == nullptr ||
                cap == 0) {
                return std::nullopt;
            }

            auto [total_written, total_read] = circular_counters();
            if (total_written <= total_read) {
                return std::nullopt;
            }

            uint64_t unread = total_written - total_read;
            std::size_t idx = (unread > cap) ? static_cast<std::size_t>((total_written - cap) % cap)
                                             : uart_instance.circular_rx.read_index;
            return uart_instance.circular_rx.buffer[idx];
        }

        /**
         * @brief Stops circular DMA reception.
         */
        bool stop_circular_receive() {
            uart_instance.circular_rx.is_active = false;
            return abort_rx();
        }

        // ===== Control methods =====

        /**
         * @brief Checks if a transmission is in progress.
         */
        bool is_tx_busy() const { return uart_instance.huart.gState != HAL_UART_STATE_READY; }

        /**
         * @brief Checks if a reception is in progress.
         */
        bool is_rx_busy() const { return uart_instance.huart.RxState != HAL_UART_STATE_READY; }

        /**
         * @brief Aborts both transmission and reception.
         */
        bool abort() {
            uart_instance.circular_rx.is_active = false;
            uart_instance.tx_operation_flag = nullptr;
            uart_instance.rx_operation_flag = nullptr;
            uart_instance.rx_idle_flag = nullptr;
            uart_instance.rx_idle_size = nullptr;
            uart_instance.rx_idle_callback = nullptr;
            return HAL_UART_Abort(&uart_instance.huart) == HAL_OK;
        }

        /**
         * @brief Aborts ongoing transmission.
         */
        bool abort_tx() {
            uart_instance.tx_operation_flag = nullptr;
            return HAL_UART_AbortTransmit(&uart_instance.huart) == HAL_OK;
        }

        /**
         * @brief Aborts ongoing reception.
         */
        bool abort_rx() {
            uart_instance.circular_rx.is_active = false;
            uart_instance.rx_operation_flag = nullptr;
            uart_instance.rx_idle_flag = nullptr;
            uart_instance.rx_idle_size = nullptr;
            uart_instance.rx_idle_callback = nullptr;
            return HAL_UART_AbortReceive(&uart_instance.huart) == HAL_OK;
        }

        /**
         * @brief Aborts ongoing operations and resets the peripheral.
         */
        void abort_and_recover() { uart_instance.recover(); }

        /**
         * @brief Checks if an operation was aborted since last reset.
         */
        bool was_aborted() const { return uart_instance.was_aborted; }

        /**
         * @brief Clears the abort flag.
         */
        void clear_abort_flag() { uart_instance.was_aborted = false; }

        /**
         * @brief Gets the total error count for this UART instance.
         */
        uint32_t get_error_count() const { return uart_instance.errors.total; }

        /**
         * @brief Gets the detailed breakdown of error counters.
         */
        const ErrorCounters& get_errors() const { return uart_instance.errors; }

        /**
         * @brief Gets the last raw HAL error code.
         */
        uint32_t get_last_error_code() const { return uart_instance.last_error_code; }

        /**
         * @brief Gets individual hardware error counts.
         */
        uint32_t get_overrun_errors() const { return uart_instance.errors.overrun; }
        uint32_t get_framing_errors() const { return uart_instance.errors.framing; }
        uint32_t get_parity_errors() const { return uart_instance.errors.parity; }
        uint32_t get_noise_errors() const { return uart_instance.errors.noise; }
        uint32_t get_dma_errors() const { return uart_instance.errors.dma; }
        uint32_t get_timeout_errors() const { return uart_instance.errors.receiver_timeout; }

        /**
         * @brief Resets all error counters to zero.
         */
        void reset_errors() {
            uart_instance.errors = ErrorCounters{};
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

        /**
         * @brief Changes the UART baud rate dynamically using strong-typed BaudRate enum.
         */
        bool set_baud_rate(UARTConfigTypes::BaudRate baud) {
            return set_baud_rate(static_cast<uint32_t>(baud));
        }

        /**
         * @brief Gets current configured baud rate in bits per second.
         */
        uint32_t get_baud_rate() const { return uart_instance.huart.Init.BaudRate; }

    private:
        Instance& uart_instance;

        std::pair<uint64_t, uint64_t> circular_counters() const {
            std::size_t cap = uart_instance.circular_rx.capacity;
            uint32_t cycles_before = 0;
            uint32_t cycles_after = 0;
            std::size_t remaining = 0;
            do {
                cycles_before = uart_instance.circular_rx.write_cycles;
                remaining = __HAL_DMA_GET_COUNTER(uart_instance.huart.hdmarx);
                cycles_after = uart_instance.circular_rx.write_cycles;
            } while (cycles_before != cycles_after);

            std::size_t write_idx = (remaining <= cap) ? (cap - remaining) % cap : 0;
            uint64_t total_written = static_cast<uint64_t>(cycles_before) * cap + write_idx;
            uint64_t total_read =
                static_cast<uint64_t>(uart_instance.circular_rx.read_cycles) * cap +
                uart_instance.circular_rx.read_index;
            return {total_written, total_read};
        }

        std::size_t sync_circular_unread() {
            std::size_t cap = uart_instance.circular_rx.capacity;
            auto [total_written, total_read] = circular_counters();
            if (total_written <= total_read) {
                return 0;
            }

            uint64_t unread = total_written - total_read;
            if (unread > cap) {
                uart_instance.circular_rx.overrun = true;
                uint64_t resync_pos = total_written - cap;
                uart_instance.circular_rx.read_cycles = static_cast<uint32_t>(resync_pos / cap);
                uart_instance.circular_rx.read_index = static_cast<std::size_t>(resync_pos % cap);
                return cap;
            }

            return static_cast<std::size_t>(unread);
        }

        void advance_circular_read(std::size_t count) {
            std::size_t cap = uart_instance.circular_rx.capacity;
            std::size_t next_idx = uart_instance.circular_rx.read_index + count;
            if (next_idx >= cap) {
                uart_instance.circular_rx.read_cycles =
                    uart_instance.circular_rx.read_cycles + static_cast<uint32_t>(next_idx / cap);
                next_idx %= cap;
            }
            uart_instance.circular_rx.read_index = next_idx;
        }

        bool start_receive_until_idle_DMA(
            volatile void* data,
            std::size_t size,
            volatile bool* operation_flag,
            volatile std::size_t* bytes_received,
            void (*callback)(std::size_t bytes_received)
        ) {
            if (uart_instance.huart.hdmarx == nullptr) {
                PANIC("receive_until_idle_DMA called but no RX DMA stream was configured");
                return false;
            }
            if (data == nullptr || size == 0 || size > std::numeric_limits<uint16_t>::max()) {
                return false;
            }
            uart_instance.circular_rx.is_active = false;
            uart_instance.rx_operation_flag = nullptr;
            uart_instance.rx_idle_flag = operation_flag;
            uart_instance.rx_idle_size = bytes_received;
            uart_instance.rx_idle_callback = callback;

            auto status = HAL_UARTEx_ReceiveToIdle_DMA(
                &uart_instance.huart,
                reinterpret_cast<uint8_t*>(const_cast<void*>(data)),
                static_cast<uint16_t>(size)
            );
            return check_status(status);
        }

        bool check_status(HAL_StatusTypeDef status, bool allow_timeout = false) {
            if (status == HAL_OK)
                return true;
            if (status == HAL_BUSY)
                return false;
            // If blocksing send/receive time out they dont PANIC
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
                inst.errors = ErrorCounters{};
                inst.last_error_code = HAL_UART_ERROR_NONE;
                inst.was_aborted = false;
                inst.tx_operation_flag = nullptr;
                inst.rx_operation_flag = nullptr;
                inst.rx_idle_flag = nullptr;
                inst.rx_idle_size = nullptr;
                inst.rx_idle_callback = nullptr;

                enable_uart_clock(e.peripheral);

                auto& huart = inst.huart;
                huart.Instance = e.peripheral.regs();

                if (e.dma_tx_idx.has_value()) {
                    auto& dma_tx = dma_peripherals[*e.dma_tx_idx];
                    huart.hdmatx = &dma_tx.dma;
                    dma_tx.dma.Parent = &huart;
                }

                if (e.dma_rx_idx.has_value()) {
                    auto& dma_rx = dma_peripherals[*e.dma_rx_idx];
                    huart.hdmarx = &dma_rx.dma;
                    dma_rx.dma.Parent = &huart;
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
