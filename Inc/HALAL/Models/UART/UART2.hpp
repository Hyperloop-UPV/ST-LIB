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

#include <string_view>

// Forward declaration of IRQ handlers and HAL callbacks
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

struct UARTDomain {

    // Translation to start of the control registers
    enum class UARTPeripheral : uintptr_t {
        usart1 = USART1_BASE,
        usart2 = USART2_BASE,
        usart3 = USART3_BASE,
        usart6 = USART6_BASE,
        usart10 = USART10_BASE,
        uart4 = UART4_BASE,
        uart5 = UART5_BASE,
        uart7 = UART7_BASE,
        uart8 = UART8_BASE,
        uart9 = UART9_BASE,
    };

    using enum UARTDomain::UARTPeripheral;
    using AF = GPIODomain::AlternateFunction;
    using enum GPIODomain::AlternateFunction;
    using Pin = GPIODomain::Pin;

    struct UartPinMap {
        UARTPeripheral peripheral;
        Pin pin;
        AF af;
    };

    /**
     * @brief Alternate Function pin mappings look-up table
     */
    static constexpr std::array uart_pin_mappings{
        // =========================================================================
        // USART1 (APB2) - TX/RX
        // =========================================================================
        UartPinMap{usart1, PA9, AF7},
        UartPinMap{usart1, PA10, AF7},
        UartPinMap{usart1, PB6, AF7},
        UartPinMap{usart1, PB7, AF7},
        UartPinMap{usart1, PB14, AF4},
        UartPinMap{usart1, PB15, AF4},

        // =========================================================================
        // USART2 (APB1) - TX/RX
        // =========================================================================
        UartPinMap{usart2, PA2, AF7},
        UartPinMap{usart2, PA3, AF7},
        UartPinMap{usart2, PD5, AF7},
        UartPinMap{usart2, PD6, AF7},

        // =========================================================================
        // USART3 (APB1) - TX/RX
        // =========================================================================
        UartPinMap{usart3, PB10, AF7},
        UartPinMap{usart3, PB11, AF7},
        UartPinMap{usart3, PC10, AF7},
        UartPinMap{usart3, PC11, AF7},
        UartPinMap{usart3, PD8, AF7},
        UartPinMap{usart3, PD9, AF7},

        // =========================================================================
        // UART4 (APB1) - TX/RX
        // =========================================================================
        UartPinMap{uart4, PA0, AF8},
        UartPinMap{uart4, PA1, AF8},
        UartPinMap{uart4, PA12, AF6},
        UartPinMap{uart4, PA11, AF6},
        UartPinMap{uart4, PB9, AF8},
        UartPinMap{uart4, PB8, AF8},
        UartPinMap{uart4, PC10, AF8},
        UartPinMap{uart4, PC11, AF8},
        UartPinMap{uart4, PD1, AF8},
        UartPinMap{uart4, PD0, AF8},

        // =========================================================================
        // UART5 (APB1) - TX/RX
        // =========================================================================
        UartPinMap{uart5, PB6, AF14},
        UartPinMap{uart5, PB5, AF14},
        UartPinMap{uart5, PB13, AF14},
        UartPinMap{uart5, PB12, AF14},
        UartPinMap{uart5, PC12, AF8},
        UartPinMap{uart5, PD2, AF8},

        // =========================================================================
        // USART6 (APB2) - TX/RX
        // =========================================================================
        UartPinMap{usart6, PC6, AF7},
        UartPinMap{usart6, PC7, AF7},
        UartPinMap{usart6, PG14, AF7},
        UartPinMap{usart6, PG9, AF7},

        // =========================================================================
        // UART7 (APB1) - TX/RX
        // =========================================================================
        UartPinMap{uart7, PA15, AF11},
        UartPinMap{uart7, PA8, AF11},
        UartPinMap{uart7, PB4, AF11},
        UartPinMap{uart7, PB3, AF11},
        UartPinMap{uart7, PE8, AF7},
        UartPinMap{uart7, PE7, AF7},
        UartPinMap{uart7, PF7, AF7},
        UartPinMap{uart7, PF6, AF7},

        // =========================================================================
        // UART8 (APB1) - TX/RX
        // =========================================================================
        UartPinMap{uart8, PE1, AF8},
        UartPinMap{uart8, PE0, AF8},

        // =========================================================================
        // UART9 (APB2) - TX/RX
        // =========================================================================
        UartPinMap{uart9, PD15, AF11},
        UartPinMap{uart9, PD14, AF11},
        UartPinMap{uart9, PG1, AF11},
        UartPinMap{uart9, PG0, AF11},

        // =========================================================================
        // USART10 (APB2) - TX/RX
        // =========================================================================
        UartPinMap{usart10, PE3, AF11},
        UartPinMap{usart10, PE2, AF11},
        UartPinMap{usart10, PG12, AF4},
        UartPinMap{usart10, PG11, AF4}
    };

