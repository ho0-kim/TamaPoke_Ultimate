#pragma once
#include <stdint.h>
#include "dex.h"

// Hand-authored base teams. Ultimate keeps regional substitutions in Unova and Kalos.
#define TRAINER_TEAM_MAX 6
// The ladders are levelled to this game's curve, where 100 is the ceiling.
#define MAX_TRAINER_LEVEL 100

struct TrainerMon {
  uint16_t dex;
  uint8_t level;
};

struct Trainer {
  const char *name;
  const char *place;   // gym town, or the Elite 4 room
  uint8_t type;        // the type they specialise in, for the UI accent
  uint8_t count;
  TrainerMon team[TRAINER_TEAM_MAX];
};

// index 0-7 are the badges, 8-11 the Elite 4, 12 the Champion
#define TRAINER_COUNT 13
#define TRAINER_GYMS 8
#define TRAINER_ELITE4 4

// Kanto follows FireRed/LeafGreen.
static constexpr Trainer TRAINERS_KANTO[TRAINER_COUNT] = {
  { "BROCK",    "PEWTER",    T_ROCK,     2, { {74,12},{95,14} } },
  { "MISTY",    "CERULEAN",  T_WATER,    2, { {120,18},{121,21} } },
  { "LT SURGE", "VERMILION", T_ELECTRIC, 3, { {100,21},{25,18},{26,24} } },
  { "ERIKA",    "CELADON",   T_GRASS,    3, { {71,29},{114,24},{45,29} } },
  { "KOGA",     "FUCHSIA",   T_POISON,   4, { {109,37},{89,39},{109,37},{110,43} } },
  { "SABRINA",  "SAFFRON",   T_PSYCHIC,  4, { {64,38},{122,37},{49,38},{65,43} } },
  { "BLAINE",   "CINNABAR",  T_FIRE,     4, { {58,42},{77,40},{78,42},{59,47} } },
  { "GIOVANNI", "VIRIDIAN",  T_GROUND,   5, { {111,45},{51,42},{31,44},{34,45},{112,50} } },
  { "LORELEI",  "ELITE 4",   T_ICE,      5, { {87,52},{91,51},{80,52},{124,54},{131,54} } },
  { "BRUNO",    "ELITE 4",   T_FIGHTING, 5, { {95,51},{107,53},{106,53},{95,54},{68,56} } },
  { "AGATHA",   "ELITE 4",   T_GHOST,    5, { {94,54},{42,54},{93,53},{24,56},{94,58} } },
  { "LANCE",    "ELITE 4",   T_DRAGON,   5, { {130,56},{148,54},{148,54},{142,58},{149,60} } },
  { "RIVAL",    "CHAMPION",  T_NORMAL,   6, { {18,61},{65,59},{112,61},{59,63},{103,61},{9,65} } },
};


// Johto follows Gold/Silver/Crystal.
static constexpr Trainer TRAINERS_JOHTO[TRAINER_COUNT] = {
  { "FALKNER",  "VIOLET",     T_FLYING,   2, { {16,7},{17,9} } },
  { "BUGSY",    "AZALEA",     T_BUG,      3, { {11,14},{14,14},{123,16} } },
  { "WHITNEY",  "GOLDENROD",  T_NORMAL,   2, { {35,18},{241,20} } },
  { "MORTY",    "ECRUTEAK",   T_GHOST,    4, { {92,21},{93,21},{94,25},{93,23} } },
  { "CHUCK",    "CIANWOOD",   T_FIGHTING, 2, { {57,27},{62,30} } },
  { "JASMINE",  "OLIVINE",    T_STEEL,    3, { {81,30},{81,30},{208,35} } },
  { "PRYCE",    "MAHOGANY",   T_ICE,      3, { {86,27},{87,29},{221,31} } },
  { "CLAIR",    "BLACKTHORN", T_DRAGON,   4, { {148,37},{148,37},{148,37},{230,40} } },
  { "WILL",     "ELITE 4",    T_PSYCHIC,  5, { {178,40},{124,41},{103,41},{80,41},{178,42} } },
  { "KOGA",     "ELITE 4",    T_POISON,   5, { {168,40},{49,41},{205,43},{89,42},{169,44} } },
  { "BRUNO",    "ELITE 4",    T_FIGHTING, 5, { {237,42},{106,42},{107,42},{95,43},{68,46} } },
  { "KAREN",    "ELITE 4",    T_DARK,     5, { {197,42},{45,42},{94,45},{198,44},{229,47} } },
  { "LANCE",    "CHAMPION",   T_DRAGON,   6, { {130,44},{149,47},{149,47},{142,46},{6,46},{149,50} } },
};

