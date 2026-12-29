#pragma once
#include "net_profiles.h"

namespace networks {
struct Manager {
  Book book, pending;
  History history[capacity]{};
  Cache cached{};
  Access nearby[visible]{};
  uint8_t found=0;
  Result result=Idle;
  Job job=None;
  unsigned revision=1, ticket=0;
  int target=-1;
  bool locked=false, radio=false, portal=false, stop=false, damaged=false;
  uint32_t portalUntil=0, lastSync=0, next=0, radioMs=0, scans=0, joins=0;
  char apName[24]{}, apKey[18]{}, lastName[33]{};
  int8_t rssi=0;
  uint8_t modules[41][41]{}, qrSize=0;
  void begin();
  bool busy() const { return locked || radio || job!=None; }
  Result save(const Book &b);
  Result queue(Job task,int index=-1,const Book *draft=nullptr);
  Result finish(Result status);
  Result edit(int i,const Profile &entry,bool trial);
  Result command(const char *command,bool phone);
  const char *reply(const char *command,bool phone=false);
};
extern Manager net;
}
bool wifiPortalOpen();
void wifiPortalClose();
void wifiContext(int battery,bool usb,bool saver,uint32_t steps,uint32_t epoch);
