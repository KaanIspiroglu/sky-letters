#include "data.h"

namespace sky {

// ---------------------------------------------------------------- sprites --
// '#' on, '-' forced off, '.' transparent. All aircraft face right.

static const char* const HURRICANE_ROWS[] = {
    "##................",
    "###.......####...#",
    "##################",
    ".#################",
    "...############..#",
    "....##########....",
};
static const Sprite SPR_HURRICANE = {18, 6, HURRICANE_ROWS};

static const char* const SPITFIRE_ROWS[] = {
    "#.................",
    "##........###....#",
    "##################",
    ".#################",
    "....###########..#",
    "......######......",
};
static const Sprite SPR_SPITFIRE = {18, 6, SPITFIRE_ROWS};

static const char* const BF109_ROWS[] = {
    "#................",
    "##.........##...#",
    "#################",
    ".################",
    "...##########...#",
    ".....#####.......",
};
static const Sprite SPR_BF109 = {17, 6, BF109_ROWS};

static const char* const HE111_ROWS[] = {
    "##........................",
    "###.......................",
    "####.............######...",
    "#######################-#.",
    "########################-#",
    ".######################-#.",
    "......#######..#######....",
    "........###......###......",
};
static const Sprite SPR_HE111 = {26, 8, HE111_ROWS};

static const char* const ENVELOPE_ROWS[] = {
    "################",
    "##............##",
    "#.#..........#.#",
    "#..#........#..#",
    "#...#......#...#",
    "#....#....#....#",
    "#.....#..#.....#",
    "#......##......#",
    "#..............#",
    "#..............#",
    "################",
};
const Sprite SPR_ENVELOPE = {16, 11, ENVELOPE_ROWS};

static const char* const SHIP_ROWS[] = {
    "......#.......",
    "....####......",
    "##############",
    ".############.",
};
const Sprite SPR_SHIP = {14, 4, SHIP_ROWS};

static const char* const TREE_ROWS[] = {
    ".#.",
    "###",
    ".#.",
};
const Sprite SPR_TREE = {3, 3, TREE_ROWS};

// --------------------------------------------------------------- aircraft --
// Specs are rounded, commonly cited figures for the variant named.
// Double-check anything you change: an aerospace engineer will notice!

const AircraftInfo AIRCRAFT[AC_COUNT] = {
    {"Hawker Hurricane Mk I", "Hurricane", "United Kingdom", "Fighter",
     "RR Merlin III, 1,030 hp", "~520 km/h", "6 Nov 1935", "12.19 m",
     "8x .303 in Browning MG",
     "Rugged and easy to repair. Hurricanes claimed the majority of RAF "
     "victories in the Battle of Britain.",
     true, 0, 0, 5, 7, 5, 7, &SPR_HURRICANE},

    {"Supermarine Spitfire Mk I", "Spitfire", "United Kingdom", "Fighter",
     "RR Merlin II/III, 1,030 hp", "~580 km/h", "5 Mar 1936", "11.23 m",
     "8x .303 in Browning MG",
     "R. J. Mitchell's design. Its thin elliptical wing gave low drag and "
     "superb handling at high speed.",
     true, 600, 30, 7, 8, 5, 5, &SPR_SPITFIRE},

    {"Messerschmitt Bf 109 E", "Bf 109", "Germany", "Fighter",
     "DB 601A, 1,175 PS", "~560 km/h", "29 May 1935", "9.87 m",
     "2x MG 17, 2x MG FF 20 mm",
     "Its fuel-injected engine kept running under negative g, so it could "
     "simply push over into a dive.",
     false, 0, 0, 7, 6, 6, 5, &SPR_BF109},

    {"Heinkel He 111 H", "He 111", "Germany", "Medium bomber",
     "2x Jumo 211, ~1,200 PS each", "~435 km/h", "24 Feb 1935", "22.60 m",
     "Several MG 15 defensive guns",
     "The fully glazed nose of the H model became the icon of the "
     "Luftwaffe bomber force in 1940.",
     false, 0, 0, 3, 2, 4, 8, &SPR_HE111},
};

const char* const UPGRADE_NAMES[UPG_COUNT] = {"Engine", "Guns", "Armor"};

int upgradeCost(int level) {
  static const int COST[UPG_MAX] = {80, 160, 280};
  return level < UPG_MAX ? COST[level] : 0;
}

// --------------------------------------------------------------- missions --

const MissionInfo MISSIONS[MISSION_COUNT] = {
    {"Kanalkampf", "July 1940",
     "Bombers are attacking convoys in the English Channel. Protect the "
     "ships!",
     0, 5, 2, 2, 0, TER_SEA, 150, 10, 1, AC_HE111, AC_BF109},

    {"Adlertag", "13 Aug 1940",
     "Eagle Day: the Luftwaffe's all-out assault on RAF airfields begins.",
     10, 8, 4, 3, 1, TER_FIELDS, 250, 20, 2, AC_HE111, AC_BF109},

    {"Battle of Britain Day", "15 Sep 1940",
     "Huge raids on London. Every squadron is in the air. This is the day.",
     30, 12, 7, 3, 2, TER_CITY, 400, 40, 3, AC_HE111, AC_BF109},
};

const char* const NEXT_ERA_TEASER = "Midway, 1942 - next era";

}  // namespace sky