    /**
     * @brief Checks and validates the Alternate Functions for a given pin and uart
     */
    static consteval AF get_af(const Pin& pin, UARTPeripheral peripheral) {
        for (const auto& entry : uart_pin_mappings) {
            if (entry.peripheral == peripheral && entry.pin == pin) {
                return entry.af;
            }
        }

        compile_error("Selected pin is not valid for the specified UART peripheral");
        return NO_AF;
    }

    using UARTConfig = UARTConfigTypes::UARTConfig;

    struct Entry {
        UARTPeripheral peripheral;
        std::size_t tx_gpio_idx;
        std::size_t rx_gpio_idx;
        std::optional<std::size_t> dma_rx_idx{std::nullopt};
        std::optional<std::size_t> dma_tx_idx{std::nullopt};
        UARTConfig config;
    };

    struct Config {
        UARTPeripheral peripheral;
        std::size_t tx_gpio_idx;
        std::size_t rx_gpio_idx;
        std::optional<std::size_t> dma_rx_idx;
        std::optional<std::size_t> dma_tx_idx;
        UARTConfig config;
    };

    /**
     * @brief Helper to configure GPIO for UART
     */
    static consteval GPIODomain::GPIO make_gpio(const Pin& pin, UARTPeripheral peripheral) {
        return GPIODomain::GPIO(
            pin,
            GPIODomain::OperationMode::ALT_PP, // TX needs fast transitions
            GPIODomain::Pull::Up, // UART protocol specifies HIGH when there is no transmission
            GPIODomain::Speed::VeryHigh, // Needed for high baudrates to avoid distorted waves
            get_af(pin, peripheral)
        );
    }

    /**
     * @brief Helper to translate UARTPeripheral to its DMADomain::Peripheral
     */
    static consteval DMADomain::Peripheral dma_peripheral(UARTPeripheral peripheral) {
        switch (peripheral) {
        case usart1:
            return DMADomain::Peripheral::usart1;
        case usart2:
            return DMADomain::Peripheral::usart2;
        case usart3:
            return DMADomain::Peripheral::usart3;
        case uart4:
            return DMADomain::Peripheral::uart4;
        case uart5:
            return DMADomain::Peripheral::uart5;
        case usart6:
            return DMADomain::Peripheral::usart6;
        case uart7:
            return DMADomain::Peripheral::uart7;
        case uart8:
            return DMADomain::Peripheral::uart8;
        case uart9:
            return DMADomain::Peripheral::uart9;
        case usart10:
            return DMADomain::Peripheral::usart10;
        default:
            return DMADomain::Peripheral::none;
        }
    }

    /**
     * @brief Request object
     */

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

        /**
         * @brief Compile time constructor. Checks pins and configs.
         */
        consteval Device(
            UARTPeripheral periph,
            GPIODomain::Pin tx,
            GPIODomain::Pin rx,
            UARTConfig conf = UARTConfig{}
        )
            : peripheral{periph}, config{conf}, tx_gpio(make_gpio(tx, periph)),
              rx_gpio(make_gpio(rx, periph)), dma_rx_tx(dma_peripheral(periph)) {
            config.validate();
        }

