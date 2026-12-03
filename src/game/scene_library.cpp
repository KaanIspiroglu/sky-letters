// Aircraft library: every aircraft seen or flown, with real specs.
#include <stdio.h>

#include "game.h"

namespace sky {

static constexpr int LIB_ROWS = 5;
static constexpr int DETAIL_ROWS = 4;
static constexpr int DETAIL_COLS = 31;
static constexpr int MAX_DETAIL_LINES = 40;

static int countSpotted(uint32_t mask) {
  int n = 0;
  for (int i = 0; i < AC_COUNT; i++) n += mask >> i & 1;
  return n;
}

void Game::tickLibrary(const Input& in) {
  if (in.bPressed) {
    go(Scene::Hangar);
    return;
  }
  if (in.up && menu_ > 0) {
    menu_--;
    sfxMove();
  }
  if (in.down && menu_ < AC_COUNT - 1) {
    menu_++;
    sfxMove();
  }
  if (menu_ < scroll_) scroll_ = menu_;
  if (menu_ >= scroll_ + LIB_ROWS) scroll_ = menu_ - LIB_ROWS + 1;
  libSel_ = menu_;
  if (in.aPressed) {
    if (save_.spotted >> menu_ & 1) {
      sfxSelect();
      go(Scene::LibDetail);
    } else {
      sfxDeny();
      toast("Not discovered yet");
    }
  }
}

void Game::drawLibrary(Canvas& c) {
  char buf[24];
  snprintf(buf, sizeof buf, "%d/%d", countSpotted(save_.spotted), AC_COUNT);
  drawHeader(c, "AIRCRAFT LIBRARY", buf);
  for (int r = 0; r < LIB_ROWS && scroll_ + r < AC_COUNT; r++) {
    int i = scroll_ + r;
    int y = 12 + r * 10;
    const AircraftInfo& a = AIRCRAFT[i];
    c.text(2, y, i == menu_ ? G_CURSOR : " ");
    if (!(save_.spotted >> i & 1)) {
      c.text(10, y, "????????");
      continue;
    }
    c.text(10, y, a.shortName);
    const char* tag = (save_.owned >> i & 1) ? "OWNED" : a.playable ? "IN SHOP" : "ENEMY";
    c.textRight(188, y, tag);
  }
  if (scroll_ + LIB_ROWS >= AC_COUNT) {
    int y = 12 + (AC_COUNT - scroll_) * 10;
    if (y < 56) c.text(10, y, "More in future eras...");
  }
}

int Game::libLines(char* buf, int bufLen, TextLine* out, int max) const {
  const AircraftInfo& a = AIRCRAFT[libSel_];
  snprintf(buf, bufLen,
           "Engine: %s\nTop speed: %s\nFirst flight: %s\nWingspan: %s\n"
           "Armament: %s\n\n%s",
           a.engine, a.topSpeed, a.firstFlight, a.wingspan, a.armament, a.note);
  return wrapText(buf, DETAIL_COLS, out, max);
}

void Game::tickLibDetail(const Input& in) {
  char buf[512];
  TextLine lines[MAX_DETAIL_LINES];
  int n = libLines(buf, sizeof buf, lines, MAX_DETAIL_LINES);
  int maxScroll = n > DETAIL_ROWS ? n - DETAIL_ROWS : 0;
  if (in.up && scroll_ > 0) scroll_--;
  if (in.down && scroll_ < maxScroll) scroll_++;
  if (in.bPressed) go(Scene::Library);
}

void Game::drawLibDetail(Canvas& c) {
  const AircraftInfo& a = AIRCRAFT[libSel_];
  drawHeader(c, a.name);
  c.sprite(*a.sprite, 4, 13, false, 2);
  c.text(66, 12, a.country);
  c.text(66, 21, a.role);

  char buf[512];
  TextLine lines[MAX_DETAIL_LINES];
  int n = libLines(buf, sizeof buf, lines, MAX_DETAIL_LINES);
  c.ditherHLine(0, 30, SCREEN_W);
  for (int r = 0; r < DETAIL_ROWS && scroll_ + r < n; r++) {
    const TextLine& l = lines[scroll_ + r];
    c.textN(2, 32 + r * 8, l.start, l.len);
  }
  if (scroll_ > 0) c.text(186, 32, G_UP);
  if (scroll_ + DETAIL_ROWS < n) c.text(186, 56, G_DOWN);
}

}  // namespace sky
