#pragma once
#include "dex.h"

namespace journey {
constexpr int total = 201, regions = 9, none = 255;
static_assert(REGION_ALL == regions && REGION_COUNT == regions + 1, "Update journey region mapping");
enum Terrain : uint8_t { Bay, Grove, Summit, Dunes, Canal, Orchard, Crater, Tundra, Cove, Ruins, Marsh, Ridge, Terrains };
enum Task : uint8_t { CatchFish, Meal, WildWin };
enum Sky : uint8_t { Clear, Rain, Snow, Stars, Blossom };
constexpr uint8_t region(int id) { return id % regions; }
constexpr int size(int r) { return (total + regions - 1 - r) / regions; }
constexpr int index(int r, int slot) { return r + slot * regions; }
constexpr int terrain(int id) { return (id / regions + 2 * region(id)) % Terrains; }
constexpr int motif(int id) { return (region(id) * 2 + id / (regions * Terrains) + terrain(id) * 3) % 18; }
constexpr bool water(int t) { return t == Bay || t == Canal || t == Cove || t == Marsh; }
constexpr Task task(int id) {
  return water(terrain(id)) ? CatchFish : (terrain(id) % 2 ? Meal : WildWin);
}
inline uint8_t souvenir(int id) {
  constexpr uint8_t items[Terrains] = {39,14,4,32,36,33,11,12,5,9,22,30};
  return items[terrain(id)];
}
constexpr int evolutionSite(int target) {
  return target == 863 ? Ridge : target == 980 ? Marsh : target == 864 ? Cove :
         target == 964 ? Bay : -1;
}
inline uint8_t type(int id) {
  constexpr uint8_t types[Terrains] = {T_WATER,T_GRASS,T_ROCK,T_GROUND,T_ELECTRIC,T_BUG,
    T_FIRE,T_ICE,T_FAIRY,T_GHOST,T_POISON,T_FLYING};
  return types[terrain(id)];
}
constexpr uint32_t day(uint32_t local) { return local < 25200 ? 0 : (local - 25200) / 86400; }
inline Sky sky(int id, uint32_t local) {
  const unsigned hour = local / 3600 % 24;
  const unsigned roll = (id * 7 + local / 21600) % 5;
  const int t = terrain(id);
  if (t == Tundra || (t == Summit && roll < 2)) return Snow;
  if (t != Dunes && t != Crater && roll < (water(t) ? 2u : 1u)) return Rain;
  if (hour < 6 || hour >= 19) return Stars;
  return (t == Orchard || t == Grove) ? Blossom : Clear;
}
struct Marks {
  uint8_t bits[(total + 7) / 8] = {};
  bool has(int i) const { return i >= 0 && i < total && (bits[i/8] & (1u << (i%8))); }
  bool add(int i) {
    if (i < 0 || i >= total || has(i)) return false;
    bits[i/8] |= 1u << (i%8);
    return true;
  }
  int count(int r = -1) const {
    int n = 0;
    for (int i = r < 0 ? 0 : r; i < total; i += r < 0 ? 1 : regions) n += has(i);
    return n;
  }
};
enum Mode : uint8_t { Home, Short, Tour, Returning };
struct State {
  uint32_t since = 0;
  Marks visited, stamps, completed;
  uint8_t version = 1, mode = Home, place = none, activity = 0;
  uint8_t reserved[2] = {};
  bool away() const { return mode != Home && place < total; }
  bool longTrip() const { return mode == Tour || mode == Returning; }
  bool valid() const {
    if (version != 1 || mode > Returning || activity > 1) return false;
    if (mode == Home ? place != none : place >= total || !visited.has(place)) return false;
    for (int i = 0; i < total; ++i)
      if ((stamps.has(i) && !visited.has(i)) || (completed.has(i) && !stamps.has(i))) return false;
    return true;
  }
  void home() { mode = Home; place = none; activity = 0; }
  int choose(uint16_t mask, uint32_t roll) const {
    for (int pass = 0; pass < 3; ++pass) {
      for (int k = 0, i = roll % total; k < total; ++k, i = (i + 47) % total) {
        if (!(mask & (1u << region(i))) || i == place) continue;
        if (pass == 0 ? !visited.has(i) : pass == 1 ? !stamps.has(i) : true) return i;
      }
    }
    return none;
  }
  bool arrive(Mode next, uint32_t local, uint16_t mask, uint32_t roll) {
    if (!mask || !local || (next != Short && next != Tour)) return false;
    const int dest = choose(mask, roll);
    if (dest == none) return false;
    mode = next; since = day(local); place = dest; activity = 0;
    visited.add(place);
    return true;
  }
  bool advance(uint32_t local, uint16_t mask) {
    if (!longTrip() || day(local) <= since) return false;
    if (mode == Returning) { home(); return true; }
    return arrive(Tour, local, mask, day(local)*97u + place*31u);
  }
  bool note(Task action) {
    if (!longTrip() || activity || completed.has(place) || task(place) != action) return false;
    activity = 1;
    return true;
  }
  bool claim() { return longTrip() && activity && stamps.has(place) && completed.add(place); }
};
static_assert(sizeof(State) == 88, "Migrate the journey save before changing its size");
}
