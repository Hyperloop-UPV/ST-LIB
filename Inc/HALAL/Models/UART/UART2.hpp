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
        usart1 = USART1_BASE;
        usart2 = USART2_BASE;
        usart3 = USART3_BASE;
        usart6 = USART6_BASE;
        usart10 = USART10_BASE;
        uart4 = UART4_BASE;
        uart5 = UART5_BASE;
        uart7 = UART7_BASE;
        uart8 = UART8_BASE;
        uart9 = UART9_BASE;
    };

    static consteval GPIODomain::AlternateFunction
    get_af(const GPIODomain::Pin& pin, UARTPeripheral peripheral) {

    }

    struct Entry {

    };

    struct Config {

    };

    template <DMADomain::Stream dma_rx_stream, DMADomain::Stream dma_tx_stream> struct Device {

        template <class Ctx> consteval std::size_t inscribe(Ctx& ctx) const { }
    }

    struct Instance {

    };

    template <std::size_t N> struct Init {

    };
};
} // namespace ST_LIB

#endif // UART2_HPP