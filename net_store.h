#pragma once
#include "net_profiles.h"
#ifdef ARDUINO_ARCH_ESP32
#include <FFat.h>
#endif

namespace networks {
// The save can leave less than one full profile list free in NVS.
class ProfileStore {
  struct Record {
    uint32_t serial;
    Book book;
    uint8_t pad[2];
    uint32_t crc;
    uint32_t checksum() const {
      uint32_t c=~0u;
      const auto *bytes=reinterpret_cast<const uint8_t *>(this);
      for (size_t i=0;i<offsetof(Record,crc);i++) {
        c^=bytes[i];
        for (int bit=0;bit<8;bit++) c=(c>>1)^(0xEDB88320u & (0u-(c&1)));
      }
      return ~c;
    }
  };
  static_assert(sizeof(Record)==1004,"Change the store version before changing its layout");
  Record buffer{};
  uint32_t serial=0;
  int slot=-1;
  static const char *path(int i) { return i?"/wifi1.bin":"/wifi0.bin"; }

  bool exists(Preferences &p,int i) {
#ifdef ARDUINO_ARCH_ESP32
    return FFat.exists(path(i));
#else
    return p.isKey(path(i));
#endif
  }
  bool read(Preferences &p,int i) {
    uint8_t *bytes=reinterpret_cast<uint8_t *>(&buffer);
#ifdef ARDUINO_ARCH_ESP32
    File f=FFat.open(path(i),FILE_READ);
    if (!f || f.size()!=sizeof(buffer) || f.read(bytes,sizeof(buffer))!=sizeof(buffer)) return false;
#else
    if (p.getBytes(path(i),bytes,sizeof(buffer))!=sizeof(buffer)) return false;
#endif
    return buffer.book.valid() && buffer.crc==buffer.checksum();
  }
  void remove(Preferences &p,int i) {
#ifdef ARDUINO_ARCH_ESP32
    FFat.remove(path(i));
#else
    p.remove(path(i));
#endif
  }
public:
  bool write(Preferences &p,const Book &b) {
    if (!b.valid()) return false;
    int dest=slot==0?1:0;
    buffer.serial=serial+1;
    buffer.book=b;
    buffer.crc=buffer.checksum();
    const uint8_t *bytes=reinterpret_cast<const uint8_t *>(&buffer);
#ifdef ARDUINO_ARCH_ESP32
    if (FFat.freeBytes()<8192) return false;
    File f=FFat.open(path(dest),FILE_WRITE);
    if (!f) return false;
    bool written=f.write(bytes,sizeof(buffer))==sizeof(buffer);
    f.close();
#else
    bool written=p.putBytes(path(dest),bytes,sizeof(buffer))==sizeof(buffer);
#endif
    if (!written || !read(p,dest) || buffer.serial!=serial+1 || memcmp(&buffer.book,&b,sizeof(b))) {
      if (exists(p,dest)) remove(p,dest);
      return false;
    }
    if (slot>=0) remove(p,slot);
    slot=dest;
    serial=buffer.serial;
    buffer={};
    return true;
  }

  bool load(Preferences &p,Book &book) {
#ifdef ARDUINO_ARCH_ESP32
    if (!FFat.begin(false)) return false;
#endif
    slot=-1; serial=0;
    bool any=false;
    book=Book{};
    for (int i=0;i<2;i++) {
      if (!exists(p,i)) continue;
      any=true;
      if (!read(p,i)) continue;
      if (slot<0 || int32_t(buffer.serial-serial)>0) {
        slot=i; serial=buffer.serial; book=buffer.book;
      }
    }
    buffer={};
    if (slot<0) {
      if (p.isKey("profiles")) {
        size_t size=p.getBytes("profiles",&book,sizeof(book));
        if (size!=offsetof(Book,items)+book.count*sizeof(Profile) || !book.valid()) {
          book=Book{};
          return false;
        }
      } else {
        Profile legacy{};
        p.getString("ssid",legacy.name,sizeof(legacy.name));
        if (!legacy.name[0]) return !any;
        p.getString("pass",legacy.key,sizeof(legacy.key));
        legacy.flags=Auto;
        book.put(0,legacy);
      }
      if (!write(p,book)) return false;
    } else if (exists(p,1-slot)) remove(p,1-slot);
    for (const char *key:{"profiles","ssid","pass"}) if (p.isKey(key)) p.remove(key);
    return true;
  }
};
}