// Emerald uses Juan as the final leader and Wallace as champion.
static constexpr Trainer TRAINERS_HOENN[TRAINER_COUNT] = {
  { "ROXANNE",  "RUSTBORO",   T_ROCK,     3, { {74,12},{74,12},{299,15} } },
  { "BRAWLY",   "DEWFORD",    T_FIGHTING, 3, { {66,16},{307,16},{296,19} } },
  { "WATTSON",  "MAUVILLE",   T_ELECTRIC, 4, { {100,20},{309,20},{82,22},{310,24} } },
  { "FLANNERY", "LAVARIDGE",  T_FIRE,     4, { {322,24},{218,24},{323,26},{324,29} } },
  { "NORMAN",   "PETALBURG",  T_NORMAL,   4, { {327,27},{288,27},{264,29},{289,31} } },
  { "WINONA",   "FORTREE",    T_FLYING,   5, { {333,29},{357,29},{279,30},{227,31},{334,33} } },
  { "TATE",     "MOSSDEEP",   T_PSYCHIC,  4, { {344,41},{178,41},{337,42},{338,42} } },
  { "JUAN",     "SOOTOPOLIS", T_WATER,    5, { {370,41},{340,41},{364,43},{342,43},{230,46} } },
  { "SIDNEY",   "ELITE 4",    T_DARK,     5, { {262,46},{275,48},{332,46},{342,48},{359,49} } },
  { "PHOEBE",   "ELITE 4",    T_GHOST,    5, { {356,48},{354,49},{302,50},{354,49},{356,51} } },
  { "GLACIA",   "ELITE 4",    T_ICE,      5, { {364,50},{362,50},{364,52},{362,52},{365,53} } },
  { "DRAKE",    "ELITE 4",    T_DRAGON,   5, { {372,52},{334,54},{230,53},{330,53},{373,55} } },
  { "WALLACE",  "CHAMPION",   T_WATER,    6, { {321,57},{73,55},{272,56},{340,56},{130,56},{350,58} } },
};

// One ladder per region, in the same order as REGIONS in dex.h.
struct TrainerSet {
  const Trainer *list;
  const char *region;
};
// Platinum order from pret/pokeplatinum, with Fantina third.
static constexpr Trainer TRAINERS_SINNOH[TRAINER_COUNT] = {
  { "ROARK",   "OREBURGH",  T_ROCK,     3, { {74,12},{95,12},{408,14} } },
  { "GARDENIA","ETERNA",    T_GRASS,    3, { {387,20},{421,20},{407,22} } },
  { "FANTINA", "HEARTHOME", T_GHOST,    3, { {355,24},{93,24},{429,26} } },
  { "MAYLENE", "VEILSTONE", T_FIGHTING, 3, { {307,28},{67,29},{448,32} } },
  { "WAKE",    "PASTORIA",  T_WATER,    3, { {130,33},{195,34},{419,37} } },
  { "BYRON",   "CANALAVE",  T_STEEL,    3, { {82,37},{208,38},{411,41} } },
  { "CANDICE", "SNOWPOINT", T_ICE,      4, { {215,40},{221,40},{460,42},{478,44} } },
  { "VOLKNER", "SUNYSHORE", T_ELECTRIC, 4, { {135,46},{26,46},{405,48},{466,50} } },
  { "AARON",   "ELITE 4",   T_BUG,      5, { {469,49},{212,49},{416,50},{214,51},{452,53} } },
  { "BERTHA",  "ELITE 4",   T_GROUND,   5, { {340,50},{472,53},{450,52},{76,52},{464,55} } },
  { "FLINT",   "ELITE 4",   T_FIRE,     5, { {229,52},{136,55},{78,53},{392,55},{467,57} } },
  { "LUCIAN",  "ELITE 4",   T_PSYCHIC,  5, { {122,53},{196,55},{437,54},{65,56},{475,59} } },
  { "CYNTHIA", "CHAMPION",  T_DRAGON,   6, { {442,58},{407,58},{468,60},{448,60},{350,58},{445,62} } },
};

