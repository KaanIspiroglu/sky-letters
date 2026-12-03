#include "game.h"

#include <stdio.h>
#include <string.h>

namespace sky {

static constexpr uint32_t SAVE_MAGIC = 0x534B594Cu;  // "SKYL"
static constexpr uint16_t SAVE_VERSION = 1;

Game::Game(Platform& pf) : pf_(pf), sound_(pf) {
  memset(&save_, 0, sizeof save_);
  memset(&fl_, 0, sizeof fl_);
  memset(&res_, 0, sizeof res_);
  toast_[0] = 0;
}

void Game::begin() {
  rng_ = pf_.millis() * 2654435761u + 0x9E3779B9u;
  if (!rng_) rng_ = 1;
  hasSave_ = pf_.loadSave(&save_, sizeof save_) && save_.magic == SAVE_MAGIC &&
             save_.version == SAVE_VERSION;
  if (!hasSave_) newGame();
  go(Scene::Title);
}

void Game::newGame() {
  memset(&save_, 0, sizeof save_);
  save_.magic = SAVE_MAGIC;
  save_.version = SAVE_VERSION;
  save_.day = 1;
  save_.budget = 100;
  save_.energy = 100;
  save_.morale = 60;
  save_.aircraft = AC_HURRICANE;
  save_.owned = 1u << AC_HURRICANE;
  save_.spotted = (1u << AC_HURRICANE) | (1u << AC_SPITFIRE);
  save_.lettersUnlocked = 1u;  // letter 0 waits at the start
}

void Game::persist() {
  pf_.writeSave(&save_, sizeof save_);
  hasSave_ = true;
}

uint32_t Game::rnd() {
  // xorshift32
  rng_ ^= rng_ << 13;
  rng_ ^= rng_ >> 17;
  rng_ ^= rng_ << 5;
  return rng_;
}

int Game::rndRange(int lo, int hi) { return lo + (int)(rnd() % (uint32_t)(hi - lo + 1)); }

float Game::rndf() { return (rnd() & 0xFFFF) / 65535.0f; }

Stats Game::stats(int ac) const {
  const AircraftInfo& a = AIRCRAFT[ac];
  const uint8_t* u = save_.upgrades[ac];
  return {a.speed + u[UPG_ENGINE], a.agility + u[UPG_ENGINE], a.firepower + 2 * u[UPG_GUNS],
          a.armor + 3 * u[UPG_ARMOR]};
}

void Game::addMorale(int d) {
  int m = save_.morale + d;
  save_.morale = (uint8_t)(m < 0 ? 0 : m > 100 ? 100 : m);
}

void Game::toast(const char* msg) {
  strncpy(toast_, msg, sizeof toast_ - 1);
  toast_[sizeof toast_ - 1] = 0;
  toastT_ = 60;
}

void Game::sfxMove() { sound_.sfx(1800, 1); }
void Game::sfxSelect() { sound_.sfx(2400, 2); }
void Game::sfxDeny() { sound_.sfx(180, 4); }

void Game::go(Scene s) {
  scene_ = s;
  frame_ = 0;
  menu_ = 0;
  scroll_ = 0;
  switch (s) {
    case Scene::Hangar: menu_ = hangarMenu_; break;
    case Scene::Takeoff: enterTakeoff(); break;
    case Scene::Flight: enterFlight(); break;
    case Scene::Landing: enterLanding(); break;
    case Scene::Library: menu_ = libSel_; break;
    case Scene::Mail: menu_ = mailSel_; break;
    case Scene::Letter: letterBoost_ = false; break;
    case Scene::Shop: shopAc_ = save_.aircraft; break;
    default: break;
  }
}

void Game::tick(const Input& in) {
  frame_++;
  if (toastT_ > 0) toastT_--;
  switch (scene_) {
    case Scene::Title: tickTitle(in); break;
    case Scene::Hangar: tickHangar(in); break;
    case Scene::Shop: tickShop(in); break;
    case Scene::Missions: tickMissions(in); break;
    case Scene::Briefing: tickBriefing(in); break;
    case Scene::Takeoff: tickTakeoff(in); break;
    case Scene::Flight: tickFlight(in); break;
    case Scene::Landing: tickLanding(in); break;
    case Scene::Results: tickResults(in); break;
    case Scene::Mail: tickMail(in); break;
    case Scene::Letter: tickLetter(in); break;
    case Scene::Library: tickLibrary(in); break;
    case Scene::LibDetail: tickLibDetail(in); break;
  }
  sound_.update();
}

void Game::draw(Canvas& c) {
  c.clear();
  switch (scene_) {
    case Scene::Title: drawTitle(c); break;
    case Scene::Hangar: drawHangar(c); break;
    case Scene::Shop: drawShop(c); break;
    case Scene::Missions: drawMissions(c); break;
    case Scene::Briefing: drawBriefing(c); break;
    case Scene::Takeoff: drawTakeoff(c); break;
    case Scene::Flight: drawFlight(c); break;
    case Scene::Landing: drawLanding(c); break;
    case Scene::Results: drawResults(c); break;
    case Scene::Mail: drawMail(c); break;
    case Scene::Letter: drawLetter(c); break;
    case Scene::Library: drawLibrary(c); break;
    case Scene::LibDetail: drawLibDetail(c); break;
  }
  drawToast(c);
}

void Game::drawHeader(Canvas& c, const char* title, const char* right) {
  c.fillRect(0, 0, SCREEN_W, 9);
  c.text(2, 1, title, false);
  if (right) c.textRight(SCREEN_W - 2, 1, right, false);
}

void Game::drawToast(Canvas& c) {
  if (toastT_ <= 0) return;
  int w = Canvas::textWidth(toast_) + 8;
  int x = (SCREEN_W - w) / 2;
  c.fillRect(x, 26, w, 13, false);
  c.rect(x, 26, w, 13);
  c.text(x + 4, 29, toast_);
}

// ------------------------------------------------------------------ title --

static const Note MELODY_TITLE[] = {{784, 4}, {1047, 4}, {1319, 4}, {1568, 8}, {0, 0}};

void Game::tickTitle(const Input& in) {
  if (frame_ == 1) sound_.melody(MELODY_TITLE);
  if (!hasSave_) {
    if (in.aPressed) {
      sfxSelect();
      persist();
      go(Scene::Hangar);
    }
    return;
  }
  if (confirm_) {
    if (in.aPressed) {
      newGame();
      persist();
      confirm_ = false;
      hangarMenu_ = 0;
      go(Scene::Hangar);
    } else if (in.bPressed) {
      confirm_ = false;
    }
    return;
  }
  if (in.up || in.down) {
    menu_ ^= 1;
    sfxMove();
  }
  if (in.aPressed) {
    sfxSelect();
    if (menu_ == 0)
      go(Scene::Hangar);
    else
      confirm_ = true;
  }
}

void Game::drawTitle(Canvas& c) {
  // A plane crosses the sky trailing hearts.
  int x = (int)(frame_ * 2 % (SCREEN_W + 80)) - 40;
  c.sprite(*AIRCRAFT[AC_HURRICANE].sprite, x, 3);
  for (int i = 1; i <= 3; i++) {
    int hx = x - i * 12;
    if ((frame_ / 6 + i) % 2) c.text(hx, 3 + (i % 2), G_HEART);
  }

  c.textCenter(16, "SKY LETTERS", true, 2);
  c.textCenter(34, DEDICATION);

  if (confirm_) {
    c.textCenter(47, "Erase save and restart?");
    c.textCenter(56, "A: yes   B: no");
  } else if (hasSave_) {
    c.text(66, 47, menu_ == 0 ? G_CURSOR : " ");
    c.text(76, 47, "Continue");
    c.text(66, 56, menu_ == 1 ? G_CURSOR : " ");
    c.text(76, 56, "New game");
  } else if ((frame_ / 15) % 2 == 0) {
    c.textCenter(52, "Press A");
  }
}

}  // namespace sky
