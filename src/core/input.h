#pragma once
// Joystick + 2 buttons. Platforms fill RawInput; InputTracker turns it into
// edges and menu "pulses" (with auto-repeat) that the game consumes.

namespace sky {

struct RawInput {
  float x = 0;  // -1 left .. +1 right
  float y = 0;  // -1 up   .. +1 down
  bool a = false;
  bool b = false;
};

struct Input {
  float x = 0, y = 0;
  bool a = false, b = false;                // held
  bool aPressed = false, bPressed = false;  // went down this frame
  bool up = false, down = false, left = false, right = false;  // menu pulses
};

class InputTracker {
 public:
  Input update(const RawInput& r) {
    Input in;
    in.x = r.x;
    in.y = r.y;
    in.a = r.a;
    in.b = r.b;
    in.aPressed = r.a && !prevA_;
    in.bPressed = r.b && !prevB_;
    prevA_ = r.a;
    prevB_ = r.b;

    // Dominant direction beyond the threshold: 0 up, 1 down, 2 left, 3 right.
    int dir = -1;
    const float T = 0.5f;
    float ax = r.x < 0 ? -r.x : r.x, ay = r.y < 0 ? -r.y : r.y;
    if (ay >= ax && ay > T) dir = r.y < 0 ? 0 : 1;
    else if (ax > T) dir = r.x < 0 ? 2 : 3;

    bool pulse = false;
    if (dir != dir_) {
      dir_ = dir;
      held_ = 0;
      pulse = dir >= 0;
    } else if (dir >= 0) {
      held_++;
      pulse = held_ >= 12 && (held_ - 12) % 4 == 0;
    }
    if (pulse) {
      in.up = dir == 0;
      in.down = dir == 1;
      in.left = dir == 2;
      in.right = dir == 3;
    }
    return in;
  }

 private:
  bool prevA_ = false, prevB_ = false;
  int dir_ = -1;
  int held_ = 0;
};

}  // namespace sky
