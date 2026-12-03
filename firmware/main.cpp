// ESP32 entry point: hardware glue around the same game code the simulator runs.
#include <Arduino.h>
#include <Preferences.h>
#include <U8g2lib.h>
#include <string.h>

#include "../src/core/gfx.h"
#include "../src/core/input.h"
#include "../src/game/game.h"
#include "pins.h"

using namespace sky;

// KS0108 with three chip selects = 192x64. Full-frame buffer mode (_F).
U8G2_KS0108_ERM19264_F u8g2(U8G2_R0, PIN_D0, PIN_D1, PIN_D2, PIN_D3, PIN_D4, PIN_D5, PIN_D6,
                            PIN_D7, PIN_E, PIN_RS, PIN_CS1, PIN_CS2, PIN_CS3, PIN_RST);

class EspPlatform : public Platform {
 public:
  uint32_t millis() override { return ::millis(); }

  bool loadSave(void* data, size_t len) override {
    prefs_.begin("skyletters", true);
    bool ok = prefs_.getBytesLength("save") == len && prefs_.getBytes("save", data, len) == len;
    prefs_.end();
    return ok;
  }

  void writeSave(const void* data, size_t len) override {
    prefs_.begin("skyletters", false);
    prefs_.putBytes("save", data, len);
    prefs_.end();
  }

  void tone(uint16_t hz) override {
    if (hz)
      ::tone(PIN_BUZZER, hz);
    else
      ::noTone(PIN_BUZZER);
  }

 private:
  Preferences prefs_;
};

static EspPlatform platform;
static Game game(platform);
static Canvas canvas;
static InputTracker tracker;
static int joyCenterX = 2048, joyCenterY = 2048;

static int readAvg(int pin) {
  long sum = 0;
  for (int i = 0; i < 16; i++) sum += analogRead(pin);
  return (int)(sum / 16);
}

static float axis(int raw, int center, bool invert) {
  float v = (raw - center) / 1800.0f;
  if (v > 1) v = 1;
  if (v < -1) v = -1;
  if (v > -0.15f && v < 0.15f) v = 0;  // dead zone
  return invert ? -v : v;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BTN_A, INPUT_PULLUP);
  pinMode(PIN_BTN_B, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);
  analogReadResolution(12);

  // The stick must be untouched at power-up: this is its rest position.
  joyCenterX = readAvg(PIN_JOY_X);
  joyCenterY = readAvg(PIN_JOY_Y);

  u8g2.begin();
  game.begin();
  Serial.println("Sky Letters started");
}

void loop() {
  static uint32_t next = 0;
  uint32_t now = ::millis();
  if ((int32_t)(now - next) < 0) return;
  next += 1000 / Game::FPS;
  if ((int32_t)(now - next) > 200) next = now;  // don't try to catch up after a stall

  RawInput r;
  r.x = axis(analogRead(PIN_JOY_X), joyCenterX, JOY_INVERT_X);
  r.y = axis(analogRead(PIN_JOY_Y), joyCenterY, JOY_INVERT_Y);
  r.a = digitalRead(PIN_BTN_A) == LOW;
  r.b = digitalRead(PIN_BTN_B) == LOW;

  game.tick(tracker.update(r));
  game.draw(canvas);

  // Our canvas uses U8g2's page layout, so the frame copies straight in.
  memcpy(u8g2.getBufferPtr(), canvas.buf, sizeof canvas.buf);
  u8g2.sendBuffer();
}
