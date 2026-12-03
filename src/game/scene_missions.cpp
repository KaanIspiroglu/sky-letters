// Mission list, briefing, and the results screen after a flight.
#include <stdio.h>

#include "game.h"

namespace sky {

static constexpr int ENERGY_PER_MISSION = 30;

static const Note MELODY_WIN[] = {{784, 4}, {1047, 4}, {1319, 4}, {1568, 10}, {0, 0}};
static const Note MELODY_LOSE[] = {{784, 6}, {659, 6}, {523, 12}, {0, 0}};

void Game::tickMissions(const Input& in) {
  if (in.bPressed) {
    go(Scene::Hangar);
    return;
  }
  if (in.up && menu_ > 0) {
    menu_--;
    sfxMove();
  }
  if (in.down && menu_ < MISSION_COUNT - 1) {
    menu_++;
    sfxMove();
  }
  if (in.aPressed) {
    const MissionInfo& m = MISSIONS[menu_];
    if (save_.reputation < m.repNeeded) {
      char msg[32];
      snprintf(msg, sizeof msg, "Needs %d reputation", m.repNeeded);
      sfxDeny();
      toast(msg);
      return;
    }
    sfxSelect();
    sel_ = menu_;
    go(Scene::Briefing);
  }
}

void Game::drawMissions(Canvas& c) {
  char buf[40];
  snprintf(buf, sizeof buf, "REP %d", save_.reputation);
  drawHeader(c, "MISSIONS - 1940", buf);
  for (int i = 0; i < MISSION_COUNT; i++) {
    const MissionInfo& m = MISSIONS[i];
    int y = 13 + i * 11;
    bool locked = save_.reputation < m.repNeeded;
    c.text(2, y, menu_ == i ? G_CURSOR : " ");
    c.text(10, y, m.name);
    if (locked) {
      snprintf(buf, sizeof buf, "REP %d", m.repNeeded);
      c.textRight(188, y, buf);
    } else {
      int s = save_.stars[i];
      c.textRight(188, y, s >= 3 ? G_STAR G_STAR G_STAR
                          : s == 2 ? G_STAR G_STAR G_STAR0
                          : s == 1 ? G_STAR G_STAR0 G_STAR0
                                   : G_STAR0 G_STAR0 G_STAR0);
    }
  }
  c.ditherHLine(0, 47, SCREEN_W);
  c.textCenter(53, NEXT_ERA_TEASER);
}

void Game::tickBriefing(const Input& in) {
  if (in.bPressed) {
    go(Scene::Missions);
    menu_ = sel_;
    return;
  }
  if (in.aPressed) {
    if (save_.energy < ENERGY_PER_MISSION) {
      sfxDeny();
      toast("Too tired. Rest first!");
      return;
    }
    save_.energy -= ENERGY_PER_MISSION;
    persist();
    sfxSelect();
    go(Scene::Takeoff);
  }
}

void Game::drawBriefing(Canvas& c) {
  const MissionInfo& m = MISSIONS[sel_];
  drawHeader(c, m.name, m.date);
  TextLine lines[4];
  int n = wrapText(m.briefing, 31, lines, 4);
  for (int i = 0; i < n; i++) c.textN(2, 12 + i * 9, lines[i].start, lines[i].len);
  char buf[48];
  snprintf(buf, sizeof buf, "Stop %d bombers, max %d pass", m.bombers, m.maxLeak);
  c.text(2, 41, buf);
  c.hline(0, 51, SCREEN_W);
  snprintf(buf, sizeof buf, "A: TAKE OFF (-%d energy)", ENERGY_PER_MISSION);
  c.textCenter(55, buf);
}

// ---------------------------------------------------------------- results --

void Game::finishMission() {
  const MissionInfo& m = MISSIONS[sel_];
  res_ = {};
  res_.success = fl_.success;
  res_.bailed = fl_.bailed;
  res_.newLetter = -1;
  if (fl_.success) {
    res_.stars = 1 + (fl_.leaked == 0) + (fl_.damage <= 1);
    res_.reward = m.reward;
    res_.rep = m.repReward;
    addMorale(5);
  } else {
    res_.reward = m.reward / 4;
    res_.rep = 2;
    addMorale(-10);
  }
  res_.reward += fl_.bombersDown * 10 + fl_.fightersDown * 15 + fl_.tkBonus + fl_.lnBonus;
  save_.budget += res_.reward;
  save_.reputation += res_.rep;
  if (res_.stars > save_.stars[sel_]) save_.stars[sel_] = (uint8_t)res_.stars;
  if (fl_.success && m.letter >= 0 && m.letter < LETTER_COUNT &&
      !(save_.lettersUnlocked >> m.letter & 1)) {
    save_.lettersUnlocked |= 1u << m.letter;
    res_.newLetter = m.letter;
  }
  persist();
  sound_.melody(fl_.success ? MELODY_WIN : MELODY_LOSE);
}

void Game::tickResults(const Input& in) {
  if (!in.aPressed || frame_ < 20) return;
  sfxSelect();
  if (res_.newLetter >= 0) {
    letterId_ = res_.newLetter;
    letterOpen_ = false;
    letterBack_ = Scene::Hangar;
    go(Scene::Letter);
  } else {
    go(Scene::Hangar);
  }
}

void Game::drawResults(Canvas& c) {
  const MissionInfo& m = MISSIONS[sel_];
  const char* title = res_.success ? "MISSION COMPLETE"
                      : res_.bailed ? "BAILED OUT - SAFE"
                                    : "MISSION FAILED";
  c.fillRect(0, 0, SCREEN_W, 9);
  c.textCenter(1, title, false);

  char buf[48];
  snprintf(buf, sizeof buf, "Bombers down  %d/%d", fl_.bombersDown, m.bombers);
  c.text(4, 12, buf);
  snprintf(buf, sizeof buf, "Fighters down %d", fl_.fightersDown);
  c.text(4, 20, buf);
  snprintf(buf, sizeof buf, "Takeoff: %s", fl_.tkRating ? fl_.tkRating : "-");
  c.text(4, 28, buf);
  snprintf(buf, sizeof buf, "Landing: %s", res_.bailed ? "-" : fl_.lnRating ? fl_.lnRating : "-");
  c.text(4, 36, buf);

  c.text(4, 46, res_.stars >= 1 ? G_STAR : G_STAR0);
  c.text(12, 46, res_.stars >= 2 ? G_STAR : G_STAR0);
  c.text(20, 46, res_.stars >= 3 ? G_STAR : G_STAR0);
  snprintf(buf, sizeof buf, "+$%d  +%d REP", res_.reward, res_.rep);
  c.textRight(188, 46, buf);

  c.hline(0, 54, SCREEN_W);
  if (res_.newLetter >= 0 && (frame_ / 15) % 2 == 0)
    c.textCenter(56, G_MAIL " A letter arrived!");
  else if (res_.newLetter < 0)
    c.textCenter(56, "A: back to hangar");
}

}  // namespace sky