        /**
         * @brief Writtes GPIOs, optional DMAs and UART to Board context.
         */
        template <class Ctx> consteval std::size_t inscribe(Ctx& ctx) const {
            Entry e;
            e.peripheral = peripheral;

            e.tx_gpio_idx = tx_gpio.inscribe(ctx);
            e.rx_gpio_idx = rx_gpio.inscribe(ctx);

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

    /**
     * @brief Helper to get UART index.
     */
    static constexpr std::size_t get_peripheral_index(UARTPeripheral p) {
        switch (p) {
        case usart1:
            return 0;
        case usart2:
            return 1;
        case usart3:
            return 2;
        case uart4:
            return 3;
        case uart5:
            return 4;
        case usart6:
            return 5;
        case uart7:
            return 6;
        case uart8:
            return 7;
        case uart9:
            return 8;
        case usart10:
            return 9;
        default:
            return 0;
        }
    }

    /**
     * @brief Enables RCC APB bus needed by the given uart.
     */
    static void enable_uart_clock(UARTPeripheral peripheral) {
        switch (peripheral) {
        case usart1:
            __HAL_RCC_USART1_CLK_ENABLE();
            break;
        case usart2:
            __HAL_RCC_USART2_CLK_ENABLE();
            break;
        case usart3:
            __HAL_RCC_USART3_CLK_ENABLE();
            break;
        case uart4:
            __HAL_RCC_UART4_CLK_ENABLE();
            break;
        case uart5:
            __HAL_RCC_UART5_CLK_ENABLE();
            break;
        case usart6:
            __HAL_RCC_USART6_CLK_ENABLE();
            break;
        case uart7:
            __HAL_RCC_UART7_CLK_ENABLE();
            break;
        case uart8:
            __HAL_RCC_UART8_CLK_ENABLE();
            break;
        case uart9:
            __HAL_RCC_UART9_CLK_ENABLE();
            break;
        case usart10:
            __HAL_RCC_USART10_CLK_ENABLE();
            break;
        }
    }

    // Fordward declarations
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
        UART_HandleTypeDef huart;
        USART_TypeDef* instance;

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

    static inline Instance* uart_instances[max_instances];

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

        /**
         * @brief Changes the UART baud rate dynamically at runtime.
         */
        bool set_baud_rate(uint32_t baud) {
            abort();
            uart_instance.huart.Init.BaudRate = baud;
            return check_status(HAL_UART_Init(&uart_instance.huart));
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

    /**
     * @brief Transforms Entry petition into a validated Config
     */
    template <size_t N> static consteval array<Config, N> build(span<const Entry> entries) {
        array<Config, N> cfgs{};
        if (N == 0)
            return cfgs;

        bool used_peripherals[max_instances] = {false};

        for (std::size_t i = 0; i < N; ++i) {
            cfgs[i].peripheral = entries[i].peripheral;
            cfgs[i].tx_gpio_idx = entries[i].tx_gpio_idx;
            cfgs[i].rx_gpio_idx = entries[i].rx_gpio_idx;
            cfgs[i].config = entries[i].config;
            cfgs[i].dma_rx_idx = entries[i].dma_rx_idx;
            cfgs[i].dma_tx_idx = entries[i].dma_tx_idx;

            std::size_t idx = get_peripheral_index(entries[i].peripheral);
            if (used_peripherals[idx]) {
                compile_error("UART peripheral already used");
            }
            used_peripherals[idx] = true;
        }

        return cfgs;
    }

    /**
     * @brief Helper to translate UARTPeripheral to its global interrupt number.
     */
    static constexpr IRQn_Type get_irqn(UARTPeripheral peripheral) {
        switch (peripheral) {
        case usart1:
            return USART1_IRQn;
        case usart2:
            return USART2_IRQn;
        case usart3:
            return USART3_IRQn;
        case uart4:
            return UART4_IRQn;
        case uart5:
            return UART5_IRQn;
        case usart6:
            return USART6_IRQn;
        case uart7:
            return UART7_IRQn;
        case uart8:
            return UART8_IRQn;
        case uart9:
            return UART9_IRQn;
        case usart10:
            return USART10_IRQn;
        default:
            return (IRQn_Type)0;
        }
    }

    /**
     * @brief Run-time object
     */
    template <std::size_t N> struct Init {
        static inline std::array<Instance, N> instances;

        static void
        init(std::span<const Config, N> cfgs, std::span<DMADomain::Instance> dma_peripherals) {
            for (std::size_t i = 0; i < N; ++i) {
                const auto& e = cfgs[i];

                instances[i].instance = reinterpret_cast<USART_TypeDef*>(e.peripheral);
                instances[i].errors = ErrorCounters{};
                instances[i].last_error_code = HAL_UART_ERROR_NONE;
                instances[i].was_aborted = false;
                instances[i].tx_operation_flag = nullptr;
                instances[i].rx_operation_flag = nullptr;
                instances[i].rx_idle_flag = nullptr;
                instances[i].rx_idle_size = nullptr;
                instances[i].rx_idle_callback = nullptr;

                // ENABLE CLOCKS
                enable_uart_clock(e.peripheral);

                // HAL UART PARAMETERS
                auto& huart = instances[i].huart;
                huart.Instance = instances[i].instance;

                // Conditional TX DMA link
                if (e.dma_tx_idx.has_value()) {
                    auto& dma_tx = dma_peripherals[*e.dma_tx_idx];
                    huart.hdmatx = &dma_tx.dma;
                    dma_tx.dma.Parent = &huart;
                    HAL_DMA_Init(huart.hdmatx);
                }

                // Conditional RX DMA link
                if (e.dma_rx_idx.has_value()) {
                    auto& dma_rx = dma_peripherals[*e.dma_rx_idx];
                    huart.hdmarx = &dma_rx.dma;
                    dma_rx.dma.Parent = &huart;
                    HAL_DMA_Init(huart.hdmarx);
                }

                huart.Init.BaudRate = UARTConfigTypes::translate_baud_rate(e.config.baud_rate);
                huart.Init.WordLength =
                    UARTConfigTypes::translate_word_length(e.config.word_length);
                huart.Init.StopBits = UARTConfigTypes::translate_stop_bits(e.config.stop_bits);
                huart.Init.Parity = UARTConfigTypes::translate_parity(e.config.parity);
                huart.Init.Mode = UARTConfigTypes::translate_mode(e.config.mode);
                huart.Init.OverSampling =
                    UARTConfigTypes::translate_oversampling(e.config.oversampling);

                // Hardware flow control (RTS/CTS) not needed
                huart.Init.HwFlowCtl = UART_HWCONTROL_NONE;

                huart.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
                // We use division by 1 in order to achieve all possible baudrates of
                // UARTConfigTypes::BaudRate
                huart.Init.ClockPrescaler = UART_PRESCALER_DIV1;
                // This disables all advanced features: auto-baudrate, TX/RX swap/inversion, etc
                huart.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;

                // INITIALIZE
                if (HAL_UART_Init(&huart) != HAL_OK) {
                    PANIC("Unable to init UART peripheral");
                    return;
                }

                // Initalize interruptions only if dma provided
                if (e.dma_tx_idx.has_value() || e.dma_rx_idx.has_value()) {
                    IRQn_Type irqn = get_irqn(e.peripheral);
                    HAL_NVIC_SetPriority(irqn, 1, 0);
                    HAL_NVIC_EnableIRQ(irqn);
                }

                uart_instances[get_peripheral_index(e.peripheral)] = &instances[i];
            }
        }
    };
};
} // namespace ST_LIB

#endif // UART2_HPP
