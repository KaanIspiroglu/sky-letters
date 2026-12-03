#pragma once
#include <stdint.h>

#include "../core/gfx.h"
#include "../core/input.h"
#include "../core/platform.h"
#include "data.h"
#include "sound.h"

namespace sky {

// Plain bytes written to flash / a file. Only append fields at the end and
// bump SAVE_VERSION when the layout changes.
struct SaveData {
  uint32_t magic;
  uint16_t version;
  uint16_t day;
  int32_t budget;
  uint16_t reputation;
  uint8_t energy;
  uint8_t morale;
  uint8_t aircraft;
  uint8_t reserved[3];
  uint32_t owned;
  uint32_t spotted;
  uint32_t lettersUnlocked;
  uint32_t lettersRead;
  uint8_t stars[MISSION_SLOTS];
  uint8_t upgrades[AC_SLOTS][UPG_COUNT];
};

enum class Scene : uint8_t {
  Title,
  Hangar,
  Missions,
  Briefing,
  Takeoff,
  Flight,
  Landing,
  Results,
  Mail,
  Letter,
  Library,
  LibDetail,
  Shop,
};

struct Stats {
  int speed, agility, firepower, armor;
};

struct Bullet {
  float x, y, vx, vy;
  bool active, enemy;
};

struct Enemy {
  float x, y, vx, baseY;
  int16_t t, fireT;
  int8_t hp;
  uint8_t kind;  // 0 bomber, 1 fighter
  uint8_t flash;
  bool active;
};

struct Particle {
  float x, y, vx, vy;
  uint8_t life;
  bool active;
};

struct Cloud {
  float x;
  int8_t y;
  uint8_t w, layer;
};

struct FlightState {
  // Player
  float px, py, mvX, mvY;
  int hp, maxHp, fireCd, fireDelay, invuln, damage;
  // World
  static constexpr int MAX_BULLETS = 48, MAX_ENEMIES = 14, MAX_PARTS = 48, MAX_CLOUDS = 6;
  Bullet bullets[MAX_BULLETS];
  Enemy enemies[MAX_ENEMIES];
  Particle parts[MAX_PARTS];
  Cloud clouds[MAX_CLOUDS];
  float scroll;
  int spawnT;
  int bombersSpawned, fightersSpawned, bombersDown, fightersDown, leaked;
  bool ended, success, bailed;
  int endT;
  float bailX, bailY;
  const char* hudMsg;
  int hudT;
  // Takeoff
  float tkSpeed, tkY;
  bool tkRotated, tkEarly, tkPull;
  int tkRotateFrame, tkBonus;
  const char* tkRating;
  // Landing
  float lnAlt, lnSink, lnDist, lnRoll;
  bool lnDone;
  int lnDoneFrame, lnBonus;
  const char* lnRating;
};

struct MissionResult {
  bool success, bailed;
  int stars, reward, rep, newLetter;
};

class Game {
 public:
  static constexpr int FPS = 30;

  explicit Game(Platform& pf);
  void begin();
  void tick(const Input& in);
  void draw(Canvas& c);
  void setMuted(bool m) { sound_.setMuted(m); }
  bool debugGod = false;  // test-only: player can't be hit

 private:
  Platform& pf_;
  Sound sound_;
  SaveData save_;
  Scene scene_ = Scene::Title;
  uint32_t frame_ = 0;  // frames since entering the scene
  uint32_t rng_ = 1;
  char toast_[48];
  int toastT_ = 0;
  bool hasSave_ = false;

  // Shared scene state
  int menu_ = 0;
  int scroll_ = 0;
  int hangarMenu_ = 0;
  int sel_ = 0;  // selected mission
  bool confirm_ = false;
  int letterId_ = 0;
  bool letterOpen_ = false;
  bool letterBoost_ = false;  // this letter was just read for the first time
  Scene letterBack_ = Scene::Mail;
  int libSel_ = 0;
  int mailSel_ = 0;
  int shopAc_ = 0;
  FlightState fl_;
  MissionResult res_;

  // Core helpers (game.cpp)
  void go(Scene s);
  void toast(const char* msg);
  uint32_t rnd();
  int rndRange(int lo, int hi);  // inclusive
  float rndf();                  // 0..1
  void newGame();
  void persist();
  Stats stats(int ac) const;
  void addMorale(int d);
  void drawHeader(Canvas& c, const char* title, const char* right = nullptr);
  void drawToast(Canvas& c);
  void sfxMove();
  void sfxSelect();
  void sfxDeny();

  // Scenes
  void tickTitle(const Input&);
  void drawTitle(Canvas&);
  void tickHangar(const Input&);
  void drawHangar(Canvas&);
  void tickShop(const Input&);
  void drawShop(Canvas&);
  void tickMissions(const Input&);
  void drawMissions(Canvas&);
  void tickBriefing(const Input&);
  void drawBriefing(Canvas&);
  void enterTakeoff();
  void tickTakeoff(const Input&);
  void drawTakeoff(Canvas&);
  void enterFlight();
  void tickFlight(const Input&);
  void drawFlight(Canvas&);
  void enterLanding();
  void tickLanding(const Input&);
  void drawLanding(Canvas&);
  void finishMission();
  void tickResults(const Input&);
  void drawResults(Canvas&);
  void tickMail(const Input&);
  void drawMail(Canvas&);
  void tickLetter(const Input&);
  void drawLetter(Canvas&);
  void tickLibrary(const Input&);
  void drawLibrary(Canvas&);
  void tickLibDetail(const Input&);
  void drawLibDetail(Canvas&);

  // Flight helpers
  void spawnEnemy(uint8_t kind, float x, float y);
  void fireBullet(float x, float y, float vx, float vy, bool enemy);
  void explode(float x, float y, int n);
  void hitPlayer();
  void hud(const char* msg);
  void drawSky(Canvas& c, Terrain t, float scroll);
  int mailList(int* ids) const;
  int letterLines(TextLine* out, int max) const;
  int libLines(char* buf, int bufLen, TextLine* out, int max) const;
};

}  // namespace sky
