#pragma once
// Minimal float math for the freestanding WebAssembly build.

static inline float fabsf(float x) { return __builtin_fabsf(x); }
static inline float sqrtf(float x) { return __builtin_sqrtf(x); }  // f32.sqrt

static inline float sinf(float x) {
  // Reduce to [-pi, pi], then a 7th-order odd polynomial on [-pi/2, pi/2].
  const float PI = 3.14159265f, TWO_PI = 6.28318531f;
  x -= TWO_PI * __builtin_floorf((x + PI) / TWO_PI);
  if (x > PI / 2) x = PI - x;
  else if (x < -PI / 2) x = -PI - x;
  float x2 = x * x;
  return x * (1.0f - x2 / 6.0f * (1.0f - x2 / 20.0f * (1.0f - x2 / 42.0f)));
}

static inline float cosf(float x) { return sinf(x + 1.57079633f); }

static inline long lroundf(float x) { return (long)(x >= 0 ? x + 0.5f : x - 0.5f); }
