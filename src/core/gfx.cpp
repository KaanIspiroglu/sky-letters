#include "gfx.h"

#include <string.h>

namespace sky {

extern const uint8_t FONT5X7[95][5];
extern const uint8_t FONT_SPECIAL[9][5];

static const uint8_t* glyphFor(char ch) {
  unsigned char c = (unsigned char)ch;
  if (c >= 32 && c <= 126) return FONT5X7[c - 32];
  if (c >= 1 && c <= 8) return FONT_SPECIAL[c];
  return FONT5X7['?' - 32];
}

void Canvas::clear() { memset(buf, 0, sizeof buf); }

void Canvas::pixel(int x, int y, bool on) {
  if ((unsigned)x >= (unsigned)SCREEN_W || (unsigned)y >= (unsigned)SCREEN_H) return;
  uint8_t& b = buf[(y >> 3) * SCREEN_W + x];
  uint8_t mask = (uint8_t)(1u << (y & 7));
  if (on)
    b |= mask;
  else
    b &= (uint8_t)~mask;
}

bool Canvas::get(int x, int y) const {
  if ((unsigned)x >= (unsigned)SCREEN_W || (unsigned)y >= (unsigned)SCREEN_H) return false;
  return buf[(y >> 3) * SCREEN_W + x] & (1u << (y & 7));
}

void Canvas::hline(int x, int y, int w, bool on) {
  for (int i = 0; i < w; i++) pixel(x + i, y, on);
}

void Canvas::vline(int x, int y, int h, bool on) {
  for (int i = 0; i < h; i++) pixel(x, y + i, on);
}

void Canvas::line(int x0, int y0, int x1, int y1, bool on) {
  int dx = x1 > x0 ? x1 - x0 : x0 - x1;
  int dy = y1 > y0 ? y0 - y1 : y1 - y0;  // negative
  int sx = x0 < x1 ? 1 : -1;
  int sy = y0 < y1 ? 1 : -1;
  int err = dx + dy;
  for (;;) {
    pixel(x0, y0, on);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) {
      err += dy;
      x0 += sx;
    }
    if (e2 <= dx) {
      err += dx;
      y0 += sy;
    }
  }
}

void Canvas::rect(int x, int y, int w, int h, bool on) {
  if (w <= 0 || h <= 0) return;
  hline(x, y, w, on);
  hline(x, y + h - 1, w, on);
  vline(x, y, h, on);
  vline(x + w - 1, y, h, on);
}

void Canvas::fillRect(int x, int y, int w, int h, bool on) {
  for (int j = 0; j < h; j++) hline(x, y + j, w, on);
}

void Canvas::invertRect(int x, int y, int w, int h) {
  for (int j = y; j < y + h; j++)
    for (int i = x; i < x + w; i++) pixel(i, j, !get(i, j));
}

void Canvas::ditherHLine(int x, int y, int w) {
  for (int i = 0; i < w; i++)
    if (((x + i + y) & 1) == 0) pixel(x + i, y, true);
}

void Canvas::sprite(const Sprite& s, int x, int y, bool flipX, int scale) {
  for (int r = 0; r < s.h; r++) {
    const char* row = s.rows[r];
    for (int c = 0; c < s.w; c++) {
      char ch = row[flipX ? s.w - 1 - c : c];
      if (ch != '#' && ch != '-') continue;
      bool on = ch == '#';
      if (scale == 1)
        pixel(x + c, y + r, on);
      else
        fillRect(x + c * scale, y + r * scale, scale, scale, on);
    }
  }
}

int Canvas::textN(int x, int y, const char* s, int n, bool on, int scale) {
  for (int i = 0; s[i] && (n < 0 || i < n); i++) {
    const uint8_t* g = glyphFor(s[i]);
    for (int col = 0; col < 5; col++) {
      uint8_t bits = g[col];
      for (int row = 0; row < 8; row++) {
        if (!(bits & (1u << row))) continue;
        if (scale == 1)
          pixel(x + col, y + row, on);
        else
          fillRect(x + col * scale, y + row * scale, scale, scale, on);
      }
    }
    x += 6 * scale;
  }
  return x;
}

int Canvas::text(int x, int y, const char* s, bool on, int scale) {
  return textN(x, y, s, -1, on, scale);
}

int Canvas::textWidth(const char* s, int scale) {
  int n = (int)strlen(s);
  return n == 0 ? 0 : (n * 6 - 1) * scale;
}

void Canvas::textCenter(int y, const char* s, bool on, int scale) {
  text((SCREEN_W - textWidth(s, scale)) / 2, y, s, on, scale);
}

void Canvas::textRight(int xRight, int y, const char* s, bool on) {
  text(xRight - textWidth(s), y, s, on);
}

void Canvas::bar(int x, int y, int w, int h, int value, int max) {
  rect(x, y, w, h);
  if (max <= 0) return;
  if (value < 0) value = 0;
  if (value > max) value = max;
  int fill = (w - 4) * value / max;
  fillRect(x + 2, y + 2, fill, h - 4);
}

int wrapText(const char* text, int maxCols, TextLine* out, int maxLines) {
  int n = 0;
  const char* p = text;
  while (*p && n < maxLines) {
    const char* lastSpace = nullptr;
    int col = 0;
    while (p[col] && p[col] != '\n' && col < maxCols) {
      if (p[col] == ' ') lastSpace = p + col;
      col++;
    }
    if (!p[col] || p[col] == '\n') {
      // Rest of the line fits.
      out[n++] = {p, (uint8_t)col};
      p += col;
      if (*p == '\n') p++;
      continue;
    }
    if (p[col] == ' ') {
      // Breaks exactly at the width limit.
      out[n++] = {p, (uint8_t)col};
      p += col + 1;
    } else if (lastSpace) {
      out[n++] = {p, (uint8_t)(lastSpace - p)};
      p = lastSpace + 1;
    } else {
      // A single word longer than the line: hard break.
      out[n++] = {p, (uint8_t)maxCols};
      p += maxCols;
    }
  }
  return n;
}

}  // namespace sky
