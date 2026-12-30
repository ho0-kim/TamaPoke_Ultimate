#pragma once

namespace journey {
// Nine rows of nine pixels per landmark. The same silhouette marks its postcard.
static constexpr uint16_t seals[][9] = {
  {16,56,124,68,56,40,124,68,254}, {28,56,112,112,112,113,123,62,28},
  {48,50,182,220,16,118,181,81,124}, {124,254,455,387,387,387,387,387,455},
  {16,56,124,108,108,238,511,0,56}, {16,56,84,186,381,186,84,56,16},
  {16,146,56,124,381,124,56,146,16}, {16,24,56,92,220,478,16,511,254},
  {16,273,313,381,495,254,254,0,254}, {16,56,56,511,254,124,238,198,130},
  {16,56,124,56,254,124,511,16,56}, {124,146,273,273,285,257,257,130,124},
  {16,56,124,254,511,238,170,238,238}, {56,56,455,455,455,56,56,80,48},
  {146,254,254,238,198,198,198,198,495}, {16,16,56,124,254,108,108,108,254},
  {16,186,341,84,16,511,254,56,124}, {124,254,495,495,495,238,84,40,56}
};
static_assert(sizeof(seals) / sizeof(seals[0]) == 18);
static void seal(int id, int cx, int cy, int scale, uint16_t color) {
  for (int row = 0; row < 9; ++row) {
    const auto bits = seals[motif(id)][row];
    for (int col = 0; col < 9; ++col)
      if (bits & (256 >> col)) gfx->fillRect(cx - 9*scale/2 + col*scale, cy - 9*scale/2 + row*scale, scale, scale, color);
  }
}
static void sight(int id, int tick, bool night, uint16_t paint) {
  const int x = 310 + motif(id)%3*11, y = 209 + id%7;
  const uint16_t ink = 0x216a, cream = night ? 0xbd79 : 0xffbc;
  auto roof = [&](int cx, int top, int half) {
    gfx->fillTriangle(cx-half,top+22,cx,top,cx+half,top+22,ink);
    gfx->fillTriangle(cx-half+6,top+19,cx,top+4,cx+half-6,top+19,paint);
  };
  if (water(terrain(id))) {
    // Harbour light and a sailboat crossing the inlet.
    gfx->fillRect(x-13,y-46,26,48,ink);
    gfx->fillRect(x-10,y-44,20,43,cream);
    gfx->fillRect(x-10,y-29,20,11,0xe286);
    gfx->fillRect(x-7,y-43,14,10,(tick/5)%2 ? 0xff60 : paint);
    roof(x,y-68,20);
    const int boat = 136+(tick+id*51)%211;
    gfx->fillTriangle(boat,226,boat,203,boat+16,226,cream);
    gfx->fillRect(boat-7,228,29,4,ink);
    gfx->fillRect(boat-3,232,21,4,paint);
  } else if (terrain(id)==Ruins || terrain(id)==Dunes || terrain(id)==Crater) {
    for (int i=-1;i<=1;i+=2) {
      gfx->fillRect(x+i*22-7,y-56,14,58,ink);
      gfx->fillRect(x+i*22-4,y-56,6,54,cream);
    }
    gfx->fillRect(x-36,y-60,72,9,ink);
    gfx->fillRect(x-36,y-61,72,5,paint);
    gfx->fillRect(x-9,y-49,18,18,cream);
    seal(id,x,y-40,1,ink);
  } else {
    gfx->fillRect(x-26,y-39,52,40,ink);
    gfx->fillRect(x-23,y-37,46,34,cream);
    gfx->fillRect(x-6,y-22,12,22,ink);
    for (int dx : {-18,10}) gfx->fillRect(x+dx,y-26,8,10,night ? 0xff40 : 0x555c);
    roof(x,y-61,34);
    gfx->fillRect(x+18,y-73,3,25,ink);
    gfx->fillTriangle(x+21,y-73,x+36,y-66,x+21,y-60,paint);
  }
  int travel = (tick*3+id*37)%610;
  if (travel>466) return;
  if (night) {
    gfx->drawLine(travel-28,99,travel,120,0xb61e);
    gfx->fillCircle(travel,120,3,0xffbd);
  } else {
    for (int i=0;i<3;++i) {
      const int bx=travel-15*i, by=113+(i%2)*7, dy=(tick+i)%3 * 3 - 4;
      gfx->drawLine(bx-6,by+dy,bx,by,ink);
      gfx->drawLine(bx,by,bx+6,by+dy,ink);
    }
  }
}
static void landscape(int id, uint32_t local, uint32_t now, bool stamped) {
  struct Palette { uint16_t sky, distant, middle, near, accent; };
  static const Palette dayColors[Terrains] = {
    {0x8eff,0x553b,0x1557,0xf6b0,0xfb68}, {0xa717,0x6690,0x238e,0x8d48,0xff4c},
    {0xb71e,0x8336,0x4a50,0xad52,0xdedf}, {0xfeb5,0xec89,0xb2cc,0xf56a,0xff72},
    {0xb6de,0x7c13,0x23f3,0xbcce,0xfc06}, {0xff38,0xc534,0x54a9,0xc647,0xe9c7},
    {0xfd4d,0x9949,0x496b,0x726c,0xfd60}, {0xbdff,0x7d7d,0x4b58,0xdf9f,0xffbe},
    {0x96ff,0x6ad8,0x355d,0xf5ba,0xfaaa}, {0xf617,0x9bb2,0x61ef,0xb453,0xfecd},
    {0xbd19,0x6c75,0x242f,0x7568,0xfed0}, {0x967f,0x6db9,0x3b70,0x7d2c,0xff70}
  };
  const int t = terrain(id);
  Palette p = dayColors[t];
  const int h = local / 3600 % 24;
  const bool night = h < 6 || h >= 19;
  const Sky sky = journey::sky(id, local);
  if (night) p = {0x110b,0x32b3,0x19ed,0x2ad1,p.accent};
  else if (sky == Rain) p.sky = 0x9dfa;
  else if (h >= 17 || h < 8) p.sky = 0xfd56;
  const int tick = now / 200;
  if (!night && (t == Grove || t == Orchard || t == Ridge)) {
    time_t instant = local;
    struct tm stamp = {};
    gmtime_r(&instant,&stamp);
    if (stamp.tm_mon >= 8 && stamp.tm_mon <= 10) { p.near = 0xfca7; p.accent = 0xaa25; }
    if (stamp.tm_mon == 11 || stamp.tm_mon < 2) p.near = 0xdf3e;
  }
  const uint16_t light = night ? 0x6b9a : 0xfffa;
  gfx->fillRect(0, 0, 466, 312, p.sky);
  gfx->fillCircle(323, 121, 24, night ? 0xffdd : 0xff6b);
  if (night) gfx->fillCircle(334, 113, 21, p.sky);
  for (int i = 0; i < 6; ++i) {
    int x = (i*137 + id*29 + tick) % 560 - 80, y = 86 + (i*17+id)%50;
    gfx->fillRect(x, y, 68, 8, light);
    gfx->fillRect(x+16, y-8, 32, 8, light);
  }
  for (int i = -1; i < 9; ++i) {
    int x = i*70, y = 118 + (id*23 + (i+1)*43)%68;
    gfx->fillTriangle(x-84,218,x,y,x+100,218,p.distant);
    gfx->fillTriangle(x,218,x,y,x+100,218,p.middle);
    if (t == Summit || t == Tundra || t == Ridge)
      gfx->fillTriangle(x-17,y+(218-y)/5,x,y,x+20,y+(218-y)/5,light);
    if (t == Crater) gfx->fillTriangle(x-12,y+15,x,y,x+20,y+42,p.accent);
  }
  gfx->fillRect(0,196,466,116,p.middle);
  for (int i = 0; i < 16; ++i) {
    int x = i*32, y = 160 + (id*11+i*23)%39;
    if (t == Grove || t == Orchard || t == Marsh) {
      gfx->fillRect(x-4,y,8,56,0x38c8);
      gfx->fillCircle(x,y,20,p.middle);
      gfx->fillCircle(x-4,y-6,15,p.near);
      gfx->fillRect(x-6,y-6,6,6,p.accent);
    } else if (t == Canal || t == Ruins) {
      gfx->fillRect(x,y,24,214-y,p.near);
      gfx->fillRect(x-3,y-5,30,7,p.accent);
      gfx->fillRect(x+7,y+6,9,13,p.middle);
    } else if (t == Dunes && i%3 == 0) {
      gfx->fillRect(x,y,8,56,p.middle);
      gfx->fillRect(x-10,y+18,24,6,p.middle);
      gfx->fillRect(x-12,y+7,6,14,p.middle);
    }
  }
  for (int i = 0; i < 28; ++i) {
    int x = (i*83 + (water(t) ? tick*3 : 0))%466, y = 216 + (i*13+id)%39;
    gfx->fillRect(x,y,8+i%5*4,3,water(t) ? light : p.distant);
  }
  for (int x = 0; x < 466; x += 12) {
    int y = 252 + ((x/12 + id)%8 - 4)*2;
    gfx->fillRect(x,y,12,312-y,p.near);
    gfx->fillRect(x,y,12,4,light);
    gfx->fillRect(x,y+16+(x%23),7,4,p.accent);
  }
  sight(id,tick,night,p.accent);
  if (sky != Clear) for (int i = 0; i < 32; ++i) {
    int x = (i*113+id*11)%466;
    int y = 65 + (i*41+(sky == Stars ? 0 : tick*(sky == Rain ? 13 : 4)))%210;
    if (sky == Stars && (y > 170 || (i+tick)%7 == 0)) continue;
    gfx->fillRect(x,y,sky == Rain ? 2 : 4,sky == Rain ? 12 : 4,sky == Blossom ? 0xfcd7 : UI_WHITE);
  }
  gfx->fillRect(91,208,14,60,0x58e6);
  gfx->fillRect(94,208,5,58,0xc3eb);
  gfx->fillCircle(98,199,41,0x19cc);
  gfx->fillCircle(98,196,38,stamped ? 0x168e : 0xff0b);
  gfx->fillCircle(98,196,32,0xffdc);
  seal(id,98,196,5,stamped ? 0x046e : 0x9a08);
  if (stamped) {
    gfx->fillCircle(126,221,13,0x046e);
    gfx->drawLine(119,221,124,226,UI_WHITE);
    gfx->drawLine(124,226,133,216,UI_WHITE);
  }
}
}
