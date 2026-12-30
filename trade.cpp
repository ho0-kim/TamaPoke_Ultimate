#include "trade.h"
#include "save.h"
#include <cstring>

namespace {
struct LegacyReceipt {
  TradeOffer from, to;
  uint16_t committed;
};
struct Receipt {
  LegacyReceipt offers;
  EvolutionBag after;
};
constexpr char receiptKey[] = "swapDue";

bool transferable(int dex, uint8_t item) {
  if (!item) return true;
  for (unsigned i = EVO_OFFSETS[dex]; i < EVO_OFFSETS[dex+1]; i++) {
    const auto &r = EVOLUTION_RULES[i];
    if (r.held && r.item == item) return true;
  }
  return false;
}
}

bool TradeOffer::valid() const {
  const auto &m = mon;
  if (m.dex < 1 || m.dex > DEX_COUNT || m.level < 1 || m.level > MAX_LEVEL ||
      m.shiny > 1 || hp > 100 || m.ivHp > 31 || m.ivAtk > 31 || m.ivDef > 31 || m.ivSpe > 31 ||
      m.trAtk > 100 || m.trDef > 100 || m.trSpe > 100 || !care.valid() || !care.live ||
      care.bond > 100 || care.fullness > 100 || care.hygiene > 100 || care.energy > 100 || care.joy > 100 ||
      (m.level == MAX_LEVEL && care.progress()) || !transferable(m.dex,item)) return false;
  for (char c : m.nick) if (c) return false;
  for (uint8_t mv : m.moves) if (mv >= MOVE_COUNT) return false;
  return true;
}

bool PartnerTrade::start(const Pet &p, uint32_t session, uint16_t build) {
  *this = {};
  if (!session || !p.canSwap() || p.frozen || p.tripTale || p.jobKind != JOB_NONE) return false;
  TradeOffer offer{p.currentMon(), p.currentCare(), p.hpPct, 0};
  memset(offer.mon.nick, 0, sizeof(offer.mon.nick));
  if (p.hasEvoItem(p.evoEquipped) && transferable(p.speciesId,p.evoEquipped)) offer.item = p.evoEquipped;
  if (!offer.valid()) return false;
  local = {session, 0, build, TradePhase::Offer, version, offer};
  return true;
}

bool PartnerTrade::receive(const TradePacket &other) {
  if (!active() || other.version != version || other.build != local.build || !other.session ||
      other.session == local.session || other.phase > TradePhase::Applied ||
      (other.reply && other.reply != local.session) ||
      (other.phase != TradePhase::Offer && !other.reply) || !other.offer.valid()) return false;
  if (!peer.session && other.phase != TradePhase::Offer) return false;
  if (other.phase >= TradePhase::Prepared && local.phase < TradePhase::Mutual) return false;
  if (other.phase == TradePhase::Applied && local.phase < TradePhase::Prepared) return false;
  if (peer.session && (peer.session != other.session || other.phase < peer.phase ||
      (peer.reply && !other.reply) || memcmp(&other.offer, &peer.offer, sizeof(TradeOffer)))) return false;
  if (other.phase >= TradePhase::Mutual && local.phase == TradePhase::Offer) return false;
  peer = other;
  local.reply = other.session;
  return true;
}

bool PartnerTrade::unchanged(const Pet &p) const {
  const auto &m = local.offer.mon;
  return p.canSwap() && !p.frozen && p.speciesId == m.dex && p.level() == m.level &&
         p.ivHp == m.ivHp && p.ivAtk == m.ivAtk && p.ivDef == m.ivDef && p.ivSpe == m.ivSpe &&
         (!local.offer.item || (p.evoEquipped == local.offer.item && p.hasEvoItem(local.offer.item))) &&
         (!peer.offer.item || peer.offer.item == local.offer.item || p.evoBag.fits(peer.offer.item)) &&
         regionAvailable(regionOfDex(peer.offer.mon.dex));
}

bool PartnerTrade::confirm(const Pet &p) {
  if (!paired() || local.phase != TradePhase::Offer || !unchanged(p)) return false;
  local.phase = TradePhase::Accept;
  return true;
}

bool PartnerTrade::advance(Pet &p) {
  if (!paired() || local.phase == TradePhase::Offer || peer.phase == TradePhase::Offer) return true;
  if (local.phase == TradePhase::Accept) local.phase = TradePhase::Mutual;
  if (local.phase == TradePhase::Mutual && peer.phase >= TradePhase::Mutual) {
    if (!unchanged(p) || !p.opened || p.prefs.getBytesLength(receiptKey)) return false;
    Receipt journal{{local.offer, peer.offer, 0}, p.evoBag};
    if (local.offer.item && !journal.after.consume(local.offer.item)) return false;
    if (peer.offer.item && !journal.after.add(peer.offer.item)) return false;
    if (p.prefs.putBytes(receiptKey, &journal, sizeof(journal)) != sizeof(journal)) return false;
    local.phase = TradePhase::Prepared;
  }
  if (local.phase == TradePhase::Prepared && peer.phase >= TradePhase::Prepared) {
    Receipt journal{};
    if (p.prefs.getBytes(receiptKey, &journal, sizeof(journal)) != sizeof(journal) ||
        memcmp(&journal.offers.from, &local.offer, sizeof(TradeOffer)) ||
        memcmp(&journal.offers.to, &peer.offer, sizeof(TradeOffer))) return false;
    journal.offers.committed = 1;
    if (p.prefs.putBytes(receiptKey, &journal, sizeof(journal)) != sizeof(journal) || !recover(p)) return false;
    local.phase = TradePhase::Applied;
  }
  return true;
}

bool PartnerTrade::recover(Pet &p) {
  if (!p.opened) return false;
  const size_t n = p.prefs.getBytesLength(receiptKey);
  if (n != sizeof(LegacyReceipt) && n != sizeof(Receipt)) return false;
  Receipt record{};
  auto &journal = record.offers;
  if (p.prefs.getBytes(receiptKey, &record, n) != n ||
      !journal.from.valid() || !journal.to.valid()) return false;
  if (n == sizeof(LegacyReceipt)) {
    record.after = p.evoBag;
    if (journal.from.item) record.after.counts[journal.from.item - 1] = 0;
    if (journal.to.item) record.after.counts[journal.to.item - 1] = 1;
  }
  // A local reservation alone does not prove the other board saved its offer.
  if (!journal.committed) {
    p.prefs.remove(receiptKey);
    return false;
  }
  if (journal.committed != 1 || !apply(p, journal.from, journal.to, record.after)) return false;
  return p.prefs.remove(receiptKey);
}

bool PartnerTrade::apply(Pet &p, const TradeOffer &offered, const TradeOffer &received, const EvolutionBag &after) {
  p.restoreFrom(received.mon, received.care, received.hp, false);
  // A retry after power loss must restore the agreed totals exactly once.
  p.evoBag = after;
  p.evoEquipped = received.item;
  p.exchangeWith(offered.mon.dex, false);
  p.save();
  EvolutionBag bag;
  return !p.prefs.getBool(SAVE_CUT_KEY,true) && p.prefs.getShort("dexn",0) == p.speciesId &&
         p.prefs.getUShort("xp", UINT16_MAX) == p.experience &&
         p.prefs.getBytes("evbag",&bag,sizeof(bag)) == sizeof(bag) && !memcmp(&bag, &after, sizeof(bag)) &&
         p.prefs.getUChar("eveq", UINT8_MAX) == received.item;
}
