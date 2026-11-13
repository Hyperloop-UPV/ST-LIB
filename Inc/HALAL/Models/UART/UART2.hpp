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
        UartPinMap{usart1, PA9,  AF7}, UartPinMap{usart1, PA10, AF7},
        UartPinMap{usart1, PB6,  AF7}, UartPinMap{usart1, PB7,  AF7},
        UartPinMap{usart1, PB14, AF4}, UartPinMap{usart1, PB15, AF4},

        // =========================================================================
        // USART2 (APB1) - TX/RX
        // =========================================================================
        UartPinMap{usart2, PA2,  AF7}, UartPinMap{usart2, PA3,  AF7},
        UartPinMap{usart2, PD5,  AF7}, UartPinMap{usart2, PD6,  AF7},

        // =========================================================================
        // USART3 (APB1) - TX/RX
        // =========================================================================
        UartPinMap{usart3, PB10, AF7}, UartPinMap{usart3, PB11, AF7},
        UartPinMap{usart3, PC10, AF7}, UartPinMap{usart3, PC11, AF7},
        UartPinMap{usart3, PD8,  AF7}, UartPinMap{usart3, PD9,  AF7},

        // =========================================================================
        // UART4 (APB1) - TX/RX
        // =========================================================================
        UartPinMap{uart4,  PA0,  AF8}, UartPinMap{uart4,  PA1,  AF8},
        UartPinMap{uart4,  PA12, AF6}, UartPinMap{uart4,  PA11, AF6},
        UartPinMap{uart4,  PB9,  AF8}, UartPinMap{uart4,  PB8,  AF8},
        UartPinMap{uart4,  PC10, AF8}, UartPinMap{uart4,  PC11, AF8},
        UartPinMap{uart4,  PD1,  AF8}, UartPinMap{uart4,  PD0,  AF8},

        // =========================================================================
        // UART5 (APB1) - TX/RX
        // =========================================================================
        UartPinMap{uart5,  PB6,  AF14}, UartPinMap{uart5,  PB5,  AF14},
        UartPinMap{uart5,  PB13, AF14}, UartPinMap{uart5,  PB12, AF14},
        UartPinMap{uart5,  PC12, AF8},  UartPinMap{uart5,  PD2,  AF8},

        // =========================================================================
        // USART6 (APB2) - TX/RX
        // =========================================================================
        UartPinMap{usart6, PC6,  AF7}, UartPinMap{usart6, PC7,  AF7},
        UartPinMap{usart6, PG14, AF7}, UartPinMap{usart6, PG9,  AF7},

        // =========================================================================
        // UART7 (APB1) - TX/RX
        // =========================================================================
        UartPinMap{uart7,  PA15, AF11}, UartPinMap{uart7,  PA8,  AF11},
        UartPinMap{uart7,  PB4,  AF11}, UartPinMap{uart7,  PB3,  AF11},
        UartPinMap{uart7,  PE8,  AF7},  UartPinMap{uart7,  PE7,  AF7},
        UartPinMap{uart7,  PF7,  AF7},  UartPinMap{uart7,  PF6,  AF7},

        // =========================================================================
        // UART8 (APB1) - TX/RX
        // =========================================================================
        UartPinMap{uart8,  PE1,  AF8}, UartPinMap{uart8,  PE0,  AF8},

        // =========================================================================
        // UART9 (APB2) - TX/RX
        // =========================================================================
        UartPinMap{uart9,  PD15, AF11}, UartPinMap{uart9,  PD14, AF11},
        UartPinMap{uart9,  PG1,  AF11}, UartPinMap{uart9,  PG0,  AF11},

        // =========================================================================
        // USART10 (APB2) - TX/RX
        // =========================================================================
        UartPinMap{usart10, PE3, AF11}, UartPinMap{usart10, PE2, AF11},
        UartPinMap{usart10, PG12, AF4}, UartPinMap{usart10, PG11, AF4}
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
        UARTConfig config;
    };

    struct Config {
        UARTPeripheral peripheral;
        std::size_t tx_gpio_idx;
        std::size_t rx_gpio_idx;
        UARTConfig config;
    };

    /**
     * @brief Helper to configure GPIO for UART
     */
    static consteval GPIODomain::GPIO make_gpio(const Pin& pin, UARTPeripheral peripheral) {
        return GPIODomain::GPIO(
            pin,
            GPIODomain::OperationMode::ALT_PP,      // TX needs fast transitions
            GPIODomain::Pull::Up,                   // UART protocol specifies HIGH when there is no transmission 
            GPIODomain::Speed::VeryHigh,            // Needed for high baudrates to avoid distorted waves
            get_af(pin, peripheral)
        );
    }

    /**
     * @brief Request object
     */
    struct Device {
        using domain = UARTDomain;

        UARTPeripheral peripheral;
        UARTConfig config;

        GPIODomain::GPIO tx_gpio;
        GPIODomain::GPIO rx_gpio;

        /**
         * @brief Compile time constructor. Checks pins and configs.
         */
        consteval Device(
            UARTPeripheral periph,
            GPIODomain::Pin tx,
            GPIODomain::Pin rx,
            UARTConfig conf = UARTConfig{}
        )
            : peripheral{periph},
              config{conf},
              tx_gpio(make_gpio(tx, periph)),
              rx_gpio(make_gpio(rx, periph)) 
        {
            config.validate();
        }

        /**
         * @brief Writtes GPIOs and UART to Board context.
         */
        template <class Ctx> 
        consteval std::size_t inscribe(Ctx& ctx) const {
            Entry e;
            e.peripheral = peripheral;
            
            e.tx_gpio_idx = tx_gpio.inscribe(ctx);
            e.rx_gpio_idx = rx_gpio.inscribe(ctx);
            e.config = config;

            return ctx.template add<UARTDomain>(e, this);
        }
    };

    struct Instance {

    };

    template <std::size_t N> struct Init {

    };
};
} // namespace ST_LIB

#endif // UART2_HPP