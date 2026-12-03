#pragma once
// Game content: aircraft, missions, letters. Add new content here.
#include <stdint.h>

#include "../core/gfx.h"

namespace sky {

// Save-file slots. Content can grow up to these without breaking old saves.
constexpr int AC_SLOTS = 16;
constexpr int MISSION_SLOTS = 16;
constexpr int LETTER_SLOTS = 32;

enum AircraftId : uint8_t {
  AC_HURRICANE,
  AC_SPITFIRE,
  AC_BF109,
  AC_HE111,
  AC_COUNT
};

enum UpgradeId : uint8_t { UPG_ENGINE, UPG_GUNS, UPG_ARMOR, UPG_COUNT };
constexpr int UPG_MAX = 3;

struct AircraftInfo {
  const char* name;
  const char* shortName;
  const char* country;
  const char* role;
  // Library facts (shown to the player - keep them accurate!)
  const char* engine;
  const char* topSpeed;
  const char* firstFlight;
  const char* wingspan;
  const char* armament;
  const char* note;
  // Gameplay
  bool playable;
  int32_t price;
  uint16_t repNeeded;
  uint8_t speed, agility, firepower, armor;  // 1..10
  const Sprite* sprite;                      // drawn facing right
};

extern const AircraftInfo AIRCRAFT[AC_COUNT];
extern const char* const UPGRADE_NAMES[UPG_COUNT];
int upgradeCost(int currentLevel);

enum Terrain : uint8_t { TER_SEA, TER_FIELDS, TER_CITY };

struct MissionInfo {
  const char* name;
  const char* date;
  const char* briefing;  // keep under ~90 chars (3 lines)
  uint16_t repNeeded;
  uint8_t bombers, fighters, maxLeak, difficulty;
  Terrain terrain;
  int32_t reward;
  uint16_t repReward;
  int8_t letter;  // letter unlocked on first success, -1 for none
  uint8_t enemyBomber, enemyFighter;
};

constexpr int MISSION_COUNT = 3;
extern const MissionInfo MISSIONS[MISSION_COUNT];
extern const char* const NEXT_ERA_TEASER;

// letters.cpp - this is the part you write yourself.
struct Letter {
  const char* title;
  const char* body;
};
extern const Letter LETTERS[];
extern const int LETTER_COUNT;
extern const char* const DEDICATION;

// Sprites
extern const Sprite SPR_ENVELOPE;
extern const Sprite SPR_SHIP;
extern const Sprite SPR_TREE;

}  // namespace sky
