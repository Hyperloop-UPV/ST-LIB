/*
 * UARTConfig.hpp
 *
 *  Created on: 8 nov. 2026
 *      Author: Gabriel
 */

#ifndef UARTCONFIG_HPP
#define UARTCONFIG_HPP

#include "C++Utilities/CppImports.hpp"
#include "ErrorHandler/ErrorHandler.hpp"

namespace ST_LIB {

struct UARTConfigTypes {

    // Common baudrates
    enum class BaudRate : uint32_t {
        BAUD_4800 = 4800,
        BAUD_9600 = 9600,
        BAUD_19200 = 19200,
        BAUD_38400 = 38400,
        BAUD_57600 = 57600,
        BAUD_115200 = 115200,
        BAUD_230400 = 230400,
        BAUD_460800 = 460800,
        BAUD_921600 = 921600
    };

    enum class WordLength : uint8_t  {
        SIZE_7BIT = 2,
        SIZE_8BIT = 0,
        SIZE_9BIT = 1
    };

    enum class StopBits : uint8_t  { STOP_1, STOP_2 };

    enum class Parity : uint8_t  { NONE, EVEN, ODD };

    enum class Mode : uint8_t  { TX, RX, TX_RX };

    enum class Oversampling : uint8_t  { 
        OVERSAMPLING_8,
        OVERSAMPLING_16
    };

    struct UARTConfig
    {
        BaudRate baud_rate = BaudRate::BAUD_9600;
        WordLength word_length = WordLength::SIZE_8BIT;
        StopBits stop_bits = StopBits::STOP_1;
        Parity parity = Parity::NONE;
        Mode mode = Mode::TX_RX;

        constexpr UARTConfig() = default;

        constexpr void validate() const {
            
        }

    };
    
    static constexpr uint32_t translate_baud_rate(BaudRate baud) {
        return 0;
    }

    static constexpr uint32_t translate_word_length(WordLength length) {
        return 0;
    }

    static constexpr uint32_t translate_stop_bits(StopBits stop) {
        return 0;
    }

    static constexpr uint32_t translate_parity(Parity parity) {
        return 0;
    }

    static constexpr uint32_t translate_mode(Mode mode) {
        return 0;
    }
    
};

} // namespace ST_LIB

#endif // UARTCONFIG_HPP
