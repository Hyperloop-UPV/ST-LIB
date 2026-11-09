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

    enum class UARTPeripheral : uintptr_t {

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