#pragma once
#include "net_text.h"

namespace networkUi {
using networks::net;
enum Page { Root, List, ScanList, Edit, Advanced, Setup, Status, Consent, Delete, NameInput, KeyInput, Public, Portal, Wait };
static Page page=Root, parent=Root;
static int offset=0, selected=0, charset=0;
static networks::Profile draft{};
static unsigned version=0;
static bool reveal=false;
static uint32_t blink=0;
static int px,py;
static bool drawing;

static void reset() {
  if (net.portal) wifiPortalClose();
  draft={};
  page=Root;
  offset=0;
  reveal=false;
}

static bool button(int x,int y,int w,int h,const char *s,uint16_t bg=UI_WHITE) {
  if (!drawing) return px>=x && px<x+w && py>=y && py<y+h;
  pressPaint.rect(x,y,w,h,11,bg);
  char buf[100];
  snprintf(buf,sizeof(buf),"%s",s);
  size_t len=strlen(buf);
  while (len && uiTextWidth(UIF_TINY,buf)>w-12) {
    do { len--; } while (len && ((unsigned char)buf[len]&0xc0)==0x80);
    buf[len]=0;
  }
  uiTextFit(UIF_SMALL,x+w/2,y+h/2+7,buf,UI_INK,1,w-12);
  return false;
}
static void title(const char *s) {
  if (drawing) uiTextFit(UIF_MID,CX,53,s,UI_INK,1,242);
}
static bool row(int i,const char *s,uint16_t bg=UI_WHITE) {
  return button(85,88+i*54,296,49,s,bg);
}
static bool toggle(int i,const char *name,bool value) {
  char buf[100];
  snprintf(buf,sizeof(buf),"%s   %s",name,T(value?S_ON_LBL:S_OFF_LBL));
  return row(i,buf,value?0xBFB7:UI_WHITE);
}
static bool back(bool pair=false) {
  return button(pair?98:129,364,pair?128:208,48,T(S_EV_BACK));
}
static bool more(const char *s) {
  return button(240,364,128,48,s,0xBEFE);
}
static void notice(networks::Result r,Page to) {
  parent=to;
  page=Wait;
  net.result=r;
  draft={};
}
static bool inside() { return page!=Root; }
static void swipe(int dir) {
  if (page==List || page==ScanList) {
    int count=page==List?net.book.count:net.found;
    int pages=(count+3)/4;
    if (pages) offset=4*((offset/4+pages+(dir>0?-1:1))%pages);
  } else reset();
}
static void beginEdit(int i) {
  selected=i;
  version=net.revision;
  page=Edit;
}
static void save(networks::Book &b,Page to) {
  if (net.busy() || version!=net.revision) { notice(net.busy()?networks::Busy:networks::Stale,Root); return; }
  auto r=net.save(b);
  if (r==networks::Saved) { page=to; version=net.revision; }
  else notice(r,Root);
}
static void keyPage(Page target) {
  page=target;
  charset=0; reveal=false; blink=0;
}
static const char *keys[]={"abcdefghijklmnopqrstuvwxyz","ABCDEFGHIJKLMNOPQRSTUVWXYZ","0123456789!@#$%^&*()-_=+ .",R"NET(~`[]{}|\:;"'<>,?/!@#^&+-. )NET"};
static int keyWidth(int i) {return i<6 || i>=24?54:60;}
static int keyX(int i) {return keyWidth(i)==54?68+(i%6)*55:47+(i%6)*62;}
static int keyY(int i) {return 110+(i/6)*46;}
static bool eraseKey(int x,int y) {
  if ((page!=NameInput && page!=KeyInput) || x<keyX(29) || x>=keyX(29)+keyWidth(29) || y<keyY(29) || y>=keyY(29)+44) return false;
  char *text=page==NameInput?draft.name:draft.key;
  if (*text) text[strlen(text)-1]=0;
  return true;
}
static void keyboard() {
  bool ssid=page==NameInput;
  char *text=ssid?draft.name:draft.key;
  int n=strlen(text);
  char buf[84];
  snprintf(buf,sizeof(buf),"%s  %d/%d",ssid?"SSID":label(Password),n,ssid?32:64);
  title(buf);
  if (drawing) {
    strcpy(buf,text);
    if (!ssid && !reveal) {
      memset(buf,'*',n);
      if (n && (int32_t)(blink-millis())>0) buf[n-1]=text[n-1];
    }
    char *start=buf;
    while (*start && uiTextWidth(UIF_SMALL,start)>221) start++;
    uiTextFit(UIF_SMALL,ssid?CX:196,94,*start?start:"_",UI_INK,1,230);
  }
  if (!ssid && button(310,62,74,44,reveal?"***":label(Show))) reveal=!reveal;
  for (int i=0;i<30;i++) {
    int x=keyX(i);
    char key[2]={i<26?keys[charset][i]:char(0),0};
    const char *name=i==26?"Aa":i==27?"123":i==28?"#+":i==29?"<-":key[0]==' '?"_ _":key;
    if (button(x,keyY(i),keyWidth(i),44,name,i>=26?0xBEFE:UI_WHITE)) {
      if (i==26) charset=charset==1?0:1;
      else if (i==27) charset=2;
      else if (i==28) charset=3;
      else if (i==29) eraseKey(x,300);
      else if (*key && n<(ssid?32:64)) { text[n]=*key;text[n+1]=0;blink=millis()+650; }
      return;
    }
  }
  if (back(true)) { draft={};page=Root;return; }
  if (more(ssid?">":n?label(Check):label(Open))) {
    if (ssid) {
      if (!n || net.book.find(text)>=0) { notice(networks::Invalid,Root); return; }
      keyPage(KeyInput);
    } else if (!n) page=Public;
    else notice(net.edit(selected,draft,true),Root);
  }
}

static void showList(bool scan) {
  int count=scan?net.found:net.book.count;
  if (offset>=count) offset=0;
  char b[90];
  snprintf(b,sizeof(b),"%s %d/%d",label(scan?Nearby:Stored),count?offset/4+1:0,(count+3)/4);
  title(b);
  for (int i=0;i<4 && offset+i<count;i++) {
    int idx=offset+i;
    if (scan) {
      const auto &ap=net.nearby[idx];
      snprintf(b,sizeof(b),"%s  %d %s",ap.name,ap.signal,ap.open?label(Open):"");
    } else {
      const auto &p=net.book.items[idx];
      snprintf(b,sizeof(b),"%d  %s%s",idx+1,p.name,(p.flags&networks::Auto)?"":"  -");
    }
    if (row(i,b)) {
      if (!scan) { beginEdit(idx);return; }
      const auto &ap=net.nearby[idx];
      int old=net.book.find(ap.name);
      if (old>=0) {beginEdit(old);return;}
      if (net.book.count==networks::capacity) { notice(networks::Full,List);return; }
      selected=net.book.count;
      version=net.revision;
      draft={};strcpy(draft.name,ap.name);draft.flags=networks::Auto;
      keyPage(ap.open?Public:KeyInput);
      return;
    }
  }
  if (row(4,label(Add),0xBEFE)) {
    if (net.book.count==networks::capacity) { notice(networks::Full,List);return; }
    selected=net.book.count;
    version=net.revision;
    draft={};draft.flags=networks::Auto|networks::Hidden;
    keyPage(NameInput);return;
  }
  if (back(count>4)) reset();
  else if (count>4 && more(label(More))) offset=offset+4<count?offset+4:0;
}

static void detail() {
  networks::Book b=net.book;
  auto &p=b.items[selected];
  if (drawing) {
    uiTextFit(UIF_TINY,CX,52,p.name,UI_INK,1,265);
    if (net.history[selected].auth>=2) uiTextFit(UIF_TINY,CX,77,label(PasswordError),UI_BAR_BAD,1,265);
  }
  if (page==Delete) {
    if (row(2,label(Remove),UI_BAR_WARN)) { b.erase(selected);save(b,List);return; }
    if (back()) page=Edit;
    return;
  }
  if (page==Advanced) {
    char buf[64];snprintf(buf,sizeof(buf),"%s   %d / %d",label(Order),selected+1,b.count);
    if (drawing) uiTextFit(UIF_SMALL,CX,121,buf,UI_INK,1,280);
    bool up=button(85,142,141,49,"-"),down=button(240,142,141,49,"+");
    if (up || down) {
      int pos=selected+(up?-1:1);
      if (b.move(selected,pos)) { save(b,Advanced);if(page==Advanced)selected=pos; }
      return;
    }
    if (toggle(2,label(Hide),p.flags&networks::Hidden)) { p.flags^=networks::Hidden;save(b,Advanced); }
    if (toggle(3,label(Meter),p.flags&networks::Metered)) { p.flags^=networks::Metered;save(b,Advanced); }
    if (back()) page=Edit;
    return;
  }
  if (row(0,label(Check))) { notice(net.queue(networks::Test,selected),Edit);return; }
  if (toggle(1,T(S_BS_AUTO),p.flags&networks::Auto)) {p.flags^=networks::Auto;save(b,Edit);}
  if (row(2,label(Password))) {draft={};strcpy(draft.name,p.name);draft.flags=p.flags;keyPage(KeyInput);}
  if (row(3,label(Order))) page=Advanced;
  if (row(4,T(S_DELETE))) page=Delete;
  if (back()) {page=List;offset=selected/4*4;}
}

static void options() {
  title(label(Options));
  networks::Book b=net.book;
  if (toggle(0,"Wi-Fi",!b.off)) { b.off=!b.off;save(b,Setup);return; }
  if (toggle(1,label(Share),wifiWeatherEnabled())) {
    if (wifiWeatherEnabled()) wifiWeatherSharing(false);
    else page=Consent;
    return;
  }
  char buf[80];
  const char *rates[]={T(S_BS_AUTO),"30 min","60 min","120 min",T(S_OFF_LBL)};
  snprintf(buf,sizeof(buf),"%s   %s",label(Interval),rates[b.rate]);
  if (row(2,buf)) {b.rate=(b.rate+1)%5;save(b,Setup);return;}
  if (row(3,label(SyncNow))) {
    if (!net.busy() && !clockSyncBusy()) {wifiSyncNow();page=Status;}
    else notice(networks::Busy,Setup);
    return;
  }
  if (row(4,label(Info))) page=Status;
  if (back()) reset();
}
static void status() {
  title(label(Info));
  if (drawing) {
    char buf[90];
    int i=net.book.find(net.lastName);
    auto line=[](int pos,const char *s) {uiTextFit(UIF_SMALL,CX,112+pos*42,s,UI_INK,1,300);};
    line(0,net.lastName[0]?net.lastName:"-");
    uint32_t last=i<0?0:net.history[i].last;
    snprintf(buf,sizeof(buf),"%s %02u:%02u  %d dBm",label(Last),unsigned(last/3600%24),unsigned(last/60%60),net.rssi);
    line(1,last?buf:"-");
    int state=net.book.off?int(Off):net.busy() || clockSyncBusy()?int(Connecting):int(net.result);
    uint16_t color=state==Connected?0x162A:state==Connecting?0x249F:state==PasswordError?UI_BAR_BAD:state==NoNetwork?UI_BAR_WARN:UI_TRACK_TEXT;
    gfx->fillCircle(98,190,8,color);
    uiTextFit(UIF_SMALL,CX,196,label(state),UI_INK,1,238);
    snprintf(buf,sizeof(buf),"%s  %02u:%02u",label(LastSync),unsigned(net.lastSync/3600%24),unsigned(net.lastSync/60%60));
    line(3,net.lastSync?buf:"-");
    int32_t ms=(int32_t)(net.next-millis());
    snprintf(buf,sizeof(buf),"%s  %d min",label(Next),ms>0?int((ms+59999)/60000):0);
    line(4,net.next?buf:"-");
    if (!net.busy() && !clockSyncBusy() && !net.book.off)
      uiTextFit(UIF_TINY,CX,324,label(Standby),UI_TRACK_TEXT,1,260);
  }
  if (back()) page=Setup;
}
static void screen(bool paint,int x=0,int y=0) {
  drawing=paint;px=x;py=y;
  if (page==Portal && !net.portal) { reset(); return; }
  if ((page==Setup || page==Edit || page==Delete || page==Advanced || page==NameInput || page==KeyInput || page==Public) && version!=net.revision) {
    notice(networks::Stale,Root);
    return;
  }
  switch (page) {
    case Root: {
      title("Wi-Fi");
      char b[60];
      snprintf(b,sizeof(b),"%s %d/10",label(Stored),net.book.count);
      if (row(0,label(Phone),0xBEFE)) {
        if (wifiPortalOpen()) page=Portal;
        else notice(net.book.off?networks::Disabled:networks::Busy,Root);
        return;
      }
      if (row(1,b)) { offset=0;page=List; }
      if (row(2,label(Nearby))) {offset=0;notice(net.queue(networks::Scan),ScanList);}
      if (row(3,label(Options))) {version=net.revision;page=Setup;}
      break;
    }
    case List: case ScanList: showList(page==ScanList);break;
    case Edit:case Delete:case Advanced:detail();break;
    case NameInput:case KeyInput:keyboard();break;
    case Setup:options();break;
    case Status:status();break;
    case Consent:
      title(label(Share));
      if (paint) {
        uiTextFit(UIF_SMALL,CX,135,label(Permission),UI_INK,1,310);
        uiTextFit(UIF_SMALL,CX,185,"GPS > Open-Meteo",UI_INK,1,310);
        uiTextFit(UIF_SMALL,CX,230,label(Address),UI_INK,1,310);
        uiTextFit(UIF_SMALL,CX,275,"ipwho.is > Open-Meteo",UI_INK,1,310);
      }
      if (more(T(S_YES))) {wifiWeatherSharing(true);wifiWeatherRefresh();page=Setup;}
      if (back(true)) page=Setup;
      break;
    case Public:
      title(label(Open));
      if (paint) uiTextFit(UIF_TINY,CX,182,draft.name,UI_INK,1,334);
      if (row(3,label(Ask))) notice(net.edit(selected,draft,true),Root);
      if (back()) reset();
      break;
    case Wait:
      if (paint) {
        title("Wi-Fi");
        uiTextFit(UIF_MID,CX,217,label(net.result),UI_INK,1,340);
        if (net.result==networks::Invalid) uiTextFit(UIF_SMALL,CX,265,"SSID 1-32 / WPA 8-63",UI_INK,1,300);
      }
      if (!net.job && parent==ScanList && net.result==networks::Success) {page=ScanList;return;}
      if (back()) page=parent==ScanList || version!=net.revision?Root:parent;
      break;
    case Portal:
      title(net.apName);
      if (paint) {
        int size=net.qrSize,scale=254/(size+8);
        int origin=CX-size*scale/2;
        gfx->fillRect(CX-128,67,256,256,UI_WHITE);
        for (int j=0;j<size;j++) for (int i=0;i<size;i++)
          if (net.modules[j][i]) gfx->fillRect(origin+i*scale,origin-38+j*scale,scale,scale,RGB565_BLACK);
        char time[64];
        int left=max(0,int((int32_t)(net.portalUntil-millis())/1000));
        snprintf(time,sizeof(time),"192.168.4.1   %d:%02d",left/60,left%60);
        uiTextFit(UIF_SMALL,CX,348,time,UI_INK,1,296);
      }
      if (back()) reset();
      break;
  }
}
}
