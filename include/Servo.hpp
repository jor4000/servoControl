#pragma once

#include <cstdint>
#include "driver/gpio.h"
#include "driver/mcpwm_prelude.h"

/**
 * @brief Simple MCPWM-based servo driver for ESP32.
 *
 * This class encapsulates the MCPWM timer, operator, comparator, and
 * generator configuration required to control hobby servos.
 */
class Servo
{
public:
    static constexpr uint32_t DEFAULT_FREQUENCY_HZ = 50;
    static constexpr uint32_t DEFAULT_MIN_PULSE_US = 1000;
    static constexpr uint32_t DEFAULT_MAX_PULSE_US = 2000;

    explicit Servo(gpio_num_t pin, uint32_t frequencyHz = DEFAULT_FREQUENCY_HZ);

    esp_err_t begin();

    esp_err_t write(float angle);

    esp_err_t writeMicroseconds(uint32_t pulseWidthUs);

    esp_err_t setAngleRange(float minAngle, float maxAngle);

    esp_err_t setPulseWidthRange(uint32_t minPulseUs, uint32_t maxPulseUs);

    esp_err_t setFrequency(uint32_t frequencyHz);

    bool isReady() const noexcept;

private:
    gpio_num_t pin;
    uint32_t frequencyHz;
    uint32_t minPulseUs;
    uint32_t maxPulseUs;
    float minAngle;
    float maxAngle;

    mcpwm_timer_handle_t timer = nullptr;
    mcpwm_oper_handle_t oper = nullptr;
    mcpwm_cmpr_handle_t comparator = nullptr;
    mcpwm_gen_handle_t generator = nullptr;

    bool initialized = false;

    uint32_t mapAngleToPulse(float angle) const noexcept;
    float clampAngle(float angle) const noexcept;
};