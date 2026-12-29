#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <Preferences.h>

namespace networks {
constexpr int capacity = 10, visible = 24;
enum Flags : uint8_t { Auto = 1, Hidden = 2, Metered = 4 };
enum Result : uint8_t { Idle, Working, Success, Absent, Auth, Offline, Failed, Busy, Invalid, Full, Storage, Stale, Disabled, Saved };
enum Job : uint8_t { None, Scan, Test, Trial, Sync };
struct Profile {
  char name[33], key[65];
  uint8_t flags;
};
struct Book {
  uint8_t version = 1, count = 0, off = 0, rate = 0;
  Profile items[capacity] = {};
  int find(const char *name) const {
    for (int i=0;i<count;i++) if (!strcmp(items[i].name,name)) return i;
    return -1;
  }
  bool valid() const {
    if (version!=1 || count>capacity || off>1 || rate>4) return false;
    for (int i=0;i<count;i++) {
      const Profile &p=items[i];
      if (!p.name[0] || p.name[32] || p.key[64] || p.flags>7 || find(p.name)!=i) return false;
    }
    return true;
  }
  Result put(int index, const Profile &p) {
    if (index<0 || index>count || !p.name[0] || p.name[32] || p.key[64] || p.flags>7) return Invalid;
    int duplicate=find(p.name);
    if (duplicate>=0 && duplicate!=index) return Invalid;
    if (index==count && count==capacity) return Full;
    if (index==count) count++;
    items[index]=p;
    return Saved;
  }
  bool move(int index, int dest) {
    if (index<0 || index>=count || dest<0 || dest>=count) return false;
    Profile p=items[index];
    int dir=index<dest?1:-1;
    for (int i=index;i!=dest;i+=dir) items[i]=items[i+dir];
    items[dest]=p;
    return true;
  }
  bool erase(int index) {
    if (!move(index,count-1)) return false;
    items[--count]={};
    return true;
  }
};
static_assert(sizeof(Book)==4+capacity*99,"Keep the v1 record padding-free or migrate its format");
struct Access {
  char name[33];
  int8_t signal;
  uint8_t channel, mac[6];
  bool open;
};
struct History {
  uint32_t last, retry;
  uint8_t bad, auth;
  bool blocked(uint32_t now) const { return auth>=2 || (retry && (int32_t)(now-retry)<0); }
  void fail(Result r,uint32_t now) {
    if (r==Auth && auth<2) auth++;
    if (bad<5) bad++;
    retry=now+(r==Offline?900000UL:60000UL);
  }
};
struct Cache {
  char name[33];
  uint8_t channel,mac[6];
};
constexpr uint32_t minute=60000;
inline uint32_t retryDelay(int failures) {
  return minute*(failures>=5?180:(15u<<(failures>0?failures-1:0)));
}
inline uint32_t period(int pct,bool usb,bool saver,int rate) {
  if (rate==4 || saver || (!usb && pct>=0 && pct<15)) return 0;
  if (rate) return minute*(30u<<(rate-1));
  return minute*(usb || pct<0 || pct>=60 ? 30 : pct>=30 ? 60 : 120);
}
inline bool needGps(uint32_t ageSec,bool sameAp,unsigned steps,bool moved) {
  return moved || !sameAp || ageSec>=6*3600 || steps>=500;
}
inline int score(const Profile &p,int index,const History &h,int signal,uint32_t now) {
  if (!(p.flags&Auto) || signal < -85 || h.blocked(now)) return -10000;
  return 2000-index*14+signal+(h.last?10:0)-h.bad*24-((p.flags&Metered)?200:0);
}
inline int fastIndex(const Book &book,const Cache &cached,const History *history,uint32_t now) {
  if (book.off || !cached.channel) return -1;
  for (int i=0;i<book.count;i++) {
    const Profile &p=book.items[i];
    if (!(p.flags&Auto) || history[i].blocked(now)) continue;
    if (p.flags&Metered) continue;
    return !strcmp(p.name,cached.name)?i:-1;
  }
  return -1;
}
inline bool validKey(const char *s) {
  const size_t n=strlen(s);
  if (n==64) { for (;*s;s++) if (!isxdigit((unsigned char)*s)) return false; return true; }
  return !n || (n>=8 && n<=63);
}
inline bool clean(const char *s) {
  for (;*s;s++) if ((unsigned char)*s<32 || *s==127) return false;
  return true;
}
}
