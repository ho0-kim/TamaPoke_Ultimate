#pragma once
#include <Arduino.h>
#include <Preferences.h>

// The party: pets that finished their life and were kept, rather than being
// dissolved into a single Pokedex bit like every previous ending did.
//
// Only the two endings the player CHOOSES bank a pet -- farewell and release.
// A runaway does not: it is the game's one punishing outcome, and letting a
// neglected pet come back as a team member would take the sting out of it.
#define PARTY_SLOTS 6
// The box: storage beyond the six that fight, big enough to keep one of every species (56 boxes of 18).
// It does not fit in NVS, so on the board it lives in a file in the internal flash (FFat), which an update
// does not erase. A save from when the box had 18 slots in NVS is moved over the first time it loads.
#define BOX_SLOTS 1008
#define BOX_LEGACY_SLOTS 18
#define MOVE_SLOTS 4    // the same four every trainer gets in the real games

// A retired pet. Its level is frozen at the moment it joined; it does not keep
// ageing, and nothing about it can be trained any further.
struct PartyMon {
  int16_t dex = 0;      // Pokedex number, 0 = empty slot
  uint16_t level = 1;   // frozen at the moment it was banked
  uint16_t medals = 0;  // what it earned in life
  uint8_t ivAtk = 0, ivDef = 0, ivSpe = 0, ivHp = 0;
  uint8_t trAtk = 0, trDef = 0, trSpe = 0;
  uint8_t shiny = 0;
  char nick[12] = "";
  // Frozen with everything else: the moves you chose while it was alive are
  // what it fights with forever. 0 = empty slot (MOVE_TBL[0] is the "-" filler).
  // Appended at the END of the struct on purpose -- Party::begin() migrates
  // older, shorter blobs by length, and that only works if nothing moved.
  uint8_t moves[MOVE_SLOTS] = { 0, 0, 0, 0 };

  bool empty() const { return dex < 1; }
};

// Keep the on-disk record size. Zero is frozen. Live values 1 and 2 from
// older saves mean growing and held respectively, with no partial EXP stored.
constexpr uint16_t EXP_PER_LEVEL = 100;
struct __attribute__((packed)) PartyExt {
  uint32_t ageMinutes;
  // The uint32_t epoch fits in 49,711 days. The old high half was zero.
  uint16_t bornDay, evoAction;
  uint8_t bond, fullness, joy, energy, hygiene;
  enum : uint8_t { Stored = 0, Growing = 1, KeepForm = 2 };
  uint8_t live;
  static constexpr uint8_t encode(bool held, uint8_t progress) {
    return 2 * progress + (held ? KeepForm : Growing);
  }
  bool valid() const { return live <= encode(true, EXP_PER_LEVEL - 1); }
  bool held() const { return live && live % 2 == 0; }
  uint8_t progress() const { return live ? (live - 1) / 2 : 0; }
};

static_assert(UINT32_MAX / 86400u <= UINT16_MAX && offsetof(PartyExt, bond) == 8,
              "Preserve pre-evolution party records when changing day storage");
static_assert(sizeof(PartyExt) == 14 && 2 * EXP_PER_LEVEL <= UINT8_MAX,
              "Migrate party and box records before changing the EXP encoding");

// The box as bytes, for its file and for backups: a header and one record for each occupied slot.
#define BOX_HDR 4
#define BOX_REC (2 + sizeof(PartyMon) + sizeof(PartyExt) + 1)
#define BOX_BLOB_MAX (BOX_HDR + BOX_SLOTS * BOX_REC)
size_t boxStoreRead(uint8_t *out, size_t cap);              // 0 if there is none
bool boxStoreWrite(const uint8_t *data, size_t n);
void boxStoreClear();

class Party {
public:
  PartyExt ext[PARTY_SLOTS];
  PartyExt boxExt[BOX_SLOTS];
  PartyMon slots[PARTY_SLOTS];
  PartyMon box[BOX_SLOTS];
  // How much health each one has left, in percent (0 = fainted). Kept beside the
  // records, not inside them, so the stored team format does not change. They move
  // together with their Pokemon between the team and the box.
  uint8_t hpPct[PARTY_SLOTS];
  uint8_t boxHpPct[BOX_SLOTS];

  Party() { for (auto &p : hpPct) p = 100; for (auto &p : boxHpPct) p = 100; memset(ext, 0, sizeof(ext)); memset(boxExt, 0, sizeof(boxExt)); }
  bool anyHurt() const;          // anyone in the team or the box below full health
  void healAll();                // everyone back to full: the Pokemon Center

  void begin();                 // load from NVS
  uint8_t count() const;
  bool isFull() const { return count() >= PARTY_SLOTS; }
  int firstFree() const;        // index of the first empty slot, -1 if full
  bool add(const PartyMon &m);  // into the first free slot; false if full
  void replaceAt(uint8_t i, const PartyMon &m);
  void releaseAt(uint8_t i);    // free a slot again
  void save();
  uint16_t boxCount() const;
  int boxFirstFree() const;
  bool boxAdd(const PartyMon &m, PartyExt care = {}, uint8_t hp = 100);     // into the first free box slot
  void boxReleaseAt(uint16_t i);
  void boxSave();
  // Swaps a party slot with a box slot. Either may be empty, so this doubles as
  // deposit and withdraw rather than needing three separate operations.
  void swapPartyBox(uint8_t partyIdx, uint16_t boxIdx);

  // combat stats of a party member, same formula as the live pet's
  uint16_t atkOf(const PartyMon &m) const;
  uint16_t defOf(const PartyMon &m) const;
  uint16_t speOf(const PartyMon &m) const;
  uint16_t vitOf(const PartyMon &m) const;
  uint16_t spaOf(const PartyMon &m) const;
  uint16_t spdOf(const PartyMon &m) const;

private:
  void boxLoad();
  bool boxStore() const;
  Preferences prefs;
};

extern Party party;
