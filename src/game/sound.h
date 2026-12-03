#pragma once
// Tiny frame-based sound player for a single buzzer.
#include <stdint.h>

#include "../core/platform.h"

namespace sky {

struct Note {
  uint16_t hz;     // 0 = rest
  uint8_t frames;  // 0 terminates a melody
};

class Sound {
 public:
  explicit Sound(Platform& pf) : pf_(pf) {}

  // Short effect; overrides the melody while it plays.
  void sfx(uint16_t hz, uint8_t frames) {
    sfxHz_ = hz;
    sfxT_ = frames;
  }
  void melody(const Note* notes) {
    mel_ = notes;
    melIdx_ = 0;
    melT_ = notes ? notes[0].frames : 0;
  }
  void setMuted(bool m) { muted_ = m; }

  void update() {
    uint16_t want = 0;
    if (mel_) {
      if (melT_ <= 0) {
        melIdx_++;
        if (mel_[melIdx_].frames == 0) {
          mel_ = nullptr;
        } else {
          melT_ = mel_[melIdx_].frames;
        }
      }
      if (mel_) {
        want = mel_[melIdx_].hz;
        melT_--;
      }
    }
    if (sfxT_ > 0) {
      want = sfxHz_;
      sfxT_--;
    }
    if (muted_) want = 0;
    if (want != cur_) {
      pf_.tone(want);
      cur_ = want;
    }
  }

 private:
  Platform& pf_;
  const Note* mel_ = nullptr;
  int melIdx_ = 0, melT_ = 0;
  uint16_t sfxHz_ = 0;
  int sfxT_ = 0;
  uint16_t cur_ = 0;
  bool muted_ = false;
};

}  // namespace sky
