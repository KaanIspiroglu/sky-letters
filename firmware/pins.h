#pragma once
// ESP32 DevKit wiring. ALL LCD PINS ARE PROVISIONAL until the HG1926414C
// pinout is confirmed with a multimeter (see README, "Finding the LCD pinout").
//
// LCD (KS0108-style 192x64, 8-bit parallel). Tie the LCD's R/W pin to GND.
#define PIN_D0 13
#define PIN_D1 14
#define PIN_D2 27
#define PIN_D3 26
#define PIN_D4 25
#define PIN_D5 33
#define PIN_D6 32
#define PIN_D7 23
#define PIN_E 4
#define PIN_RS 5  // also called D/I or DC
#define PIN_CS1 16
#define PIN_CS2 17
#define PIN_CS3 18
#define PIN_RST 19

// Joystick module. Power it from 3.3V (NOT 5V) so the ADC stays in range.
// GPIO 36/39 are input-only ADC1 pins, which keep working with WiFi on.
#define PIN_JOY_X 36  // VP
#define PIN_JOY_Y 39  // VN
#define JOY_INVERT_X false
#define JOY_INVERT_Y false  // flip if "up" moves the plane down

// Buttons to GND (internal pull-ups are used).
#define PIN_BTN_A 21
#define PIN_BTN_B 22

// Passive buzzer (through a ~100 ohm resistor, or a transistor).
#define PIN_BUZZER 2