// Black 2 / White 2 has a fixed ladder independent of the starter.
static constexpr Trainer TRAINERS_UNOVA[TRAINER_COUNT] = {
  { "CHEREN",  "ASPERTIA",  T_NORMAL,   2, { {504,11},{506,13} } },
  { "ROXIE",   "VIRBANK",   T_POISON,   2, { {109,16},{544,18} } },
  { "BURGH",   "CASTELIA",  T_BUG,      3, { {541,21},{557,21},{542,23} } },
  { "ELESA",   "NIMBASA",   T_ELECTRIC, 3, { {587,25},{180,25},{596,27} } },  // replaces 523 ZEBSTRIKA
  { "CLAY",    "DRIFTVEIL", T_GROUND,   3, { {552,29},{28,29},{530,31} } },
  { "SKYLA",   "MISTRALTON",T_FLYING,   3, { {528,33},{227,33},{581,35} } },
  { "DRAYDEN", "OPELUCID",  T_DRAGON,   3, { {621,43},{330,43},{612,46} } },
  { "MARLON",  "HUMILAU",   T_WATER,    3, { {537,49},{321,49},{593,51} } },  // replaces 565 CARRACOSTA
  { "SHAUNTAL","ELITE 4",   T_GHOST,    4, { {563,56},{426,56},{623,56},{609,58} } },
  { "GRIMSLEY","ELITE 4",   T_DARK,     4, { {510,56},{560,56},{553,56},{625,58} } },
  { "CAITLIN", "ELITE 4",   T_PSYCHIC,  4, { {518,56},{561,56},{579,56},{576,58} } },
  { "MARSHAL", "ELITE 4",   T_FIGHTING, 4, { {297,56},{539,56},{534,56},{620,58} } },  // replaces 538 THROH
  { "IRIS",    "CHAMPION",  T_DRAGON,   6, { {635,59},{621,57},{306,57},{567,57},{131,57},{612,59} } },
};

// Kalos follows X/Y.
static constexpr Trainer TRAINERS_KALOS[TRAINER_COUNT] = {
  { "VIOLA",    "SANTALUNE", T_BUG,      2, { {283,10},{666,12} } },
  { "GRANT",    "CYLLAGE",   T_ROCK,     2, { {698,25},{696,25} } },
  { "KORRINA",  "SHALOUR",   T_FIGHTING, 3, { {619,29},{67,28},{701,32} } },
  { "RAMOS",    "COUMARINE", T_GRASS,    3, { {189,30},{70,31},{673,34} } },
  { "CLEMONT",  "LUMIOSE",   T_ELECTRIC, 3, { {587,35},{82,35},{695,37} } },
  { "VALERIE",  "LAVERRE",   T_FAIRY,    3, { {303,38},{122,39},{700,42} } },
  { "OLYMPIA",  "ANISTAR",   T_PSYCHIC,  3, { {561,44},{199,45},{678,48} } },
  { "WULFRIC",  "SNOWBELLE", T_ICE,      3, { {460,56},{615,55},{713,59} } },
  { "MALVA",    "ELITE 4",   T_FIRE,     4, { {655,63},{324,63},{609,63},{663,65} } },  // replaces 668 PYROAR
  { "SIEBOLD",  "ELITE 4",   T_WATER,    4, { {693,63},{130,63},{121,63},{689,65} } },
  { "WIKSTROM", "ELITE 4",   T_STEEL,    4, { {707,63},{476,63},{212,63},{681,65} } },
  { "DRASNA",   "ELITE 4",   T_DRAGON,   4, { {691,63},{621,63},{334,63},{715,65} } },
  { "DIANTHA",  "CHAMPION",  T_FAIRY,    6, { {701,64},{697,65},{699,65},{711,65},{706,66},{282,68} } },
};

