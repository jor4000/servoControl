#include "Servo.hpp"
#include "esp_check.h"

static const char *TAG = "Servo";

Servo::Servo(gpio_num_t pin, uint32_t frequencyHz)
    : pin(pin)
    , frequencyHz(frequencyHz)
    , minPulseUs(DEFAULT_MIN_PULSE_US)
    , maxPulseUs(DEFAULT_MAX_PULSE_US)
    , minAngle(0.0f)
    , maxAngle(180.0f)
{
}

esp_err_t Servo::begin()
{
    if (initialized) {
        return ESP_OK;
    }

    if (frequencyHz == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    const uint32_t periodTicks = 1000000u / frequencyHz;
    if (periodTicks == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    mcpwm_timer_config_t timer_config = {};
    timer_config.group_id = 0;
    timer_config.clk_src = MCPWM_TIMER_CLK_SRC_DEFAULT;
    timer_config.resolution_hz = 1000000;      // 1 tick = 1 us
    timer_config.period_ticks = periodTicks;
    timer_config.count_mode = MCPWM_TIMER_COUNT_MODE_UP;

    ESP_RETURN_ON_ERROR(
        mcpwm_new_timer(&timer_config, &timer),
        TAG,
        "Failed to create MCPWM timer"
    );

    mcpwm_operator_config_t operator_config = {};
    operator_config.group_id = 0;

    ESP_RETURN_ON_ERROR(
        mcpwm_new_operator(&operator_config, &oper),
        TAG,
        "Failed to create MCPWM operator"
    );

    ESP_RETURN_ON_ERROR(
        mcpwm_operator_connect_timer(oper, timer),
        TAG,
        "Failed to connect operator to timer"
    );

    mcpwm_comparator_config_t comparator_config = {};
    comparator_config.flags.update_cmp_on_tez = true;

    ESP_RETURN_ON_ERROR(
        mcpwm_new_comparator(oper, &comparator_config, &comparator),
        TAG,
        "Failed to create MCPWM comparator"
    );

    mcpwm_generator_config_t generator_config = {};
    generator_config.gen_gpio_num = pin;

    ESP_RETURN_ON_ERROR(
        mcpwm_new_generator(oper, &generator_config, &generator),
        TAG,
        "Failed to create MCPWM generator"
    );

    ESP_RETURN_ON_ERROR(
        mcpwm_generator_set_action_on_timer_event(
            generator,
            MCPWM_GEN_TIMER_EVENT_ACTION(
                MCPWM_TIMER_DIRECTION_UP,
                MCPWM_TIMER_EVENT_EMPTY,
                MCPWM_GEN_ACTION_HIGH
            )
        ),
        TAG,
        "Failed to set generator action on timer event"
    );

    ESP_RETURN_ON_ERROR(
        mcpwm_generator_set_action_on_compare_event(
            generator,
            MCPWM_GEN_COMPARE_EVENT_ACTION(
                MCPWM_TIMER_DIRECTION_UP,
                comparator,
                MCPWM_GEN_ACTION_LOW
            )
        ),
        TAG,
        "Failed to set generator action on compare event"
    );

    const uint32_t initialPulse = (minPulseUs + maxPulseUs) / 2;
    ESP_RETURN_ON_ERROR(
        mcpwm_comparator_set_compare_value(comparator, initialPulse),
        TAG,
        "Failed to set initial pulse width"
    );

    ESP_RETURN_ON_ERROR(
        mcpwm_timer_enable(timer),
        TAG,
        "Failed to enable timer"
    );

    ESP_RETURN_ON_ERROR(
        mcpwm_timer_start_stop(timer, MCPWM_TIMER_START_NO_STOP),
        TAG,
        "Failed to start timer"
    );

    initialized = true;
    return ESP_OK;
}

esp_err_t Servo::write(float angle)
{
    if (!initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    const float clampedAngle = clampAngle(angle);
    const uint32_t pulseWidthUs = mapAngleToPulse(clampedAngle);

    return writeMicroseconds(pulseWidthUs);
}

esp_err_t Servo::writeMicroseconds(uint32_t pulseWidthUs)
{
    if (!initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    if (pulseWidthUs < minPulseUs) {
        pulseWidthUs = minPulseUs;
    } else if (pulseWidthUs > maxPulseUs) {
        pulseWidthUs = maxPulseUs;
    }

    return mcpwm_comparator_set_compare_value(comparator, pulseWidthUs);
}

esp_err_t Servo::setAngleRange(float minAngle, float maxAngle)
{
    if (minAngle >= maxAngle) {
        return ESP_ERR_INVALID_ARG;
    }

    this->minAngle = minAngle;
    this->maxAngle = maxAngle;
    return ESP_OK;
}

esp_err_t Servo::setPulseWidthRange(uint32_t minPulseUs, uint32_t maxPulseUs)
{
    if (minPulseUs >= maxPulseUs) {
        return ESP_ERR_INVALID_ARG;
    }

    this->minPulseUs = minPulseUs;
    this->maxPulseUs = maxPulseUs;
    return ESP_OK;
}

esp_err_t Servo::setFrequency(uint32_t frequencyHz)
{
    if (initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    if (frequencyHz == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    this->frequencyHz = frequencyHz;
    return ESP_OK;
}

bool Servo::isReady() const noexcept
{
    return initialized;
}

uint32_t Servo::mapAngleToPulse(float angle) const noexcept
{
    const float ratio = (angle - minAngle) / (maxAngle - minAngle);
    const float pulse = static_cast<float>(minPulseUs) + ratio * static_cast<float>(maxPulseUs - minPulseUs);
    return static_cast<uint32_t>(pulse + 0.5f);
}

float Servo::clampAngle(float angle) const noexcept
{
    if (angle < minAngle) {
        return minAngle;
    }
    if (angle > maxAngle) {
        return maxAngle;
    }
    return angle;
}