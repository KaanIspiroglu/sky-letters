// WebAssembly bridge: exposes the game to JavaScript.
// JS provides the platform (time, save storage, sound) as imports.
#include <stdint.h>

#include "../../src/core/gfx.h"
#include "../../src/core/input.h"
#include "../../src/game/game.h"

#define JS_IMPORT(name) __attribute__((import_module("env"), import_name(#name)))
#define JS_EXPORT(name) extern "C" __attribute__((export_name(#name)))

extern "C" {
JS_IMPORT(js_millis) uint32_t js_millis();
JS_IMPORT(js_load) int js_load(void* data, uint32_t len);
JS_IMPORT(js_save) void js_save(const void* data, uint32_t len);
JS_IMPORT(js_tone) void js_tone(uint32_t hz);
}

using namespace sky;

class WebPlatform : public Platform {
 public:
  uint32_t millis() override { return js_millis(); }
  bool loadSave(void* data, size_t len) override { return js_load(data, (uint32_t)len) != 0; }
  void writeSave(const void* data, size_t len) override { js_save(data, (uint32_t)len); }
  void tone(uint16_t hz) override { js_tone(hz); }
};

static WebPlatform platform;
static Game game(platform);
static Canvas canvas;
static InputTracker tracker;

JS_EXPORT(sky_init) void sky_init() { game.begin(); }

JS_EXPORT(sky_tick) void sky_tick(float x, float y, int a, int b) {
  RawInput r;
  r.x = x;
  r.y = y;
  r.a = a != 0;
  r.b = b != 0;
  game.tick(tracker.update(r));
}

// Returns a pointer to the 1536-byte frame (U8g2 page layout, see gfx.h).
JS_EXPORT(sky_draw) const uint8_t* sky_draw() {
  game.draw(canvas);
  return canvas.buf;
}

JS_EXPORT(sky_set_muted) void sky_set_muted(int m) { game.setMuted(m != 0); }
JS_EXPORT(sky_set_god) void sky_set_god(int g) { game.debugGod = g != 0; }
JS_EXPORT(sky_width) int sky_width() { return SCREEN_W; }
JS_EXPORT(sky_height) int sky_height() { return SCREEN_H; }