// Six captains and two kahunas fill the eight gym slots in island order.
static constexpr Trainer TRAINERS_ALOLA[TRAINER_COUNT] = {
  { "ILIMA",    "MELEMELE",  T_NORMAL,   2, { {734,10},{731,11} } },
  { "LANA",     "AKALA",     T_WATER,    2, { {746,18},{752,20} } },
  { "KIAWE",    "AKALA",     T_FIRE,     2, { {757,22},{776,24} } },
  { "MALLOW",   "AKALA",     T_GRASS,    3, { {753,24},{762,24},{754,26} } },
  { "SOPHOCLES","ULAULA",    T_ELECTRIC, 3, { {737,30},{777,31},{738,33} } },
  { "MINA",     "PONI",      T_FAIRY,    3, { {743,38},{210,38},{764,40} } },
  { "NANU",     "ULAULA",    T_DARK,     3, { {302,42},{552,42},{53,44} } },
  { "HAPU",     "PONI",      T_GROUND,   4, { {623,47},{423,47},{330,49},{750,51} } },
  { "HALA",     "ELITE 4",   T_FIGHTING, 4, { {297,54},{740,54},{57,54},{760,56} } },
  { "OLIVIA",   "ELITE 4",   T_ROCK,     4, { {348,54},{346,54},{526,54},{745,56} } },
  { "ACEROLA",  "ELITE 4",   T_GHOST,    4, { {426,54},{770,54},{478,54},{781,56} } },
  { "KAHILI",   "ELITE 4",   T_FLYING,   4, { {628,54},{701,54},{733,54},{630,56} } },
  { "KUKUI",    "CHAMPION",  T_NORMAL,   6, { {745,57},{38,56},{628,56},{462,56},{143,56},{727,58} } },
};

// Ultimate lineups. Every opponent can be displayed with only this region's
// pack installed. The four Galar Cup matches use the existing league slots.
static constexpr Trainer TRAINERS_GALAR[TRAINER_COUNT] = {
  { "MILO",     "TURFFIELD",    T_GRASS,    2, { {829,17},{830,19} } },
  { "NESSA",    "HULBURY",      T_WATER,    3, { {833,20},{846,21},{834,23} } },
  { "KABU",     "MOTOSTOKE",    T_FIRE,     3, { {850,24},{814,25},{851,27} } },
  { "BEA",      "STOW-ON-SIDE", T_FIGHTING, 3, { {852,30},{870,31},{865,33} } },
  { "OPAL",     "BALLONLEA",    T_FAIRY,    3, { {860,35},{858,36},{869,38} } },
  { "GORDIE",   "CIRCHESTER",   T_ROCK,     4, { {838,39},{874,40},{900,40},{839,42} } },
  { "PIERS",    "SPIKEMUTH",    T_DARK,     4, { {828,44},{877,44},{861,45},{862,46} } },
  { "RAIHAN",   "HAMMERLOCKE",  T_DRAGON,   4, { {844,47},{880,48},{882,48},{884,50} } },
  { "MARNIE",   "CHAMPION CUP", T_DARK,     5, { {877,50},{862,51},{828,51},{849,52},{861,53} } },
  { "HOP",      "CHAMPION CUP", T_NORMAL,   5, { {832,52},{845,52},{836,53},{823,53},{812,55} } },
  { "BEDE",     "CHAMPION CUP", T_FAIRY,    5, { {876,54},{869,54},{861,55},{866,56},{858,57} } },
  { "ALLISTER", "CHAMPION CUP", T_GHOST,    5, { {855,56},{867,56},{902,57},{864,58},{887,59} } },
  { "LEON",     "CHAMPION",     T_DRAGON,   6, { {823,60},{879,60},{818,61},{812,61},{815,62},{887,64} } },
};

