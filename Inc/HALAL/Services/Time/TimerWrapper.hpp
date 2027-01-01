/*
 * TimerWrapper.hpp
 *
 *  Created on: 30 dic. 2025
 *      Author: victor
 */

#pragma once

#include "hal_wrapper.h"

#ifdef HAL_TIM_MODULE_ENABLED

#include "HALAL/Models/TimerDomain/TimerDomain.hpp"
#include "HALAL/Services/InputCapture/InputCapture.hpp"
#include "HALAL/Services/Encoder/Encoder.hpp"
#include "HALAL/Services/PWM/DualPWM.hpp"
#include "HALAL/Services/PWM/PWM.hpp"
#include "HALAL/Models/GPIO.hpp"

#include "ErrorHandler/ErrorHandler.hpp"

#define get_timer_instance(board, timer_type)                                                      \
    ST_LIB::TimerWrapper<timer_type>(&board::instance_of<timer_type>())

namespace ST_LIB {

template <const TimerDomain::Timer& dev> struct TimerWrapper {
    TimerDomain::Instance* instance = nullptr;
    TimerWrapper() = default;
    TimerWrapper(TimerDomain::Instance* inst) : instance(inst) {}

    static constexpr int MAX_pwm_channel_duties = 4;
    float pwm_channel_duties[MAX_pwm_channel_duties] = {0.0f, 0.0f, 0.0f, 0.0f};
    uint32_t pwm_frequency = 0;
    uint32_t freq_min = 0;
    uint32_t freq_max = 0;

    enum CountingMode : uint8_t {
        UP = 0,
        DOWN = 1,
        /* center-aligned = counter counts up and down alternatively */
        /* Output compare interrupt flags of channels configured in output (CCxS=00 in TIMx_CCMRx
           register) are set only when the counter is counting down */
        CENTER_ALIGNED_INTERRUPT_DOWN = 2,
        /* Output compare interrupt flags of channels configured in output (CCxS=00 in TIMx_CCMRx
           register) are set only when the counter is counting up */
        CENTER_ALIGNED_INTERRUPT_UP = 3,
        /* both up and down */
        CENTER_ALIGNED_INTERRUPT_BOTH = 4,
    };

    static constexpr bool is_32bit_instance =
        (dev.e.request == TimerRequest::GeneralPurpose32bit_2 ||
         dev.e.request == TimerRequest::GeneralPurpose32bit_5 ||
         dev.e.request == TimerRequest::GeneralPurpose32bit_23 ||
         dev.e.request == TimerRequest::GeneralPurpose32bit_24 ||
         dev.e.request == TimerRequest::Any32bit);
    /* supports break input */
    static constexpr bool is_break_instance =
        (dev.e.request == TimerRequest::Advanced_1 || dev.e.request == TimerRequest::Advanced_8 ||
         dev.e.request == TimerRequest::GeneralPurpose_15 ||
         dev.e.request == TimerRequest::GeneralPurpose_16 ||
         dev.e.request == TimerRequest::GeneralPurpose_17);

    /* at least 2 capture/compare channels (see IS_TIM_CC2_INSTANCE for macro definition) */
    static constexpr bool is_CC2_instance =
        (dev.e.request == TimerRequest::Advanced_1 ||
         dev.e.request == TimerRequest::GeneralPurpose32bit_2 ||
         dev.e.request == TimerRequest::GeneralPurpose_3 ||
         dev.e.request == TimerRequest::GeneralPurpose_4 ||
         dev.e.request == TimerRequest::GeneralPurpose32bit_5 ||
         dev.e.request == TimerRequest::Advanced_8 ||
         dev.e.request == TimerRequest::SlaveTimer_12 ||
         dev.e.request == TimerRequest::GeneralPurpose_15 ||
         dev.e.request == TimerRequest::GeneralPurpose32bit_23 ||
         dev.e.request == TimerRequest::GeneralPurpose32bit_24);
    /* at least 3 capture/compare channels (see IS_TIM_CC3_INSTANCE for macro definition) */
    static constexpr bool is_CC3_instance =
        (dev.e.request == TimerRequest::Advanced_1 ||
         dev.e.request == TimerRequest::GeneralPurpose32bit_2 ||
         dev.e.request == TimerRequest::GeneralPurpose_3 ||
         dev.e.request == TimerRequest::GeneralPurpose_4 ||
         dev.e.request == TimerRequest::GeneralPurpose32bit_5 ||
         dev.e.request == TimerRequest::Advanced_8 ||
         dev.e.request == TimerRequest::GeneralPurpose32bit_23 ||
         dev.e.request == TimerRequest::GeneralPurpose32bit_24);
    /* at least 4 capture/compare channels (see IS_TIM_CC4_INSTANCE for macro definition) */
    static constexpr bool is_CC4_instance = is_CC3_instance;

    static constexpr bool is_slave_instance =
        (dev.e.request == TimerRequest::Advanced_1 ||
         dev.e.request == TimerRequest::GeneralPurpose32bit_2 ||
         dev.e.request == TimerRequest::GeneralPurpose_3 ||
         dev.e.request == TimerRequest::GeneralPurpose_4 ||
         dev.e.request == TimerRequest::GeneralPurpose32bit_5 ||
         dev.e.request == TimerRequest::Advanced_8 ||
         dev.e.request == TimerRequest::SlaveTimer_12 ||
         dev.e.request == TimerRequest::GeneralPurpose_15 ||
         dev.e.request == TimerRequest::GeneralPurpose32bit_23 ||
         dev.e.request == TimerRequest::GeneralPurpose32bit_24);
    static constexpr bool only_supports_upcounting =
        (dev.e.request == TimerRequest::Basic_6 || dev.e.request == TimerRequest::Basic_7 ||
         dev.e.request == TimerRequest::SlaveTimer_12 ||
         dev.e.request == TimerRequest::SlaveTimer_13 ||
         dev.e.request == TimerRequest::SlaveTimer_14 ||
         dev.e.request == TimerRequest::GeneralPurpose_15 ||
         dev.e.request == TimerRequest::GeneralPurpose_16 ||
         dev.e.request == TimerRequest::GeneralPurpose_17);
    static constexpr bool is_on_APB1 =
        (dev.e.request == TimerRequest::GeneralPurpose32bit_2 ||
         dev.e.request == TimerRequest::GeneralPurpose_3 ||
         dev.e.request == TimerRequest::GeneralPurpose_4 ||
         dev.e.request == TimerRequest::GeneralPurpose32bit_5 ||
         dev.e.request == TimerRequest::Basic_6 || dev.e.request == TimerRequest::Basic_7 ||
         dev.e.request == TimerRequest::SlaveTimer_12 ||
         dev.e.request == TimerRequest::SlaveTimer_13 ||
         dev.e.request == TimerRequest::SlaveTimer_14);

    /* returns if the channel can be negated or not {See TimerDomain get_gpio_af()} */
    static consteval bool is_ccxn_instance(ST_LIB::TimerChannel ch) {
        switch (dev.e.request) {
        case TimerRequest::Advanced_1:
        case TimerRequest::Advanced_8:
            return (ch == TimerChannel::CHANNEL_1) || (ch == TimerChannel::CHANNEL_1_NEGATED) ||
                   (ch == TimerChannel::CHANNEL_2) || (ch == TimerChannel::CHANNEL_2_NEGATED) ||
                   (ch == TimerChannel::CHANNEL_3) || (ch == TimerChannel::CHANNEL_3_NEGATED);

        case TimerRequest::GeneralPurpose_15:
        case TimerRequest::GeneralPurpose_16:
        case TimerRequest::GeneralPurpose_17:
            return (ch == TimerChannel::CHANNEL_1) || (ch == TimerChannel::CHANNEL_1_NEGATED);

        default:
            return false;
        }
    }

private:
    /* This uses ARR set in set_expected_pwm_frequency_range() and only changes PSC
     * If set_expected_pwm_frequency_range() is not called, this always calls the SPEED version of
     * set_pwm_frequency If the frequency is not in range it will also call the SPEED version of
     * set_pwm_frequency
     */
    inline bool set_pwm_frequency_ultrafast(uint32_t frequency) {
        // if not in range fall back to slower version
        if ((frequency > this->freq_max) || (frequency < this->freq_min)) [[unlikely]] {
            return false;
        }

        // we always do rounding here instead of truncation
        // due to accuracy concerns when frequency is close to freq_min
        // I have never in my entire life found worse formatting than this...
        instance->tim->PSC =
            (((this->get_clock_frequency() / (instance->tim->ARR + 1)) + frequency / 2) / frequency
            ) -
            1;

        return true;
    }

public:
    inline uint32_t get_clock_frequency() {
        uint32_t result;
        if constexpr (this->is_on_APB1) {
            result = HAL_RCC_GetPCLK1Freq();
            if ((RCC->D2CFGR & RCC_D2CFGR_D2PPRE1) != RCC_HCLK_DIV1) {
                result *= 2;
            }
        } else {
            result = HAL_RCC_GetPCLK2Freq();
            if ((RCC->D2CFGR & RCC_D2CFGR_D2PPRE2) != RCC_HCLK_DIV1) {
                result *= 2;
            }
        }
        return result;
    }

    template <TimerPin pin>
    inline PWM<dev, pin> get_pwm(
        uint32_t polarity = TIM_OCPOLARITY_HIGH,
        uint32_t negated_polarity = TIM_OCNPOLARITY_HIGH
    ) {
        static_assert(dev.e.pin_count > 0, "Need at least one pin to get a pwm");

        if constexpr (dev.e.pins[0].pin == pin.pin && dev.e.pins[0].channel == pin.channel) {
            if constexpr (dev.e.pins[0].af != TimerAF::PWM) {
                ST_LIB::compile_error("Pin must be configured in TimerDomain as a PWM");
            }
            return PWM<dev, pin>(
                this,
                polarity,
                negated_polarity,
                &pwm_channel_duties
                    [(static_cast<uint8_t>(pin.channel) &
                      ~static_cast<uint8_t>(TimerChannel::CHANNEL_NEGATED_FLAG)) -
                     1],
                &pwm_frequency
            );
        } else if constexpr (dev.e.pin_count > 1 && dev.e.pins[1].pin == pin.pin && dev.e.pins[1].channel == pin.channel) {
            if constexpr (dev.e.pins[1].af != TimerAF::PWM) {
                ST_LIB::compile_error("Pin must be configured in TimerDomain as a PWM");
            }
            return PWM<dev, pin>(
                this,
                polarity,
                negated_polarity,
                &pwm_channel_duties
                    [(static_cast<uint8_t>(pin.channel) &
                      ~static_cast<uint8_t>(TimerChannel::CHANNEL_NEGATED_FLAG)) -
                     1],
                &pwm_frequency
            );
        } else if constexpr (dev.e.pin_count > 2 && dev.e.pins[2].pin == pin.pin && dev.e.pins[2].channel == pin.channel) {
            if constexpr (dev.e.pins[2].af != TimerAF::PWM) {
                ST_LIB::compile_error("Pin must be configured in TimerDomain as a PWM");
            }
            return PWM<dev, pin>(
                this,
                polarity,
                negated_polarity,
                &pwm_channel_duties
                    [(static_cast<uint8_t>(pin.channel) &
                      ~static_cast<uint8_t>(TimerChannel::CHANNEL_NEGATED_FLAG)) -
                     1],
                &pwm_frequency
            );
        } else if constexpr (dev.e.pin_count > 3 && dev.e.pins[3].pin == pin.pin && dev.e.pins[3].channel == pin.channel) {
            if constexpr (dev.e.pins[3].af != TimerAF::PWM) {
                ST_LIB::compile_error("Pin must be configured in TimerDomain as a PWM");
            }
            return PWM<dev, pin>(
                this,
                polarity,
                negated_polarity,
                &pwm_channel_duties
                    [(static_cast<uint8_t>(pin.channel) &
                      ~static_cast<uint8_t>(TimerChannel::CHANNEL_NEGATED_FLAG)) -
                     1],
                &pwm_frequency
            );
        } else if constexpr (dev.e.pin_count > 4 && dev.e.pins[4].pin == pin.pin && dev.e.pins[4].channel == pin.channel) {
            if constexpr (dev.e.pins[4].af != TimerAF::PWM) {
                ST_LIB::compile_error("Pin must be configured in TimerDomain as a PWM");
            }
            return PWM<dev, pin>(
                this,
                polarity,
                negated_polarity,
                &pwm_channel_duties
                    [(static_cast<uint8_t>(pin.channel) &
                      ~static_cast<uint8_t>(TimerChannel::CHANNEL_NEGATED_FLAG)) -
                     1],
                &pwm_frequency
            );
        } else if constexpr (dev.e.pin_count > 5 && dev.e.pins[5].pin == pin.pin && dev.e.pins[5].channel == pin.channel) {
            if constexpr (dev.e.pins[5].af != TimerAF::PWM) {
                ST_LIB::compile_error("Pin must be configured in TimerDomain as a PWM");
            }
            return PWM<dev, pin>(
                this,
                polarity,
                negated_polarity,
                &pwm_channel_duties
                    [(static_cast<uint8_t>(pin.channel) &
                      ~static_cast<uint8_t>(TimerChannel::CHANNEL_NEGATED_FLAG)) -
                     1],
                &pwm_frequency
            );
        } else if constexpr (dev.e.pin_count > 6 && dev.e.pins[6].pin == pin.pin && dev.e.pins[6].channel == pin.channel) {
            if constexpr (dev.e.pins[6].af != TimerAF::PWM) {
                ST_LIB::compile_error("Pin must be configured in TimerDomain as a PWM");
            }
            return PWM<dev, pin>(
                this,
                polarity,
                negated_polarity,
                &pwm_channel_duties
                    [(static_cast<uint8_t>(pin.channel) &
                      ~static_cast<uint8_t>(TimerChannel::CHANNEL_NEGATED_FLAG)) -
                     1],
                &pwm_frequency
            );
        } else if constexpr (dev.e.pin_count == 7 && dev.e.pins[7].pin == pin.pin && dev.e.pins[7].channel == pin.channel) {
            if constexpr (dev.e.pins[7].af != TimerAF::PWM) {
                ST_LIB::compile_error("Pin must be configured in TimerDomain as a PWM");
            }
            return PWM<dev, pin>(
                this,
                polarity,
                negated_polarity,
                &pwm_channel_duties
                    [(static_cast<uint8_t>(pin.channel) &
                      ~static_cast<uint8_t>(TimerChannel::CHANNEL_NEGATED_FLAG)) -
                     1],
                &pwm_frequency
            );
        } else {
            ST_LIB::compile_error("No pins passed to TimerWrapper are the same as the pins passed "
                                  "to get_pwm() [this method]");
        }
    }

    template <TimerPin pin, TimerPin negated_pin>
    inline DualPWM<dev, pin, negated_pin> get_dual_pwm(
        uint32_t polarity = TIM_OCPOLARITY_HIGH,
        uint32_t negated_polarity = TIM_OCNPOLARITY_HIGH
    ) {
        static_assert(dev.e.pin_count > 1, "Need at least two pins on one timer to get a dual pwm");

        // NOTE: No voy a comprobar todo esto, no hará falta comprobarlo con la siguiente versión
        // del pwm, dualpwm
        static_assert(
            (static_cast<uint8_t>(pin.channel) |
             static_cast<uint8_t>(TimerChannel::CHANNEL_NEGATED_FLAG)) ==
            static_cast<uint8_t>(negated_pin.channel)
        );
        static_assert(pin.af == TimerAF::PWM && negated_pin.af == TimerAF::PWM);
        return DualPWM<dev, pin, negated_pin>(
            this,
            polarity,
            negated_polarity,
            &pwm_channel_duties[static_cast<uint8_t>(pin.channel) - 1],
            &pwm_frequency
        );
    }

    inline Encoder<dev> get_encoder() { return Encoder<dev>(this); }

/* InputCapture prescaler values:
 * PSC = 0, ARR = 0: frequency range = [16800, 610'000]
 * PSC = 1, ARR = 0: frequency range = [15000, 610'000]
 * PSC = 10, ARR = 0: frequency range = [880, 610'000]
 * PSC = 40, ARR = 0: frequency range = [280, 610'000]
 * PSC = 400, ARR = 0: frequency range = [18, 100'000] takes long to get good precision
 * PSC = 2000, ARR = 0: frequency range = [8, 60'000] takes long to get good precision
 **/
#define IMD_IC_PRESCALER_VALUE 2000

    /* {rising channel, falling channel} must be {1,2} or {3,4} (any order) */
    template <ST_LIB::TimerPin rising_pin, ST_LIB::TimerChannel channel_falling>
    inline InputCapture<dev, rising_pin, channel_falling>
    get_input_capture(uint16_t prescaler = IMD_IC_PRESCALER_VALUE) {
        instance->tim->PSC = prescaler;

        static_assert(
            rising_pin.channel != channel_falling,
            "Rising and falling channels must be different"
        );

        /* channel 1 can only go with channel 2 */
        static_assert(
            !((rising_pin.channel == TimerChannel::CHANNEL_1) &&
              (channel_falling != TimerChannel::CHANNEL_2)),
            "Channel 1 must go with channel 2 for inputcapture"
        );
        static_assert(
            !((channel_falling == TimerChannel::CHANNEL_1) &&
              (rising_pin.channel != TimerChannel::CHANNEL_2)),
            "Channel 1 must go with channel 2 for inputcapture"
        );

        /* channel 3 can only go with channel 4 */
        static_assert(
            !((rising_pin.channel == TimerChannel::CHANNEL_3) &&
              (channel_falling != TimerChannel::CHANNEL_4)),
            "Channel 3 must go with channel 4 for inputcapture"
        );
        static_assert(
            !((channel_falling == TimerChannel::CHANNEL_3) &&
              (rising_pin.channel != TimerChannel::CHANNEL_4)),
            "Channel 3 must go with channel 4 for inputcapture"
        );

        static_assert(
            rising_pin.af == TimerAF::InputCapture,
            "Pin must be configured as input capture"
        );
        static_assert(
            (static_cast<uint8_t>(channel_falling)) <= 4,
            "Channel must be 1 to 4 for inputcapture"
        );
        static_assert(this->is_CC2_instance, "Timer must have 2 or more Capture compare channels");

        if constexpr (channel_falling >= TimerChannel::CHANNEL_3 && !this->is_CC3_instance) {
            ST_LIB::compile_error(
                "Error: This timer does not have 3 or more Capture compare channels"
            );
        }
        if constexpr (channel_falling == TimerChannel::CHANNEL_4 && !this->is_CC4_instance) {
            ST_LIB::compile_error(
                "Error: This timer does not have 4 or more Capture compare channels"
            );
        }

        return InputCapture<dev, rising_pin, channel_falling>(this);
    }

    inline void counter_enable() { SET_BIT(instance->tim->CR1, TIM_CR1_CEN); }
    inline void counter_disable() { CLEAR_BIT(instance->tim->CR1, TIM_CR1_CEN); }

    inline void clear_update_interrupt_flag() { CLEAR_BIT(instance->tim->SR, TIM_SR_UIF); }

    /* Disabled by default */
    inline void enable_update_interrupt() { SET_BIT(instance->tim->DIER, TIM_DIER_UIE); }
    inline void disable_update_interrupt() { CLEAR_BIT(instance->tim->DIER, TIM_DIER_UIE); }

    /* Disabled by default */
    inline void enable_nvic() { NVIC_EnableIRQ(TimerDomain::timer_irqn[instance->timer_idx]); }
    inline void disable_nvic() { NVIC_DisableIRQ(TimerDomain::timer_irqn[instance->timer_idx]); }

    /* Enable UEV. The Update (UEV) event is generated by one of the following events:
     * – Counter overflow/underflow
     * – Setting the UG bit
     * – Update generation through the slave mode controller
     * Enabled by default
     */
    inline void enable_update_event() { CLEAR_BIT(instance->tim->CR1, TIM_CR1_UDIS); }
    /* Disable UEV. The Update event is not generated, shadow registers keep their value
     * (ARR, PSC, CCRx). However the counter and the prescaler are reinitialized if the UG bit
     * is set or if a hardware reset is received from the slave mode controller.
     */
    inline void disable_update_event() { SET_BIT(instance->tim->CR1, TIM_CR1_UDIS); }

    /* default: disabled */
    inline void break_interrupt_enable() {
        static_assert(
            dev.e.request == TimerRequest::Advanced_1 || dev.e.request == TimerRequest::Advanced_8,
            "Error: Break interrupt enable only allowed in advanced timers {TIM1, TIM8}"
        );
        SET_BIT(instance->tim->DIER, TIM_DIER_BIE);
    }
    inline void break_interrupt_disable() {
        static_assert(
            dev.e.request == TimerRequest::Advanced_1 || dev.e.request == TimerRequest::Advanced_8,
            "Error: Break interrupt enable only allowed in advanced timers {TIM1, TIM8}"
        );
        CLEAR_BIT(instance->tim->DIER, TIM_DIER_BIE);
    }

    /* interrupt gets called only once, counter needs to be reenabled */
    inline void set_one_pulse_mode() { SET_BIT(instance->tim->CR1, TIM_CR1_OPM); }
    inline void set_multi_interrupt_mode() { CLEAR_BIT(instance->tim->CR1, TIM_CR1_OPM); }

    inline TIM_HandleTypeDef* get_hal_handle() { return instance->hal_tim; }
    inline TIM_TypeDef* get_cmsis_handle() { return instance->tim; }

    inline void set_prescaler(uint16_t psc) { instance->tim->PSC = psc; }
    // TODO: 16 bit and 32 bit version (?)
    inline void set_limit_value(uint32_t arr) { instance->tim->ARR = arr; }

    inline void set_callback(void (*callback)(void*), void* callback_data) {
        TimerDomain::callback_data[instance->timer_idx] = callback_data;
        TimerDomain::callbacks[instance->timer_idx] = callback;
    }

    inline void configure32bit(void (*callback)(void*), void* callback_data, uint32_t period) {
        static_assert(
            this->is_32bit_instance,
            "Only timers {TIM2, TIM5, TIM23, TIM24} have a 32-bit resolution"
        );

        instance->tim->ARR = period;
        TimerDomain::callback_data[instance->timer_idx] = callback_data;
        TimerDomain::callbacks[instance->timer_idx] = callback;
        this->counter_enable();
    }

    inline void configure16bit(void (*callback)(void*), void* callback_data, uint16_t period) {
        instance->tim->ARR = period;
        TimerDomain::callbacks[instance->timer_idx] = callback;
        TimerDomain::callback_data[instance->timer_idx] = callback_data;
        this->counter_enable();
    }

    /* WARNING: The counter _must_ be disabled to switch from edge-aligned to center-aligned mode */
    template <CountingMode mode> inline void set_counting_mode(void) {
        constexpr uint8_t reqint = static_cast<uint8_t>(dev.e.request);
        static_assert(
            !this->only_supports_upcounting,
            "Error: In request reqidx: Timers other than {Advanced{TIM1, TIM8}, TIM2, TIM3, TIM4, "
            "TIM5, TIM23, TIM24} only support upcounting"
        );

        if constexpr (mode == CountingMode::UP) {
            MODIFY_REG(instance->tim->CR1, TIM_CR1_CMS, 0);
            CLEAR_BIT(instance->tim->CR1, TIM_CR1_DIR); // upcounter
        } else if constexpr (mode == CountingMode::DOWN) {
            MODIFY_REG(instance->tim->CR1, TIM_CR1_CMS, 0);
            SET_BIT(instance->tim->CR1, TIM_CR1_DIR); // downcounter
        } else if constexpr (mode == CountingMode::CENTER_ALIGNED_INTERRUPT_DOWN) {
            MODIFY_REG(instance->tim->CR1, TIM_CR1_CMS, TIM_CR1_CMS_0);
        } else if constexpr (mode == CountingMode::CENTER_ALIGNED_INTERRUPT_UP) {
            MODIFY_REG(instance->tim->CR1, TIM_CR1_CMS, TIM_CR1_CMS_1);
        } else if constexpr (mode == CountingMode::CENTER_ALIGNED_INTERRUPT_BOTH) {
            MODIFY_REG(instance->tim->CR1, TIM_CR1_CMS, (TIM_CR1_CMS_0 | TIM_CR1_CMS_1));
        }
    }

    ///////////////////////////////////////////////////////
    // Below are methods used by other objects (internals)

    template <ST_LIB::TimerChannel ch> inline void enable_capture_compare_interrupt(void) {
        if constexpr ((ch == TimerChannel::CHANNEL_1) || (ch == TimerChannel::CHANNEL_1_NEGATED)) {
            SET_BIT(instance->tim->DIER, TIM_IT_CC1);
        } else if constexpr ((ch == TimerChannel::CHANNEL_2) || (ch == TimerChannel::CHANNEL_2_NEGATED)) {
            SET_BIT(instance->tim->DIER, TIM_IT_CC2);
        } else if constexpr ((ch == TimerChannel::CHANNEL_3) || (ch == TimerChannel::CHANNEL_3_NEGATED)) {
            SET_BIT(instance->tim->DIER, TIM_IT_CC3);
        } else if constexpr ((ch == TimerChannel::CHANNEL_4) || (ch == TimerChannel::CHANNEL_4_NEGATED)) {
            SET_BIT(instance->tim->DIER, TIM_IT_CC4);
        }
    }

    template <ST_LIB::TimerChannel ch> inline void disable_capture_compare_interrupt(void) {
        if constexpr ((ch == TimerChannel::CHANNEL_1) || (ch == TimerChannel::CHANNEL_1_NEGATED)) {
            CLEAR_BIT(instance->tim->DIER, TIM_IT_CC1);
        } else if constexpr ((ch == TimerChannel::CHANNEL_2) || (ch == TimerChannel::CHANNEL_2_NEGATED)) {
            CLEAR_BIT(instance->tim->DIER, TIM_IT_CC2);
        } else if constexpr ((ch == TimerChannel::CHANNEL_3) || (ch == TimerChannel::CHANNEL_3_NEGATED)) {
            CLEAR_BIT(instance->tim->DIER, TIM_IT_CC3);
        } else if constexpr ((ch == TimerChannel::CHANNEL_4) || (ch == TimerChannel::CHANNEL_4_NEGATED)) {
            CLEAR_BIT(instance->tim->DIER, TIM_IT_CC4);
        }
    }

    bool set_expected_pwm_frequency_range(uint32_t min_hz, uint32_t max_hz) {
        static constexpr uint32_t arr_max = this->is_32bit_instance ? 0xFFFF'FFFFUL : 0xFFFFUL;
        static constexpr uint32_t psc_max = 0xFFFFUL;
        uint32_t clk = get_clock_frequency();

        if (min_hz == 0 || max_hz == 0 || min_hz > max_hz) {
            return false;
        }

        /*
         *   f = clk / ((PSC + 1) * (ARR + 1))
         *
         * With ARR fixed and PSC+1 varying in [1, psc_max+1], the range
         * [min_hz, max_hz] is covered If some ARR+1 satisfies BOTH:
         *
         *   max_hz at PSC = 0       :  ARR+1 <= clk / max_hz
         *   min_hz at PSC = psc_max :  ARR+1 >= clk / (min_hz * (psc_max + 1))
         *
         * We pick the largest feasible ARR+1 (best duty cycle resolution).
         */
        uint32_t arr_p1_upper = clk / max_hz;
        if (arr_p1_upper > (uint32_t)arr_max + 1) {
            arr_p1_upper = (uint32_t)arr_max + 1;
        }
        if (arr_p1_upper < 2) {
            // max_hz too high even for ARR = 1, PSC = 0
            return false;
        }

        uint64_t denom_min = (uint64_t)min_hz * ((uint64_t)psc_max + 1ULL);
        uint32_t arr_p1_lower = (uint32_t)((uint64_t)(clk + denom_min - 1) / denom_min);
        if (arr_p1_lower < 2) {
            /* ARR >= 1 */
            arr_p1_lower = 2;
        }

        if (arr_p1_upper < arr_p1_lower) {
            // range cannot be covered with a fixed ARR
            return false;
        }

        uint32_t arr = arr_p1_lower - 1;

        // Initial PSC: make the timer start at min_hz
        uint64_t denom0 = (uint64_t)min_hz * (uint64_t)arr_p1_upper;
        // round
        uint32_t psc0_p1 = (uint32_t)((clk + denom0 / 2) / denom0);
        if (psc0_p1 < 1) {
            psc0_p1 = 1;
        }
        if (psc0_p1 > (psc_max + 1)) {
            psc0_p1 = psc_max + 1;
        }

        instance->tim->PSC = psc0_p1 - 1;
        instance->tim->ARR = arr;

        this->freq_min = min_hz;
        this->freq_max = max_hz;

        return true;
    }

    template <ST_LIB::PWM_Frequency_Mode mode = DEFAULT_PWM_FREQUENCY_MODE>
    void set_pwm_frequency(uint32_t frequency) {
        /* If it's center aligned duplicate the frequency */
        if ((instance->tim->CR1 & TIM_CR1_CMS) != 0) {
            frequency = 2 * frequency;
        }
        pwm_frequency = frequency;

        if constexpr (mode == ST_LIB::PWM_Frequency_Mode::ULTRA_SPEED) {
            // if it was not in range [freq_min, freq_max], it will fall back to SPEED
            if (set_pwm_frequency_ultrafast(frequency)) [[likely]] {
                return;
            }
        }

        if constexpr (mode == ST_LIB::PWM_Frequency_Mode::SPEED || mode == ST_LIB::PWM_Frequency_Mode::ULTRA_SPEED) {
            instance->tim->ARR =
                (this->get_clock_frequency() / (instance->tim->PSC + 1)) / frequency;
        } else if constexpr (mode == ST_LIB::PWM_Frequency_Mode::PRECISION) {
            float psc_plus_1_mul_freq = (float)(instance->tim->PSC + 1) * (float)frequency;
            instance->tim->ARR =
                (uint32_t)((float)get_clock_frequency() / psc_plus_1_mul_freq - 0.5f);
        }

        if (pwm_channel_duties[0] != 0.0f) {
            if constexpr (this->is_32bit_instance) {
                uint32_t raw_duty =
                    (uint32_t)((float)(instance->tim->ARR + 1) * (pwm_channel_duties[0] / 100.0f));
                instance->tim->CCR1 = raw_duty;
            } else {
                uint16_t raw_duty =
                    (uint16_t)((float)(instance->tim->ARR + 1) * (pwm_channel_duties[0] / 100.0f));
                instance->tim->CCR1 = raw_duty;
            }
        }
        if (pwm_channel_duties[1] != 0.0f) {
            if constexpr (this->is_32bit_instance) {
                uint32_t raw_duty =
                    (uint32_t)((float)(instance->tim->ARR + 1) * (pwm_channel_duties[1] / 100.0f));
                instance->tim->CCR2 = raw_duty;
            } else {
                uint16_t raw_duty =
                    (uint16_t)((float)(instance->tim->ARR + 1) * (pwm_channel_duties[1] / 100.0f));
                instance->tim->CCR2 = raw_duty;
            }
        }
        if (pwm_channel_duties[2] != 0.0f) {
            if constexpr (this->is_32bit_instance) {
                uint32_t raw_duty =
                    (uint32_t)((float)(instance->tim->ARR + 1) * (pwm_channel_duties[2] / 100.0f));
                instance->tim->CCR3 = raw_duty;
            } else {
                uint16_t raw_duty =
                    (uint16_t)((float)(instance->tim->ARR + 1) * (pwm_channel_duties[2] / 100.0f));
                instance->tim->CCR3 = raw_duty;
            }
        }
        if (pwm_channel_duties[3] != 0.0f) {
            if constexpr (this->is_32bit_instance) {
                uint32_t raw_duty =
                    (uint32_t)((float)(instance->tim->ARR + 1) * (pwm_channel_duties[3] / 100.0f));
                instance->tim->CCR4 = raw_duty;
            } else {
                uint16_t raw_duty =
                    (uint16_t)((float)(instance->tim->ARR + 1) * (pwm_channel_duties[3] / 100.0f));
                instance->tim->CCR4 = raw_duty;
            }
        }
    }

    /* NOTE(vic): Both config_output_compare_channel and config_input_compare_channel
     *            Could probably be done better if not using TIM_[OC/IC]_InitTypeDef structures */
    template <ST_LIB::TimerChannel ch>
    inline void config_output_compare_channel(const TIM_OC_InitTypeDef* OC_Config) {
        if constexpr (!((ch == TimerChannel::CHANNEL_1) || (ch == TimerChannel::CHANNEL_2) ||
                        (ch == TimerChannel::CHANNEL_3) || (ch == TimerChannel::CHANNEL_4) ||
                        (ch == TimerChannel::CHANNEL_5) || (ch == TimerChannel::CHANNEL_6))) {
            ST_LIB::compile_error("config_output_compare_channel should only be called with "
                                  "channels [1..6] (not negated)");
        }

        uint32_t tmpccmrx;
        uint32_t tmpccer;
        uint32_t tmpcr2;

        tmpccer = instance->tim->CCER;

        tmpcr2 = instance->tim->CR2;

        if constexpr (ch == TimerChannel::CHANNEL_1 || ch == TimerChannel::CHANNEL_2) {
            tmpccmrx = instance->tim->CCMR1;
        } else if constexpr (ch == TimerChannel::CHANNEL_3 || ch == TimerChannel::CHANNEL_4) {
            tmpccmrx = instance->tim->CCMR2;
        } else if constexpr (ch == TimerChannel::CHANNEL_5 || ch == TimerChannel::CHANNEL_6) {
            tmpccmrx = instance->tim->CCMR3;
        }

        if constexpr (ch == TimerChannel::CHANNEL_1) {
            CLEAR_BIT(instance->tim->CCER, TIM_CCER_CC1E);

            CLEAR_BIT(tmpccmrx, TIM_CCMR1_OC1M);
            CLEAR_BIT(tmpccmrx, TIM_CCMR1_CC1S);

            SET_BIT(tmpccmrx, OC_Config->OCMode);
            CLEAR_BIT(tmpccer, TIM_CCER_CC1P);
            SET_BIT(tmpccer, OC_Config->OCPolarity);
        } else if constexpr (ch == TimerChannel::CHANNEL_2) {
            CLEAR_BIT(instance->tim->CCER, TIM_CCER_CC2E);

            CLEAR_BIT(tmpccmrx, TIM_CCMR1_OC2M);
            CLEAR_BIT(tmpccmrx, TIM_CCMR1_CC2S);

            SET_BIT(tmpccmrx, OC_Config->OCMode << 8U);
            CLEAR_BIT(tmpccer, TIM_CCER_CC2P);
            SET_BIT(tmpccer, OC_Config->OCPolarity << 4U);
        } else if constexpr (ch == TimerChannel::CHANNEL_3) {
            CLEAR_BIT(instance->tim->CCER, TIM_CCER_CC3E);

            CLEAR_BIT(tmpccmrx, TIM_CCMR2_OC3M);
            CLEAR_BIT(tmpccmrx, TIM_CCMR2_CC3S);

            SET_BIT(tmpccmrx, OC_Config->OCMode);
            CLEAR_BIT(tmpccer, TIM_CCER_CC3P);
            SET_BIT(tmpccer, OC_Config->OCPolarity << 8U);
        } else if constexpr (ch == TimerChannel::CHANNEL_4) {
            CLEAR_BIT(instance->tim->CCER, TIM_CCER_CC4E);

            CLEAR_BIT(tmpccmrx, TIM_CCMR2_OC4M);
            CLEAR_BIT(tmpccmrx, TIM_CCMR2_CC4S);

            SET_BIT(tmpccmrx, OC_Config->OCMode << 8U);
            CLEAR_BIT(tmpccer, TIM_CCER_CC4P);
            SET_BIT(tmpccer, OC_Config->OCPolarity << 12U);
        } else if constexpr (ch == TimerChannel::CHANNEL_5) {
            CLEAR_BIT(instance->tim->CCER, TIM_CCER_CC5E);

            CLEAR_BIT(tmpccmrx, TIM_CCMR3_OC5M);

            SET_BIT(tmpccmrx, OC_Config->OCMode);
            CLEAR_BIT(tmpccer, TIM_CCER_CC5P);
            SET_BIT(tmpccer, OC_Config->OCPolarity << 16U);
        } else if constexpr (ch == TimerChannel::CHANNEL_6) {
            CLEAR_BIT(instance->tim->CCER, TIM_CCER_CC6E);

            CLEAR_BIT(tmpccmrx, TIM_CCMR3_OC6M);

            SET_BIT(tmpccmrx, OC_Config->OCMode);
            CLEAR_BIT(tmpccer, TIM_CCER_CC6P);
            SET_BIT(tmpccer, OC_Config->OCPolarity << 20U);
        }

        if (this->is_ccxn_instance(ch)) {
            assert_param(IS_TIM_OCN_POLARITY(OC_Config->OCNPolarity));

            if constexpr (ch == TimerChannel::CHANNEL_1) {
                CLEAR_BIT(tmpccer, TIM_CCER_CC1NP);
                SET_BIT(tmpccer, OC_Config->OCNPolarity);
                CLEAR_BIT(tmpccer, TIM_CCER_CC1NE);
            } else if constexpr (ch == TimerChannel::CHANNEL_2) {
                CLEAR_BIT(tmpccer, TIM_CCER_CC2NP);
                SET_BIT(tmpccer, OC_Config->OCNPolarity << 4U);
                CLEAR_BIT(tmpccer, TIM_CCER_CC2NE);
            } else if constexpr (ch == TimerChannel::CHANNEL_3) {
                CLEAR_BIT(tmpccer, TIM_CCER_CC3NP);
                SET_BIT(tmpccer, OC_Config->OCNPolarity << 8U);
                CLEAR_BIT(tmpccer, TIM_CCER_CC3NE);
            }
        }

        if (this->is_break_instance) {
            assert_param(IS_TIM_OCNIDLE_STATE(OC_Config->OCNIdleState));
            assert_param(IS_TIM_OCIDLE_STATE(OC_Config->OCIdleState));

            if constexpr (ch == TimerChannel::CHANNEL_1) {
                CLEAR_BIT(tmpcr2, TIM_CR2_OIS1);
                CLEAR_BIT(tmpcr2, TIM_CR2_OIS1N);
                SET_BIT(tmpcr2, OC_Config->OCNIdleState);
                SET_BIT(tmpcr2, OC_Config->OCIdleState);
            } else if constexpr (ch == TimerChannel::CHANNEL_2) {
                CLEAR_BIT(tmpcr2, TIM_CR2_OIS2);
                CLEAR_BIT(tmpcr2, TIM_CR2_OIS2N);
                SET_BIT(tmpcr2, OC_Config->OCNIdleState << 2U);
                SET_BIT(tmpcr2, OC_Config->OCIdleState << 2U);
            } else if constexpr (ch == TimerChannel::CHANNEL_3) {
                CLEAR_BIT(tmpcr2, TIM_CR2_OIS3);
                CLEAR_BIT(tmpcr2, TIM_CR2_OIS3N);
                SET_BIT(tmpcr2, OC_Config->OCNIdleState << 4U);
                SET_BIT(tmpcr2, OC_Config->OCIdleState << 4U);
            } else if constexpr (ch == TimerChannel::CHANNEL_4) {
                CLEAR_BIT(tmpcr2, TIM_CR2_OIS4);
                SET_BIT(tmpcr2, OC_Config->OCIdleState << 6U);
            } else if constexpr (ch == TimerChannel::CHANNEL_5) {
                CLEAR_BIT(tmpcr2, TIM_CR2_OIS5);
                SET_BIT(tmpcr2, OC_Config->OCIdleState << 8U);
            } else if constexpr (ch == TimerChannel::CHANNEL_6) {
                CLEAR_BIT(tmpcr2, TIM_CR2_OIS6);
                SET_BIT(tmpcr2, OC_Config->OCIdleState << 10U);
            }
        }

        instance->tim->CR2 = tmpcr2;
        if constexpr (ch == TimerChannel::CHANNEL_1 || ch == TimerChannel::CHANNEL_2) {
            instance->tim->CCMR1 = tmpccmrx;
        } else if constexpr (ch == TimerChannel::CHANNEL_3 || ch == TimerChannel::CHANNEL_4) {
            instance->tim->CCMR2 = tmpccmrx;
        } else if constexpr (ch == TimerChannel::CHANNEL_5 || ch == TimerChannel::CHANNEL_6) {
            instance->tim->CCMR3 = tmpccmrx;
        }

        if constexpr (ch == TimerChannel::CHANNEL_1)
            instance->tim->CCR1 = OC_Config->Pulse;
        else if constexpr (ch == TimerChannel::CHANNEL_2)
            instance->tim->CCR2 = OC_Config->Pulse;
        else if constexpr (ch == TimerChannel::CHANNEL_3)
            instance->tim->CCR3 = OC_Config->Pulse;
        else if constexpr (ch == TimerChannel::CHANNEL_4)
            instance->tim->CCR4 = OC_Config->Pulse;
        else if constexpr (ch == TimerChannel::CHANNEL_5)
            instance->tim->CCR5 = OC_Config->Pulse;
        else if constexpr (ch == TimerChannel::CHANNEL_6)
            instance->tim->CCR6 = OC_Config->Pulse;

        instance->tim->CCER = tmpccer;
    }

    /* NOTE(vic): Both config_output_compare_channel and config_input_compare_channel
     *            Could probably be done better if not using TIM_[OC/IC]_InitTypeDef structures */
    template <ST_LIB::TimerChannel ch>
    inline void config_input_compare_channel(TIM_IC_InitTypeDef* sConfig) {
        if constexpr (!((ch == TimerChannel::CHANNEL_1) || (ch == TimerChannel::CHANNEL_2) ||
                        (ch == TimerChannel::CHANNEL_3) || (ch == TimerChannel::CHANNEL_4))) {
            ST_LIB::compile_error("Only channels 1 to 4 can be configured as input compare");
            return;
        }

        uint32_t tmpccmrx;
        uint32_t tmpccer;

        tmpccer = instance->tim->CCER;
        if constexpr (ch == TimerChannel::CHANNEL_1 || ch == TimerChannel::CHANNEL_2) {
            tmpccmrx = instance->tim->CCMR1;
        } else if constexpr (ch == TimerChannel::CHANNEL_3 || ch == TimerChannel::CHANNEL_4) {
            tmpccmrx = instance->tim->CCMR2;
        }

        if constexpr ((ch == TimerChannel::CHANNEL_1) || (ch == TimerChannel::CHANNEL_1_NEGATED)) {
            CLEAR_BIT(tmpccer, TIM_CCER_CC1E);

            /* Select the input */
            if constexpr (this->is_CC2_instance) {
                CLEAR_BIT(tmpccmrx, TIM_CCMR1_CC1S);
                SET_BIT(tmpccmrx, sConfig->ICSelection);
            } else {
                SET_BIT(tmpccmrx, TIM_CCMR1_CC1S_0);
            }

            /* Set the filter */
            CLEAR_BIT(tmpccmrx, TIM_CCMR1_IC1F);
            SET_BIT(tmpccmrx, ((sConfig->ICFilter << 4U) & TIM_CCMR1_IC1F));

            /* Select the Polarity and set the CC1E Bit */
            CLEAR_BIT(tmpccer, TIM_CCER_CC1P | TIM_CCER_CC1NP);
            SET_BIT(tmpccer, sConfig->ICPolarity & (TIM_CCER_CC1P | TIM_CCER_CC1NP));

            CLEAR_BIT(tmpccmrx, TIM_CCMR1_IC1PSC);
            SET_BIT(tmpccmrx, sConfig->ICPrescaler & TIM_CCMR1_IC1PSC);
        } else if constexpr ((ch == TimerChannel::CHANNEL_2) || (ch == TimerChannel::CHANNEL_2_NEGATED)) {
            CLEAR_BIT(tmpccer, TIM_CCER_CC2E);

            /* Select the input */
            CLEAR_BIT(tmpccmrx, TIM_CCMR1_CC2S);
            SET_BIT(tmpccmrx, sConfig->ICSelection << 8U);

            /* Set the filter */
            CLEAR_BIT(tmpccmrx, TIM_CCMR1_IC2F);
            SET_BIT(tmpccmrx, (sConfig->ICFilter << 12U) & TIM_CCMR1_IC2F);

            /* Select the Polarity and set the CC2E Bit */
            CLEAR_BIT(tmpccer, TIM_CCER_CC2P | TIM_CCER_CC2NP);
            SET_BIT(tmpccer, (sConfig->ICPolarity << 4U) & (TIM_CCER_CC2P | TIM_CCER_CC2NP));

            CLEAR_BIT(tmpccmrx, TIM_CCMR1_IC2PSC);
            SET_BIT(tmpccmrx, (sConfig->ICPrescaler << 8U) & TIM_CCMR1_IC2PSC);
        } else if constexpr ((ch == TimerChannel::CHANNEL_3) || (ch == TimerChannel::CHANNEL_3_NEGATED)) {
            CLEAR_BIT(tmpccer, TIM_CCER_CC3E);

            /* Select the Input */
            CLEAR_BIT(tmpccmrx, TIM_CCMR2_CC3S);
            SET_BIT(tmpccmrx, sConfig->ICSelection);

            /* Set the filter */
            CLEAR_BIT(tmpccmrx, TIM_CCMR2_IC3F);
            SET_BIT(tmpccmrx, (sConfig->ICFilter << 4U) & TIM_CCMR2_IC3F);

            /* Select the polarity and set the CC3E Bit */
            CLEAR_BIT(tmpccer, TIM_CCER_CC3P | TIM_CCER_CC3NP);
            SET_BIT(tmpccer, (sConfig->ICPolarity << 8U) & (TIM_CCER_CC3P | TIM_CCER_CC3NP));

            CLEAR_BIT(tmpccmrx, TIM_CCMR2_IC3PSC);
            SET_BIT(tmpccmrx, (sConfig->ICPrescaler) & TIM_CCMR2_IC3PSC);
        } else if constexpr (ch == TimerChannel::CHANNEL_4) {
            CLEAR_BIT(tmpccer, TIM_CCER_CC4E);

            /* Select the Input */
            CLEAR_BIT(tmpccmrx, TIM_CCMR2_CC4S);
            SET_BIT(tmpccmrx, sConfig->ICSelection << 8U);

            /* Set the filter */
            CLEAR_BIT(tmpccmrx, TIM_CCMR2_IC4F);
            SET_BIT(tmpccmrx, (sConfig->ICFilter << 12U) & TIM_CCMR2_IC4F);

            /* Select the polarity and set the CC4E Bit */
            CLEAR_BIT(tmpccer, TIM_CCER_CC4P | TIM_CCER_CC4NP);
            SET_BIT(tmpccer, (sConfig->ICPolarity << 12U) & (TIM_CCER_CC4P | TIM_CCER_CC4NP));

            CLEAR_BIT(tmpccmrx, TIM_CCMR2_IC4PSC);
            SET_BIT(tmpccmrx, (sConfig->ICPrescaler << 8U) & TIM_CCMR2_IC4PSC);
        }

        if constexpr (ch == TimerChannel::CHANNEL_1 || ch == TimerChannel::CHANNEL_2) {
            instance->tim->CCMR1 = tmpccmrx;
        } else if constexpr (ch == TimerChannel::CHANNEL_3 || ch == TimerChannel::CHANNEL_4) {
            instance->tim->CCMR2 = tmpccmrx;
        }
        instance->tim->CCER = tmpccer;
    }

    template <ST_LIB::TimerChannel ch> inline void set_output_compare_preload_enable() {
        if constexpr ((ch == TimerChannel::CHANNEL_1) || (ch == TimerChannel::CHANNEL_1_NEGATED)) {
            SET_BIT(instance->tim->CCMR1, TIM_CCMR1_OC1PE);
        } else if constexpr ((ch == TimerChannel::CHANNEL_2) || (ch == TimerChannel::CHANNEL_2_NEGATED)) {
            SET_BIT(instance->tim->CCMR1, TIM_CCMR1_OC2PE);
        } else if constexpr ((ch == TimerChannel::CHANNEL_3) || (ch == TimerChannel::CHANNEL_3_NEGATED)) {
            SET_BIT(instance->tim->CCMR2, TIM_CCMR2_OC3PE);
        } else if constexpr (ch == TimerChannel::CHANNEL_4) {
            SET_BIT(instance->tim->CCMR2, TIM_CCMR2_OC4PE);
        } else if constexpr (ch == TimerChannel::CHANNEL_5) {
            SET_BIT(instance->tim->CCMR3, TIM_CCMR3_OC5PE);
        } else if constexpr (ch == TimerChannel::CHANNEL_6) {
            SET_BIT(instance->tim->CCMR3, TIM_CCMR3_OC6PE);
        } else
            ST_LIB::compile_error("Unknown timer channel, there are only 6 channels [1..6]");
    }

    template <ST_LIB::TimerChannel ch> inline void set_capture_compare(uint32_t val) {
        if constexpr ((ch == TimerChannel::CHANNEL_1) || (ch == TimerChannel::CHANNEL_1_NEGATED)) {
            instance->tim->CCR1 = val;
        } else if constexpr ((ch == TimerChannel::CHANNEL_2) || (ch == TimerChannel::CHANNEL_2_NEGATED)) {
            instance->tim->CCR2 = val;
        } else if constexpr ((ch == TimerChannel::CHANNEL_3) || (ch == TimerChannel::CHANNEL_3_NEGATED)) {
            instance->tim->CCR3 = val;
        } else if constexpr (ch == TimerChannel::CHANNEL_4) {
            instance->tim->CCR4 = val;
        } else if constexpr (ch == TimerChannel::CHANNEL_5) {
            instance->tim->CCR5 = val;
        } else if constexpr (ch == TimerChannel::CHANNEL_6) {
            instance->tim->CCR6 = val;
        } else
            ST_LIB::compile_error("Unknown timer channel, there are only 6 channels [1..6]");
    }

    template <ST_LIB::TimerChannel ch> inline uint32_t get_capture_compare() {
        if constexpr ((ch == TimerChannel::CHANNEL_1) || (ch == TimerChannel::CHANNEL_1_NEGATED))
            return instance->tim->CCR1;
        else if constexpr ((ch == TimerChannel::CHANNEL_2) || (ch == TimerChannel::CHANNEL_2_NEGATED))
            return instance->tim->CCR2;
        else if constexpr ((ch == TimerChannel::CHANNEL_3) || (ch == TimerChannel::CHANNEL_3_NEGATED))
            return instance->tim->CCR3;
        else if constexpr (ch == TimerChannel::CHANNEL_4)
            return instance->tim->CCR4;
        else if constexpr (ch == TimerChannel::CHANNEL_5)
            return instance->tim->CCR5;
        else if constexpr (ch == TimerChannel::CHANNEL_6)
            return instance->tim->CCR6;
        else {
            ST_LIB::compile_error("Unknown timer channel, there are only 6 channels [1..6]");
            return 0;
        }
    }

    inline bool are_all_channels_free() {
        return ((instance->tim->CCER & TIM_CCER_CCxE_MASK) == 0) &&
               ((instance->tim->CCER & TIM_CCER_CCxNE_MASK) == 0);
    }

    // leftover from old TimerPeripheral, maybe this was useful?
    inline uint16_t get_prescaler() { return instance->tim->PSC; }
    inline uint32_t get_period() { return instance->tim->ARR; }
};
} // namespace ST_LIB

#endif // HAL_TIM_MODULE_ENABLED
