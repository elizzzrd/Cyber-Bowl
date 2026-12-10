#pragma once
#include <cstdint>

// back - 2
// down - 18

namespace Pins {
    constexpr uint8_t WATER_LEVEL_PIN = 1;
    constexpr uint8_t PUMP_PIN = 7; 
    constexpr uint8_t BUTTON_BACK_PIN = 18;      // currently does not work 
    constexpr uint8_t BUTTON_UP_PIN = 21;
    constexpr uint8_t BUTTON_DOWN_PIN = 2;
    constexpr uint8_t BUTTON_OK_PIN = 17;
    constexpr uint8_t TFT_BL_PIN = 6;
    constexpr uint8_t TFT_SCK_PIN = 5; 
    constexpr uint8_t TFT_MOSI_PIN = 47; 
    constexpr uint8_t TFT_DC_PIN = 12;
    constexpr uint8_t TFT_RST_PIN = 13;
    constexpr uint8_t TFT_CS_PIN = 14;
    constexpr uint8_t RTC_SDA_PIN = 8;
    constexpr uint8_t RTC_SCL_PIN = 9;
    constexpr uint8_t FOOD_HX_DT_PIN = 15;
    constexpr uint8_t FOOD_HX_SCK_PIN = 16;
    constexpr uint8_t STEPPER_STEP_PIN = 38;
    constexpr uint8_t STEPPER_DIR_PIN = 39;
    constexpr uint8_t STEPPER_ENABLE_PIN = 40;
    constexpr uint8_t WATER_HX_DT_PIN = 41;
    constexpr uint8_t WATER_HX_SCK_PIN = 42;
}
