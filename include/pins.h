#pragma once
// ============================================================
//  Bench pin map. All digital inputs: switch/button to GND,
//  internal pull-up enabled (closed switch = LOW).
//  Avoids strapping pins, USB pins and flash/PSRAM pins.
// ============================================================
#if defined(FW_TARGET_S3)
// ESP32-S3-DevKitC-1
#define PIN_DI_CHANGEOVER  4    // closed = changeover at BOREWELL
#define PIN_DI_PHASE       5    // closed = phase healthy
#define PIN_DI_OVERLOAD    6    // closed = overload TRIPPED (fault)
#define PIN_DI_FLOAT_HH    7    // closed = high-high float UP (fault)
#define PIN_DI_ESTOP       15   // closed = E-stop healthy (NC contact)
#define PIN_LEVEL_POT      1    // ADC1_CH0, potentiometer wiper (0-3.3 V)
#define PIN_DO_RELAY       16   // -> relay module IN (pump command)
#define PIN_DO_FAULT_LED   17   // -> LED + 330 ohm
#define PIN_DO_BUZZER      18   // -> active buzzer (optional)
#else
// Generic ESP32 DevKit (WROOM-32)
#define PIN_DI_CHANGEOVER  13
#define PIN_DI_PHASE       14
#define PIN_DI_OVERLOAD    27
#define PIN_DI_FLOAT_HH    26
#define PIN_DI_ESTOP       25
#define PIN_LEVEL_POT      34   // ADC1_CH6, input only
#define PIN_DO_RELAY       33
#define PIN_DO_FAULT_LED   32
#define PIN_DO_BUZZER      23
#endif
// Relay module polarity: most opto modules are active LOW.
#define RELAY_ACTIVE_LOW 1
