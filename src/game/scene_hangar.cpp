// Hangar (home screen) and workshop (aircraft + upgrades).
#include <stdio.h>

#include "game.h"

namespace sky {

static const char* const HANGAR_ITEMS[] = {"FLY", "SHOP", "LIBRARY", "MAIL", "REST"};
static constexpr int HANGAR_N = 5;

static int unreadLetters(const SaveData& s) {
  int n = 0;
  for (int i = 0; i < LETTER_COUNT && i < LETTER_SLOTS; i++)
    if ((s.lettersUnlocked >> i & 1) && !(s.lettersRead >> i & 1)) n++;
  return n;
}

void Game::tickHangar(const Input& in) {
  if (in.left && menu_ > 0) {
    menu_--;
    sfxMove();
  }
  if (in.right && menu_ < HANGAR_N - 1) {
    menu_++;
    sfxMove();
  }
  hangarMenu_ = menu_;
  if (!in.aPressed) return;
  sfxSelect();
  switch (menu_) {
    case 0: go(Scene::Missions); break;
    case 1: go(Scene::Shop); break;
    case 2: go(Scene::Library); break;
    case 3: go(Scene::Mail); break;
    case 4: {
      int e = save_.energy + 40;
      save_.energy = (uint8_t)(e > 100 ? 100 : e);
      addMorale(5);
      save_.day++;
      persist();
      char msg[32];
      snprintf(msg, sizeof msg, "You rested. Day %d", save_.day);
      toast(msg);
      break;
    }
  }
}

void Game::drawHangar(Canvas& c) {
  char buf[32];
  snprintf(buf, sizeof buf, "$%ld", (long)save_.budget);
  char day[24];
  snprintf(day, sizeof day, "HANGAR  DAY %d", save_.day);
  drawHeader(c, day, buf);

  // Aircraft on display, gently bobbing.
  const AircraftInfo& ac = AIRCRAFT[save_.aircraft];
  int bob = (frame_ / 20) % 2;
  c.sprite(*ac.sprite, 8, 15 + bob, false, 2);
  c.text(8, 33, ac.shortName);

  // Stats
  c.text(84, 13, "ENERGY");
  c.bar(128, 13, 60, 7, save_.energy, 100);
  c.text(84, 23, "MORALE");
  c.bar(128, 23, 60, 7, save_.morale, 100);
  snprintf(buf, sizeof buf, "REP %d", save_.reputation);
  c.text(84, 33, buf);
  int unread = unreadLetters(save_);
  if (unread && (frame_ / 15) % 2 == 0) {
    snprintf(buf, sizeof buf, G_MAIL " %d new", unread);
    c.textRight(188, 33, buf);
  }

  // Menu bar
  c.hline(0, 44, SCREEN_W);
  int total = 0;
  for (int i = 0; i < HANGAR_N; i++) total += Canvas::textWidth(HANGAR_ITEMS[i]);
  int gap = (SCREEN_W - total) / (HANGAR_N + 1);
  int x = gap;
  for (int i = 0; i < HANGAR_N; i++) {
    int w = Canvas::textWidth(HANGAR_ITEMS[i]);
    c.text(x, 50, HANGAR_ITEMS[i]);
    if (i == menu_) c.invertRect(x - 2, 48, w + 4, 11);
    x += w + gap;
  }
}

// ------------------------------------------------------------------- shop --

static int nextPlayable(int from, int dir) {
  int i = from;
  for (int n = 0; n < AC_COUNT; n++) {
    i = (i + dir + AC_COUNT) % AC_COUNT;
    if (AIRCRAFT[i].playable) return i;
  }
  return from;
}

void Game::tickShop(const Input& in) {
  if (in.bPressed) {
    go(Scene::Hangar);
    return;
  }
  if (in.up && menu_ > 0) {
    menu_--;
    sfxMove();
  }
  if (in.down && menu_ < UPG_COUNT) {
    menu_++;
    sfxMove();
  }
  if (menu_ == 0 && (in.left || in.right)) {
    shopAc_ = nextPlayable(shopAc_, in.left ? -1 : 1);
    sfxMove();
  }
  if (!in.aPressed) return;

  const AircraftInfo& ac = AIRCRAFT[shopAc_];
  bool owned = save_.owned >> shopAc_ & 1;
  char msg[48];
  if (menu_ == 0) {
    if (owned) {
      save_.aircraft = (uint8_t)shopAc_;
      snprintf(msg, sizeof msg, "Now flying the %s", ac.shortName);
    } else if (save_.reputation < ac.repNeeded) {
      snprintf(msg, sizeof msg, "Needs %d reputation", ac.repNeeded);
      sfxDeny();
      toast(msg);
      return;
    } else if (save_.budget < ac.price) {
      sfxDeny();
      toast("Not enough money");
      return;
    } else {
      save_.budget -= ac.price;
      save_.owned |= 1u << shopAc_;
      save_.aircraft = (uint8_t)shopAc_;
      snprintf(msg, sizeof msg, "Bought the %s!", ac.shortName);
    }
  } else {
    int u = menu_ - 1;
    uint8_t& lvl = save_.upgrades[shopAc_][u];
    int cost = upgradeCost(lvl);
    if (!owned) {
      sfxDeny();
      toast("Buy this aircraft first");
      return;
    }
    if (lvl >= UPG_MAX) {
      sfxDeny();
      toast("Already maxed out");
      return;
    }
    if (save_.budget < cost) {
      sfxDeny();
      toast("Not enough money");
      return;
    }
    save_.budget -= cost;
    lvl++;
    snprintf(msg, sizeof msg, "%s upgraded to Lv %d", UPGRADE_NAMES[u], lvl);
  }
  sfxSelect();
  persist();
  toast(msg);
}

void Game::drawShop(Canvas& c) {
  char buf[40];
  snprintf(buf, sizeof buf, "$%ld", (long)save_.budget);
  drawHeader(c, "WORKSHOP", buf);

  const AircraftInfo& ac = AIRCRAFT[shopAc_];
  bool owned = save_.owned >> shopAc_ & 1;

  // Row 0: aircraft picker
  c.text(2, 12, menu_ == 0 ? G_CURSOR : " ");
  snprintf(buf, sizeof buf, "<%s>", ac.shortName);
  c.text(10, 12, buf);
  if (shopAc_ == save_.aircraft)
    snprintf(buf, sizeof buf, "FLYING");
  else if (owned)
    snprintf(buf, sizeof buf, "OWNED");
  else
    snprintf(buf, sizeof buf, "$%ld REP %d", (long)ac.price, ac.repNeeded);
  c.textRight(188, 12, buf);

  // Rows 1..3: upgrades
  for (int u = 0; u < UPG_COUNT; u++) {
    int y = 22 + u * 9;
    int lvl = save_.upgrades[shopAc_][u];
    c.text(2, y, menu_ == u + 1 ? G_CURSOR : " ");
    c.text(10, y, UPGRADE_NAMES[u]);
    for (int i = 0; i < UPG_MAX; i++) {
      if (i < lvl)
        c.fillRect(64 + i * 8, y + 1, 6, 6);
      else
        c.rect(64 + i * 8, y + 1, 6, 6);
    }
    if (lvl >= UPG_MAX)
      c.textRight(188, y, "MAX");
    else {
      snprintf(buf, sizeof buf, "$%d", upgradeCost(lvl));
      c.textRight(188, y, buf);
    }
  }

  // Resulting stats
  Stats s = stats(shopAc_);
  c.hline(0, 50, SCREEN_W);
  snprintf(buf, sizeof buf, "SPD %d AGI %d GUN %d ARM %d", s.speed, s.agility, s.firepower,
           s.armor);
  c.textCenter(54, buf);
}

}  // namespace sky