static constexpr Trainer TRAINERS_PALDEA[TRAINER_COUNT] = {
  { "KATY",     "CORTONDO",    T_BUG,      3, { {917,13},{919,14},{918,15} } },
  { "BRASSIUS", "ARTAZON",     T_GRASS,    3, { {928,16},{946,16},{907,18} } },
  { "IONO",     "LEVINCIA",    T_ELECTRIC, 3, { {940,22},{922,23},{939,24} } },
  { "KOFU",     "CASCARRAFA",  T_WATER,    3, { {961,28},{976,28},{964,30} } },
  { "LARRY",    "MEDALI",      T_NORMAL,   3, { {916,34},{925,34},{982,36} } },
  { "RYME",     "MONTENEVERA", T_GHOST,    4, { {947,40},{972,40},{937,41},{1000,42} } },
  { "TULIP",    "ALFORNADA",   T_PSYCHIC,  4, { {954,43},{981,43},{936,44},{956,45} } },
  { "GRUSHA",   "GLASEADO",    T_ICE,      4, { {974,47},{997,47},{991,48},{975,49} } },
  { "RIKA",     "ELITE 4",     T_GROUND,   5, { {949,54},{968,54},{934,55},{990,56},{980,57} } },
  { "POPPY",    "ELITE 4",     T_STEEL,    5, { {966,56},{1000,56},{983,57},{1018,57},{959,58} } },
  { "LARRY",    "ELITE 4",     T_FLYING,   5, { {931,57},{962,57},{941,58},{993,58},{973,59} } },
  { "HASSEL",   "ELITE 4",     T_DRAGON,   5, { {967,58},{978,58},{1019,59},{1018,59},{998,60} } },
  { "GEETA",    "CHAMPION",    T_ROCK,     6, { {956,61},{976,61},{952,61},{983,62},{994,62},{970,64} } },
};

#define GYM_REGIONS 9
static_assert(GYM_REGIONS == REGION_ALL, "One gym ladder per playable region");
static constexpr TrainerSet TRAINER_SETS[GYM_REGIONS] = {
  { TRAINERS_KANTO,  "KANTO" },
  { TRAINERS_JOHTO,  "JOHTO" },
  { TRAINERS_HOENN,  "HOENN" },
  { TRAINERS_SINNOH, "SINNOH" },
  { TRAINERS_UNOVA,  "UNOVA" },
  { TRAINERS_KALOS,  "KALOS" },
  { TRAINERS_ALOLA,  "ALOLA" },
  { TRAINERS_GALAR,  "GALAR" },
  { TRAINERS_PALDEA, "PALDEA" },
};

static_assert(TRAINER_COUNT == TRAINER_GYMS + TRAINER_ELITE4 + 1,
              "Include every gym, the league and one champion");
static_assert(static_cast<decltype(TrainerMon::dex)>(DEX_COUNT) == DEX_COUNT,
              "Widen TrainerMon::dex to hold every species");

constexpr bool validTrainerRosters() {
  for (const auto &region : TRAINER_SETS) {
    if (!region.list || !region.region || !region.region[0]) return false;
    for (int i = 0; i < TRAINER_COUNT; ++i) {
      const Trainer &t = region.list[i];
      if (!t.name || !t.name[0] || !t.place || !t.place[0] || t.type >= TYPE_COUNT ||
          !t.count || t.count > TRAINER_TEAM_MAX) return false;
      for (int k = 0; k < TRAINER_TEAM_MAX; ++k) {
        const TrainerMon &m = t.team[k];
        if (k >= t.count) {
          if (m.dex || m.level) return false;
        } else if (!m.dex || m.dex > DEX_COUNT || !m.level || m.level > MAX_TRAINER_LEVEL) {
          return false;
        }
      }
    }
  }
  return true;
}
static_assert(validTrainerRosters(), "Check trainer names, type, team count, dex IDs and levels");

#define HARD_IV 31
#define EASY_IV 16
