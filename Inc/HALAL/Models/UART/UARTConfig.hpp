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
#include "hal_wrapper.h"

namespace ST_LIB {

extern void compile_error(const char* msg);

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

    enum class WordLength : uint8_t { SIZE_7BIT, SIZE_8BIT, SIZE_9BIT };

    enum class StopBits : uint8_t { STOP_1, STOP_2 };

    enum class Parity : uint8_t { NONE, EVEN, ODD };

    enum class Mode : uint8_t { TX, RX, TX_RX };

    enum class Oversampling : uint8_t { BITS_8, BITS_16 };

    struct UARTConfig {
        BaudRate baud_rate = BaudRate::BAUD_9600;
        WordLength word_length = WordLength::SIZE_8BIT;
        StopBits stop_bits = StopBits::STOP_1;
        Parity parity = Parity::NONE;
        Mode mode = Mode::TX_RX;
        Oversampling oversampling = Oversampling::BITS_16;

        constexpr UARTConfig() = default;

        constexpr UARTConfig(
            BaudRate baud,
            WordLength wl = WordLength::SIZE_8BIT,
            StopBits sb = StopBits::STOP_1,
            Parity p = Parity::NONE,
            Mode m = Mode::TX_RX,
            Oversampling ov = Oversampling::BITS_16
        )
            : baud_rate(baud), word_length(wl), stop_bits(sb), parity(p), mode(m),
              oversampling(ov) {}

        constexpr void validate() const {
            constexpr uint32_t kDefaultPclkHz = 137'500'000U;
            constexpr uint64_t kMaxDivisor = 256ULL * 0xFFFFULL;

            const uint32_t br = static_cast<uint32_t>(baud_rate);
            const bool over8 = (oversampling == Oversampling::BITS_8);
            const uint32_t max_baud_rate = kDefaultPclkHz / (over8 ? 8U : 16U);
            const uint32_t min_baud_rate =
                static_cast<uint32_t>((over8 ? 2ULL : 1ULL) * kDefaultPclkHz / kMaxDivisor + 1ULL);

            if (br < min_baud_rate || br > max_baud_rate) {
                compile_error("UART BaudRate is outside hardware limits for 137.5 MHz PCLK");
            }
        }
    };

    static constexpr uint32_t translate_baud_rate(BaudRate br) { return static_cast<uint32_t>(br); }

    static constexpr uint32_t translate_word_length(WordLength wl) {
        switch (wl) {
        case WordLength::SIZE_7BIT:
            return UART_WORDLENGTH_7B;
        case WordLength::SIZE_8BIT:
            return UART_WORDLENGTH_8B;
        case WordLength::SIZE_9BIT:
            return UART_WORDLENGTH_9B;
        }
        std::unreachable();
    }

    static constexpr uint32_t translate_stop_bits(StopBits sb) {
        return (sb == StopBits::STOP_1) ? UART_STOPBITS_1 : UART_STOPBITS_2;
    }

    static constexpr uint32_t translate_parity(Parity p) {
        switch (p) {
        case Parity::NONE:
            return UART_PARITY_NONE;
        case Parity::EVEN:
            return UART_PARITY_EVEN;
        case Parity::ODD:
            return UART_PARITY_ODD;
        }
        std::unreachable();
    }

    static constexpr uint32_t translate_mode(Mode m) {
        switch (m) {
        case Mode::RX:
            return UART_MODE_RX;
        case Mode::TX:
            return UART_MODE_TX;
        case Mode::TX_RX:
            return UART_MODE_TX_RX;
        }
        std::unreachable();
    }

    static constexpr uint32_t translate_oversampling(Oversampling ov) {
        switch (ov) {
        case Oversampling::BITS_8:
            return UART_OVERSAMPLING_8;
        case Oversampling::BITS_16:
            return UART_OVERSAMPLING_16;
        }
        std::unreachable();
    }
};

} // namespace ST_LIB

#endif // UARTCONFIG_HPP
