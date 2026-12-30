#pragma once
#include "pet.h"

// Only the offered partner travels. Nicknames and owner data stay on the board.
struct TradeOffer {
  PartyMon mon;
  PartyExt care;
  uint8_t hp, item;
  bool valid() const;
};

enum class TradePhase : uint8_t { Offer, Accept, Mutual, Prepared, Applied };
struct TradePacket {
  uint32_t session, reply;
  uint16_t build;
  TradePhase phase;
  uint8_t version;
  TradeOffer offer;
};
static_assert(sizeof(TradeOffer) == 46 && sizeof(TradePacket) == 60, "Version the trade wire format before changing it");

struct PartnerTrade {
  TradePacket local{}, peer{};
  static constexpr uint8_t version = 1;
  bool active() const { return local.session != 0; }
  bool paired() const { return active() && peer.reply == local.session; }
  bool canLeave() const { return local.phase <= TradePhase::Accept || complete(); }
  bool complete() const { return local.phase == TradePhase::Applied && peer.phase == TradePhase::Applied; }
  bool start(const Pet &p, uint32_t session, uint16_t build);
  bool receive(const TradePacket &other);
  bool confirm(const Pet &p);
  bool advance(Pet &p);
  static bool recover(Pet &p);
private:
  bool unchanged(const Pet &p) const;
  static bool apply(Pet &p, const TradeOffer &offered, const TradeOffer &received, const EvolutionBag &after);
};
