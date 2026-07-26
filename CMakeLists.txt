idf_component_register(
    SRCS
        "src/Servo.cpp"
    INCLUDE_DIRS
        "include"
    REQUIRES esp_driver_mcpwm esp_driver_gpio
)