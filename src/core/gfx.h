#pragma once
// 1-bit canvas for a 192x64 monochrome display.
//
// The buffer uses the same layout as U8g2 / KS0108 controllers: 8 "pages" of
// 8 pixel rows, one byte per column per page, LSB = top pixel. That lets the
// ESP32 build memcpy() it straight into U8g2's buffer.
#include <stddef.h>
#include <stdint.h>

namespace sky {

constexpr int SCREEN_W = 192;
constexpr int SCREEN_H = 64;

// Special glyphs usable inside strings, e.g. "Love " G_HEART.
// Keep them as separate literals: "\x01" "A", never "\x01A".
#define G_HEART "\x01"
#define G_STAR "\x02"
#define G_STAR0 "\x03"
#define G_MAIL "\x04"
#define G_CURSOR "\x05"
#define G_UP "\x06"
#define G_DOWN "\x07"
#define G_HEART0 "\x08"

// Sprite drawn from text rows, so pixel art stays easy to edit:
//   '#' = pixel on, '-' = pixel forced off, anything else = transparent.
struct Sprite {
  uint8_t w, h;
  const char* const* rows;
};

struct TextLine {
  const char* start;
  uint8_t len;
};

// Word-wraps `text` into lines of at most `maxCols` characters.
// Honors '\n'. Returns the number of lines written to `out`.
int wrapText(const char* text, int maxCols, TextLine* out, int maxLines);

class Canvas {
 public:
  static constexpr size_t BUF_SIZE = SCREEN_W * SCREEN_H / 8;
  uint8_t buf[BUF_SIZE];

  void clear();
  void pixel(int x, int y, bool on = true);
  bool get(int x, int y) const;

  void hline(int x, int y, int w, bool on = true);
  void vline(int x, int y, int h, bool on = true);
  void line(int x0, int y0, int x1, int y1, bool on = true);
  void rect(int x, int y, int w, int h, bool on = true);
  void fillRect(int x, int y, int w, int h, bool on = true);
  void invertRect(int x, int y, int w, int h);
  // Every other pixel: reads as a lighter "grey" line.
  void ditherHLine(int x, int y, int w);

  void sprite(const Sprite& s, int x, int y, bool flipX = false, int scale = 1);

  // Text uses a 5x7 font with a 6px advance and 8px line height.
  int text(int x, int y, const char* s, bool on = true, int scale = 1);
  int textN(int x, int y, const char* s, int n, bool on = true, int scale = 1);
  void textCenter(int y, const char* s, bool on = true, int scale = 1);
  void textRight(int xRight, int y, const char* s, bool on = true);
  static int textWidth(const char* s, int scale = 1);

  // Outlined progress bar, filled proportionally to value/max.
  void bar(int x, int y, int w, int h, int value, int max);
};

}  // namespace sky
