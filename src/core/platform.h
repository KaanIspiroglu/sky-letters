#pragma once
// What the game needs from the hardware (or the PC simulator).
#include <stddef.h>
#include <stdint.h>

namespace sky {

class Platform {
 public:
  virtual ~Platform() {}
  virtual uint32_t millis() = 0;
  // Returns false if there is no valid save of exactly `len` bytes.
  virtual bool loadSave(void* data, size_t len) = 0;
  virtual void writeSave(const void* data, size_t len) = 0;
  // Start a square-wave tone; 0 = silence. Non-blocking.
  virtual void tone(uint16_t hz) = 0;
};

}  // namespace sky
