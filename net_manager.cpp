#include "net_manager.h"
#include "net_store.h"
#include <stdlib.h>
#include <stdarg.h>

namespace networks {
Manager net;
static ProfileStore store;
void Manager::begin() {
  Preferences p;
  damaged=!p.begin("wifi",false) || !store.load(p,book);
  if (damaged) result=Storage;
  if (p.getBytesLength("recent")==sizeof(cached)) p.getBytes("recent",&cached,sizeof(cached));
  if (cached.name[32] || book.find(cached.name)<0) cached={};
  p.end();
}
Result Manager::save(const Book &b) {
  if (damaged || !b.valid()) return Storage;
  Preferences p;
  if (!p.begin("wifi",false) || !store.write(p,b)) return Storage;
  History nextHistory[capacity]{};
  for (int i=0;i<b.count;i++) {
    int old=book.find(b.items[i].name);
    if (old>=0 && !strcmp(book.items[old].key,b.items[i].key)) nextHistory[i]=history[old];
  }
  memcpy(history,nextHistory,sizeof(history));
  book=b;
  if (book.find(cached.name)<0) { cached={}; if (p.isKey("recent")) p.remove("recent"); }
  if (book.find(lastName)<0) { lastName[0]=0; lastSync=0; rssi=0; }
  p.end();
  revision++;
  return result=Saved;
}
Result Manager::queue(Job task,int index,const Book *draft) {
  if (busy()) return Busy;
  if (book.off) return Disabled;
  if (task==Test && (index<0 || index>=book.count)) return Invalid;
  if (task==Trial && (!draft || index<0 || index>=draft->count || !draft->valid())) return Invalid;
  if (task==Scan) found=0;
  target=index;
  if (draft) pending=*draft;
  job=task;
  ticket++;
  return result=Working;
}
Result Manager::finish(Result status) {
  if (job==Trial && status==Success && !stop) status=save(pending);
  pending=Book{};
  job=None;
  return result=status;
}
Result Manager::edit(int i,const Profile &entry,bool trial) {
  if (busy()) return Busy;
  if (!validKey(entry.key) || !clean(entry.name) || !clean(entry.key)) return Invalid;
  Book draft=book;
  Result r=draft.put(i,entry);
  if (r!=Saved) return r;
  return trial?queue(Trial,i,&draft):save(draft);
}

static int digit(char c) {
  if (c>='0' && c<='9') return c-'0';
  if (c>='a' && c<='f') return c-'a'+10;
  return -1;
}
static bool decode(char *out,size_t cap,const char *hex) {
  if (!hex || !*hex) return false;
  for (;*hex;hex+=2) {
    int a=digit(hex[0]), b=digit(hex[1]);
    if (cap--<=1 || a<0 || b<0 || !(a|b)) return false;
    *out++=(char)(a*16+b);
  }
  *out=0;
  return true;
}
static int number(const char *s) {
  if (!s || !*s || strlen(s)>9) return -1;
  for (const char *c=s;*c;c++) if (!isdigit((unsigned char)*c)) return -1;
  return atoi(s);
}
Result Manager::command(const char *cmd,bool phone) {
  if (!strcmp(cmd,"list")) return result;
  if (phone && !strcmp(cmd,"close")) { stop=true; return Idle; }
  if (busy()) return Busy;
  if (!strcmp(cmd,"scan")) return queue(Scan);
  char data[256];
  if (strlen(cmd)>=sizeof(data)) return Invalid;
  strcpy(data,cmd);
  char *ptr=nullptr;
  const char *op=strtok_r(data," ",&ptr);
  auto arg=[&](){return strtok_r(nullptr," ",&ptr);};
  if (!op) return Invalid;
  if (number(arg())!=(int)revision) return Stale;
  int i=number(arg());
  if (i<0 || i>book.count) return Invalid;
  if (!strcmp(op,"put") || !strcmp(op,"try")) {
    bool trial=!strcmp(op,"try");
    int flags=number(arg());
    Profile entry{};
    if (flags<0 || flags>7 || !decode(entry.name,sizeof(entry.name),arg())) return Invalid;
    entry.flags=flags;
    const char *key=arg();
    if (!key || arg()) return Invalid;
    if (!strcmp(key,"keep")) {
      if (i>=book.count || strcmp(entry.name,book.items[i].name)) return Invalid;
      strcpy(entry.key,book.items[i].key);
    } else if (strcmp(key,"open") && !decode(entry.key,sizeof(entry.key),key)) return Invalid;
    if (phone && !trial && (i>=book.count || strcmp(key,"keep"))) return Invalid;
    return edit(i,entry,trial);
  }
  if (i>=book.count) return Invalid;
  if (!strcmp(op,"test") && !arg()) return queue(Test,i);
  Book draft=book;
  if (!strcmp(op,"del") && !arg()) draft.erase(i);
  else if (!strcmp(op,"move") && draft.move(i,number(arg())) && !arg()) {}
  else return Invalid;
  return save(draft);
}

struct Json {
  char buf[4608];
  size_t size;
  void add(const char *fmt,...) {
    if (size>=sizeof(buf)) return;
    va_list args; va_start(args,fmt);
    size+=vsnprintf(buf+size,sizeof(buf)-size,fmt,args);
    va_end(args);
  }
  void name(const char *s) {
    for (;*s;s++) add("%02x",(unsigned char)*s);
  }
};
const char *Manager::reply(const char *cmd,bool phone) {
  Result r=command(cmd,phone);
  static Json j;
  j.size=0;
  j.add("{\"revision\":%u,\"state\":%d,\"task\":%d,\"ticket\":%u,\"busy\":%d,\"off\":%d,\"scans\":%lu,\"joins\":%lu,\"radioMs\":%lu,\"profiles\":[",
        revision,r,job,ticket,busy(),book.off,(unsigned long)scans,(unsigned long)joins,(unsigned long)radioMs);
  for (int i=0;i<book.count;i++) {
    const Profile &p=book.items[i];
    j.add("%s[\"",
          i?",":"");
    j.name(p.name);
    j.add("\",%u,%lu,%d,%d]",p.flags,(unsigned long)history[i].last,!!p.key[0],history[i].auth>=2);
  }
  j.add("],\"scan\":[");
  for (int i=0;i<found;i++) {
    j.add("%s[\"",i?",":"");
    j.name(nearby[i].name);
    j.add("\",%d,%d]",nearby[i].signal,nearby[i].open);
  }
  j.add("]}");
  return j.size<sizeof(j.buf)?j.buf:"{\"state\":8}";
}
}
