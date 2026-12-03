// Takeoff, the air battle itself, and landing.
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "game.h"

namespace sky {

static constexpr int PLAY_TOP = 11;
static constexpr int GROUND_Y = 58;

// Takeoff: rotate (pull up) inside the VR window.
static constexpr float VR_LO = 70, VR_HI = 88, VR_BEST = 78;

// Landing
static constexpr int RUNWAY_LEN = 110;
static constexpr int WHEEL_X = 39;  // screen x of the main wheels
static constexpr float GS_SLOPE = 0.13f;
static constexpr float LAND_SPEED = 1.6f;

static float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

static int posMod(int a, int m) { return ((a % m) + m) % m; }

static void drawClouds(Canvas& c, const Cloud* clouds, int n) {
  for (int i = 0; i < n; i++) {
    const Cloud& k = clouds[i];
    int x = (int)k.x;
    c.ditherHLine(x + 3, k.y, k.w - 6);
    c.ditherHLine(x, k.y + 1, k.w);
    c.ditherHLine(x + 1, k.y + 2, k.w - 2);
  }
}

void Game::hud(const char* msg) {
  fl_.hudMsg = msg;
  fl_.hudT = 60;
}

static void drawHudMsg(Canvas& c, const FlightState& f, int y) {
  if (f.hudT <= 0 || !f.hudMsg) return;
  int w = Canvas::textWidth(f.hudMsg) + 6;
  int x = (SCREEN_W - w) / 2;
  c.fillRect(x, y, w, 11);
  c.text(x + 3, y + 2, f.hudMsg, false);
}

void Game::drawSky(Canvas& c, Terrain t, float scroll) {
  drawClouds(c, fl_.clouds, FlightState::MAX_CLOUDS);
  int s = (int)scroll;
  switch (t) {
    case TER_SEA:
      for (int x = 0; x < SCREEN_W; x++) {
        if (posMod(x + s / 2, 9) < 3) c.pixel(x, 59);
        if (posMod(x + s, 13) < 4) c.pixel(x, 62);
      }
      // Convoy ships, slower than the foreground (parallax).
      for (int i = 0; i < 2; i++) {
        int sx = posMod(i * 130 - (int)(scroll * 0.4f), 260) - 30;
        c.sprite(SPR_SHIP, sx, 55);
      }
      break;
    case TER_FIELDS:
      c.hline(0, 59, SCREEN_W);
      c.ditherHLine(0, 61, SCREEN_W);
      for (int i = 0; i < 7; i++) {
        int tx = posMod(i * 37 - s, 7 * 37) - 20;
        c.sprite(SPR_TREE, tx, 56);
      }
      break;
    case TER_CITY: {
      int cs = (int)(scroll * 0.5f);
      for (int x = 0; x < SCREEN_W; x++) {
        int wx = x + cs;
        uint32_t b = (uint32_t)(wx / 9) * 2654435761u;
        int h = 3 + (int)((b >> 13) % 7);
        c.pixel(x, 63 - h);
        if (wx % 9 == 0) c.vline(x, 63 - h, h + 1);
      }
      break;
    }
  }
}

// ---------------------------------------------------------------- takeoff --

void Game::enterTakeoff() {
  memset(&fl_, 0, sizeof fl_);
  fl_.tkPull = true;  // the A press that started the mission must be released first
}

void Game::tickTakeoff(const Input& in) {
  FlightState& f = fl_;
  if (f.hudT > 0) f.hudT--;
  bool pullNow = in.y < -0.5f || in.a;
  bool pullEdge = pullNow && !f.tkPull;
  f.tkPull = pullNow;

  if (!f.tkRotated) {
    f.tkSpeed += 0.7f;
    bool rotate = false;
    if (pullEdge && f.tkSpeed < VR_LO) {
      hud("Too slow! Wait for VR");
      f.tkEarly = true;
      sfxDeny();
    } else if (pullEdge) {
      rotate = true;
    }
    if (f.tkSpeed >= 100) {
      f.tkSpeed = 100;
      rotate = true;
    }
    if (rotate) {
      f.tkRotated = true;
      f.tkRotateFrame = (int)frame_;
      float d = fabsf(f.tkSpeed - VR_BEST);
      if (f.tkSpeed >= 100 || f.tkSpeed > VR_HI) {
        f.tkRating = "Late";
        f.tkBonus = 0;
      } else if (d <= 3 && !f.tkEarly) {
        f.tkRating = "Perfect";
        f.tkBonus = 30;
      } else {
        f.tkRating = "Good";
        f.tkBonus = 15;
      }
      sound_.sfx(f.tkBonus >= 30 ? 2000 : 1200, 5);
    }
  } else {
    if (f.tkSpeed < 120) f.tkSpeed += 0.3f;
    f.tkY += 0.4f + ((int)frame_ - f.tkRotateFrame) * 0.02f;
    if ((int)frame_ - f.tkRotateFrame > 60) go(Scene::Flight);
  }
  f.scroll += f.tkSpeed * 0.06f;
}

void Game::drawTakeoff(Canvas& c) {
  const FlightState& f = fl_;
  char buf[24];

  // Speed tape with the VR window marked under it.
  const int bx = 36, bw = 112;
  c.text(2, 1, "SPEED");
  c.bar(bx, 1, bw, 7, (int)f.tkSpeed, 100);
  int x1 = bx + 2 + (int)((bw - 4) * VR_LO / 100);
  int x2 = bx + 2 + (int)((bw - 4) * VR_HI / 100);
  int xb = bx + 2 + (int)((bw - 4) * VR_BEST / 100);
  c.vline(x1, 9, 2);
  c.vline(x2, 9, 2);
  c.hline(x1, 10, x2 - x1 + 1);
  c.text(xb - 5, 12, "VR");
  snprintf(buf, sizeof buf, "%3dKT", (int)f.tkSpeed);
  c.textRight(SCREEN_W - 1, 1, buf);

  // Runway and a fence going past.
  c.hline(0, GROUND_Y, SCREEN_W);
  c.hline(0, 63, SCREEN_W);
  int off = posMod((int)f.scroll, 16);
  for (int x = -off; x < SCREEN_W; x += 16) c.hline(x, 61, 8);
  // Distant fence (parallax), well above the plane.
  int off2 = posMod((int)(f.scroll * 0.5f), 24);
  c.ditherHLine(0, 45, SCREEN_W);
  for (int x = -off2; x < SCREEN_W; x += 24) c.vline(x, 44, 4);

  const Sprite& sp = *AIRCRAFT[save_.aircraft].sprite;
  c.sprite(sp, 40, GROUND_Y - sp.h - (int)f.tkY);

  if (!f.tkRotated) {
    bool inWindow = f.tkSpeed >= VR_LO && f.tkSpeed <= VR_HI;
    if (inWindow) {
      if ((frame_ / 4) % 2 == 0) c.textCenter(26, "PULL UP NOW!");
    } else {
      c.textCenter(26, "Pull UP at VR");
    }
  } else {
    snprintf(buf, sizeof buf, "%s rotation!", f.tkRating);
    c.textCenter(26, buf);
  }
  drawHudMsg(c, f, 36);
}

// ----------------------------------------------------------------- flight --

void Game::enterFlight() {
  FlightState& f = fl_;
  memset(f.bullets, 0, sizeof f.bullets);
  memset(f.enemies, 0, sizeof f.enemies);
  memset(f.parts, 0, sizeof f.parts);
  f.px = 20;
  f.py = 30;
  Stats s = stats(save_.aircraft);
  f.mvX = 0.7f + 0.08f * s.speed;
  f.mvY = 0.9f + 0.09f * s.agility;
  f.fireDelay = 11 - s.firepower / 2;
  if (f.fireDelay < 3) f.fireDelay = 3;
  f.maxHp = 2 + s.armor / 3 + (save_.morale >= 70 ? 1 : 0);
  f.hp = f.maxHp;
  f.fireCd = f.invuln = f.damage = 0;
  f.scroll = 0;
  f.spawnT = 45;
  f.bombersSpawned = f.fightersSpawned = f.bombersDown = f.fightersDown = f.leaked = 0;
  f.ended = f.success = f.bailed = false;
  f.endT = 0;
  for (int i = 0; i < FlightState::MAX_CLOUDS; i++) {
    Cloud& k = f.clouds[i];
    k.x = (float)rndRange(0, SCREEN_W);
    k.y = (int8_t)rndRange(PLAY_TOP, 44);
    k.w = (uint8_t)rndRange(14, 30);
    k.layer = (uint8_t)(i % 2);
  }
  hud("Stop the bombers!");
}

void Game::spawnEnemy(uint8_t kind, float x, float y) {
  const MissionInfo& m = MISSIONS[sel_];
  for (Enemy& e : fl_.enemies) {
    if (e.active) continue;
    e = {};
    e.active = true;
    e.kind = kind;
    e.x = x;
    e.y = e.baseY = y;
    if (kind == 0) {
      e.vx = -(0.3f + 0.06f * m.difficulty);
      e.hp = (int8_t)(5 + m.difficulty);
      e.fireT = (int16_t)rndRange(40, 100);
    } else {
      e.vx = -(1.4f + 0.15f * m.difficulty);
      e.hp = 3;
      e.fireT = (int16_t)rndRange(10, 30);
    }
    save_.spotted |= 1u << (kind ? m.enemyFighter : m.enemyBomber);
    return;
  }
}

void Game::fireBullet(float x, float y, float vx, float vy, bool enemy) {
  for (Bullet& b : fl_.bullets) {
    if (b.active) continue;
    b = {x, y, vx, vy, true, enemy};
    return;
  }
}

void Game::explode(float x, float y, int n) {
  for (Particle& p : fl_.parts) {
    if (n <= 0) break;
    if (p.active) continue;
    float a = rndf() * 6.2832f;
    float sp = 0.3f + rndf() * 1.2f;
    p = {x, y, cosf(a) * sp, sinf(a) * sp, (uint8_t)rndRange(12, 24), true};
    n--;
  }
}

void Game::hitPlayer() {
  FlightState& f = fl_;
  if (f.ended || f.invuln > 0 || debugGod) return;
  f.hp--;
  f.damage++;
  f.invuln = 45;
  explode(f.px + 9, f.py + 3, 5);
  sound_.sfx(90, 6);
  if (f.hp <= 0) {
    f.bailed = true;
    f.ended = true;
    f.success = false;
    f.bailX = f.px + 8;
    f.bailY = f.py;
    hud("Bailed out! You're safe");
  }
}

static bool inRect(float x, float y, float rx, float ry, float rw, float rh) {
  return x >= rx && x < rx + rw && y >= ry && y < ry + rh;
}

void Game::tickFlight(const Input& in) {
  FlightState& f = fl_;
  const MissionInfo& m = MISSIONS[sel_];
  f.scroll += 1.0f;
  if (f.hudT > 0) f.hudT--;

  for (Cloud& k : f.clouds) {
    k.x -= k.layer ? 0.5f : 0.25f;
    if (k.x + k.w < 0) {
      k.x = (float)(SCREEN_W + rndRange(0, 40));
      k.y = (int8_t)rndRange(PLAY_TOP, 44);
      k.w = (uint8_t)rndRange(14, 30);
    }
  }

  // Player
  const Sprite& psp = *AIRCRAFT[save_.aircraft].sprite;
  if (!f.bailed) {
    f.px = clampf(f.px + in.x * f.mvX, 2, 100);
    f.py = clampf(f.py + in.y * f.mvY, PLAY_TOP, GROUND_Y - 9);
    if (f.fireCd > 0) f.fireCd--;
    if (in.a && f.fireCd == 0) {
      fireBullet(f.px + psp.w, f.py + 2, 4.5f, 0, false);
      f.fireCd = f.fireDelay;
      sound_.sfx(1400, 1);
    }
    if (f.invuln > 0) f.invuln--;
  } else {
    f.py += 0.7f;
    f.px += 0.3f;
    if (frame_ % 4 == 0 && f.py < GROUND_Y) explode(f.px + 4, f.py + 2, 1);
  }

  // Spawning
  if (!f.ended && --f.spawnT <= 0) {
    int bLeft = m.bombers - f.bombersSpawned;
    int fLeft = m.fighters - f.fightersSpawned;
    if (bLeft > 0 || fLeft > 0) {
      bool fighter = fLeft > 0 && (bLeft == 0 || rndRange(0, 2) == 0);
      if (fighter) {
        spawnEnemy(1, SCREEN_W + 2, (float)rndRange(PLAY_TOP, GROUND_Y - 14));
        f.fightersSpawned++;
        f.spawnT = rndRange(30, 60);
      } else {
        float y = (float)rndRange(PLAY_TOP + 1, 38);
        spawnEnemy(0, SCREEN_W + 2, y);
        f.bombersSpawned++;
        if (bLeft >= 2 && rndRange(0, 1) == 0) {
          spawnEnemy(0, SCREEN_W + 28, y + (y < 25 ? 11 : -11));
          f.bombersSpawned++;
        }
        f.spawnT = rndRange(100, 150) - m.difficulty * 15;
      }
    }
  }

  // Enemies
  for (Enemy& e : f.enemies) {
    if (!e.active) continue;
    e.t++;
    if (e.flash) e.flash--;
    const Sprite& sp = *AIRCRAFT[e.kind ? m.enemyFighter : m.enemyBomber].sprite;
    e.x += e.vx;
    if (e.kind == 0) {
      e.y = e.baseY + sinf(e.t * 0.04f) * 2;
      if (--e.fireT <= 0) {
        e.fireT = (int16_t)(rndRange(70, 130) - m.difficulty * 10);
        if (!f.ended && e.x < SCREEN_W - 8) {
          // Defensive gunner aims at the player.
          float dx = (f.px + 9) - (e.x + sp.w / 2);
          float dy = (f.py + 3) - (e.y + 4);
          float d = sqrtf(dx * dx + dy * dy);
          if (d > 1) fireBullet(e.x + sp.w / 2, e.y + 4, dx / d * 1.3f, dy / d * 1.3f, true);
        }
      }
      if (e.x < -sp.w - 2) {
        e.active = false;
        if (!f.ended) {
          f.leaked++;
          sound_.sfx(220, 8);
          if (f.leaked > m.maxLeak) {
            f.ended = true;
            f.success = false;
            hud("Too many got through!");
          } else {
            hud("A bomber got through!");
          }
        }
        continue;
      }
    } else {
      if (e.x > f.px + 24) e.y += clampf(f.py - e.y, -0.6f, 0.6f);
      if (--e.fireT <= 0 && !f.ended && e.x > f.px + 12 && fabsf(f.py - e.y) < 6) {
        fireBullet(e.x, e.y + 2, -3.0f, 0, true);
        e.fireT = (int16_t)(40 - m.difficulty * 5);
      }
      if (e.x < -sp.w - 2) {
        e.active = false;
        continue;
      }
    }
    // Ramming
    if (!f.bailed && !f.ended && f.invuln == 0 && e.x < f.px + 16 && e.x + sp.w > f.px + 2 &&
        e.y < f.py + 5 && e.y + sp.h > f.py + 1) {
      if (e.kind == 1) {
        e.active = false;
        f.fightersDown++;
        explode(e.x + sp.w / 2, e.y + 3, 10);
      }
      hitPlayer();
    }
  }

  // Bullets
  for (Bullet& b : f.bullets) {
    if (!b.active) continue;
    b.x += b.vx;
    b.y += b.vy;
    if (b.x < -4 || b.x > SCREEN_W + 4 || b.y < 0 || b.y > SCREEN_H) {
      b.active = false;
      continue;
    }
    if (!b.enemy) {
      for (Enemy& e : f.enemies) {
        if (!e.active) continue;
        const Sprite& sp = *AIRCRAFT[e.kind ? m.enemyFighter : m.enemyBomber].sprite;
        if (!inRect(b.x + 2, b.y, e.x, e.y, sp.w, sp.h)) continue;
        b.active = false;
        e.hp--;
        e.flash = 4;
        sound_.sfx(600, 1);
        if (e.hp <= 0) {
          e.active = false;
          explode(e.x + sp.w / 2, e.y + sp.h / 2, e.kind ? 10 : 16);
          if (e.kind == 0)
            f.bombersDown++;
          else
            f.fightersDown++;
          sound_.sfx(120, 6);
        }
        break;
      }
    } else if (!f.bailed && inRect(b.x, b.y, f.px + 1, f.py + 1, 16, 4)) {
      b.active = false;
      hitPlayer();
    }
  }

  for (Particle& p : f.parts) {
    if (!p.active) continue;
    p.x += p.vx;
    p.y += p.vy;
    p.vy += 0.03f;
    if (--p.life == 0) p.active = false;
  }

  // Mission over once every bomber is shot down or gone.
  if (!f.ended && f.bombersSpawned >= m.bombers) {
    bool any = false;
    for (const Enemy& e : f.enemies)
      if (e.active && e.kind == 0) any = true;
    if (!any) {
      f.ended = true;
      f.success = f.leaked <= m.maxLeak;
      hud("Raid stopped! Return to base");
    }
  }
  if (f.ended && ++f.endT > 90) {
    if (f.bailed) {
      finishMission();
      go(Scene::Results);
    } else {
      go(Scene::Landing);
    }
  }
}

void Game::drawFlight(Canvas& c) {
  const FlightState& f = fl_;
  const MissionInfo& m = MISSIONS[sel_];
  drawSky(c, m.terrain, f.scroll);

  for (const Enemy& e : f.enemies) {
    if (!e.active || (e.flash & 2)) continue;
    const Sprite& sp = *AIRCRAFT[e.kind ? m.enemyFighter : m.enemyBomber].sprite;
    c.sprite(sp, (int)e.x, (int)e.y, true);
  }

  const Sprite& psp = *AIRCRAFT[save_.aircraft].sprite;
  if (!f.bailed) {
    if (!(f.invuln && (f.invuln / 3) % 2)) c.sprite(psp, (int)f.px, (int)f.py);
  } else {
    if (f.py < GROUND_Y - 2) c.sprite(psp, (int)f.px, (int)f.py);
    // Parachute drifting down.
    int cx = (int)f.bailX, cy = (int)(f.bailY + f.endT * 0.2f);
    c.hline(cx - 2, cy, 5);
    c.hline(cx - 3, cy + 1, 7);
    c.line(cx - 3, cy + 2, cx, cy + 5);
    c.line(cx + 3, cy + 2, cx, cy + 5);
    c.vline(cx, cy + 5, 2);
  }

  for (const Bullet& b : f.bullets) {
    if (!b.active) continue;
    if (b.enemy)
      c.fillRect((int)b.x, (int)b.y, 2, 2);
    else
      c.hline((int)b.x, (int)b.y, 3);
  }
  for (const Particle& p : f.parts) {
    if (!p.active) continue;
    if (p.life > 14)
      c.fillRect((int)p.x, (int)p.y, 2, 2);
    else
      c.pixel((int)p.x, (int)p.y);
  }

  // HUD
  char buf[24];
  c.fillRect(0, 0, SCREEN_W, 10, false);
  for (int i = 0; i < f.maxHp; i++) c.text(1 + i * 6, 1, i < f.hp ? G_HEART : G_HEART0);
  snprintf(buf, sizeof buf, "DOWN %d/%d", f.bombersDown, m.bombers);
  c.textCenter(1, buf);
  snprintf(buf, sizeof buf, "PASS %d/%d", f.leaked, m.maxLeak);
  c.textRight(SCREEN_W - 1, 1, buf);
  c.ditherHLine(0, 9, SCREEN_W);
  drawHudMsg(c, f, 22);
}

// ---------------------------------------------------------------- landing --

void Game::enterLanding() {
  FlightState& f = fl_;
  f.lnDist = 280;
  f.lnAlt = (float)rndRange(34, 42);
  f.lnSink = 0.8f;
  f.lnRoll = LAND_SPEED;
  f.lnDone = false;
  f.lnBonus = 0;
  f.lnRating = nullptr;
  memset(f.parts, 0, sizeof f.parts);
  f.hudT = 0;
}

void Game::tickLanding(const Input& in) {
  FlightState& f = fl_;
  if (f.hudT > 0) f.hudT--;
  for (Cloud& k : f.clouds) {
    k.x -= k.layer ? 0.5f : 0.25f;
    if (k.x + k.w < 0) k.x = (float)(SCREEN_W + rndRange(0, 40));
  }

  if (!f.lnDone) {
    f.lnSink = clampf(f.lnSink + in.y * 0.035f, 0, 1.4f);
    f.lnAlt -= f.lnSink * 0.4f + (rndf() - 0.5f) * 0.12f;
    if (f.lnAlt > 50) f.lnAlt = 50;
    f.lnDist -= LAND_SPEED;
    f.scroll += LAND_SPEED;
    if (f.lnAlt <= 0 || f.lnDist < -(RUNWAY_LEN - 20)) {
      f.lnAlt = 0;
      f.lnDone = true;
      f.lnDoneFrame = (int)frame_;
      float touch = -f.lnDist;  // distance past the threshold
      if (touch < 0) {
        f.lnRating = "Short - in the grass!";
        f.lnBonus = 0;
      } else if (touch > RUNWAY_LEN - 40) {
        f.lnRating = "Long landing";
        f.lnBonus = 5;
      } else if (f.lnSink <= 0.35f) {
        f.lnRating = "BUTTER!";
        f.lnBonus = 50;
      } else if (f.lnSink <= 0.7f) {
        f.lnRating = "Smooth";
        f.lnBonus = 25;
      } else {
        f.lnRating = "Hard landing";
        f.lnBonus = 0;
      }
      sound_.sfx(150, 4);
    }
  } else {
    f.lnRoll *= 0.97f;
    f.lnDist -= f.lnRoll;
    f.scroll += f.lnRoll;
    int t = (int)frame_ - f.lnDoneFrame;
    if ((t > 40 && in.aPressed) || t > 150) {
      finishMission();
      go(Scene::Results);
    }
  }
}

void Game::drawLanding(Canvas& c) {
  const FlightState& f = fl_;
  drawClouds(c, f.clouds, FlightState::MAX_CLOUDS);

  // Ground, runway, approach lights, trees.
  int s = (int)f.scroll;
  c.hline(0, 59, SCREEN_W);
  for (int x = 0; x < SCREEN_W; x++)
    if (posMod(x + s, 7) == 0) c.pixel(x, 61);
  int rs = WHEEL_X + (int)f.lnDist;
  c.fillRect(rs, 58, RUNWAY_LEN, 4);
  for (int i = 0; i < 4; i++) c.vline(rs + 2 + i * 2, 58, 4, false);
  for (int x = rs + 14; x < rs + RUNWAY_LEN - 6; x += 12) c.hline(x, 59, 6, false);
  for (int i = 1; i <= 5; i++) c.pixel(rs - i * 8, 57);
  c.sprite(SPR_TREE, rs - 70, 56);
  c.sprite(SPR_TREE, rs - 120, 56);
  c.sprite(SPR_TREE, rs + RUNWAY_LEN + 30, 56);

  const Sprite& sp = *AIRCRAFT[save_.aircraft].sprite;
  c.sprite(sp, WHEEL_X - 9, 58 - sp.h - (int)f.lnAlt);

  // HUD: sink rate and PAPI (4 lights: 2 filled + 2 hollow = on the glide path).
  c.fillRect(0, 0, SCREEN_W, 10, false);
  c.text(2, 1, "SINK");
  c.bar(28, 1, 52, 7, (int)(f.lnSink * 100), 140);
  if (!f.lnDone) {
    float ideal = (f.lnDist + 15) * GS_SLOPE;
    int white = (int)lroundf(2 + (f.lnAlt - ideal) / 3);
    if (white < 0) white = 0;
    if (white > 4) white = 4;
    c.text(116, 1, "PAPI");
    for (int i = 0; i < 4; i++) {
      if (i < white)
        c.fillRect(146 + i * 10, 1, 7, 7);
      else
        c.rect(146 + i * 10, 1, 7, 7);
    }
    if (frame_ < 110) c.textCenter(13, "UP: less sink  DOWN: more");
  } else {
    int w = Canvas::textWidth(f.lnRating) + 8;
    c.fillRect((SCREEN_W - w) / 2, 16, w, 11);
    c.textCenter(18, f.lnRating, false);
    char buf[16];
    snprintf(buf, sizeof buf, "+$%d", f.lnBonus);
    c.textCenter(30, buf);
    if ((int)frame_ - f.lnDoneFrame > 40 && (frame_ / 15) % 2 == 0) c.textCenter(40, "A: continue");
  }
  drawHudMsg(c, f, 22);
}

}  // namespace sky
