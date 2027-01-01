release: minor
summary: set_timer_frequency now has a new PWM_Frequency_Mode, ULTRA_SPEED, which requires set_expected_timer_frequency_range() to be called first

Uses PSC when changing frequency instead of ARR, which allows for a smaller range but doesn't require recalculating the CCRx of the timer channels
