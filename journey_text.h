#pragma once
#include "journey.h"
#include "i18n.h"

namespace journey {
enum Label { DayTrip, LongTrip, Atlas, Return, CancelReturn, Stamp, Postcards, Win, Tomorrow, Visited, Names, Themes = Names + Terrains };
inline const char *word(int id) {
  static const char *const labels[][LANG_COUNT] = {
    {"Excursión","Short trip","Excursion","Ausflug","Gita","Passeio","短途旅行","단기 여행","短期旅行"},
    {"Viaje largo","Long trip","Long voyage","Rundreise","Viaggio","Viagem longa","长途旅行","장기 여행","長期旅行"},
    {"Atlas","Travel atlas","Atlas","Reiseatlas","Atlante","Atlas","旅行图鉴","여행 도감","旅の図鑑"},
    {"Volver","Go home","Rentrer","Heimkehr","Rientra","Voltar","回家","귀가 예약","帰宅予約"},
    {"Seguir","Stay","Rester","Bleiben","Resta","Ficar","继续旅行","귀가 취소","帰宅取消"},
    {"Sello","Stamp","Tampon","Stempel","Timbro","Selo","印章","스탬프","スタンプ"},
    {"Postales","Postcards","Cartes","Postkarten","Cartoline","Postais","明信片","엽서","絵はがき"},
    {"Gana en la hierba","Win a wild battle","Victoire sauvage","Wildkampf gewinnen","Vinci in natura","Vença na grama","野外战斗胜利","야생 배틀 승리","野生戦で勝利"},
    {"Destino","Next stop","Étape","Weiter","Tappa","Destino","下一站","다음 여행지","次の目的地"},
    {"Visitas","Visited","Visites","Besucht","Visite","Visitas","到访","방문","訪問"},
    {"Bahía","Bay","Baie","Bucht","Baia","Baía","海湾","해안","湾"},
    {"Bosque","Woods","Bois","Wald","Bosco","Bosque","树林","숲","森"},
    {"Cima","Peak","Pic","Gipfel","Cima","Pico","山峰","봉우리","山頂"},
    {"Dunas","Dunes","Dunes","Dünen","Dune","Dunas","沙丘","모래언덕","砂丘"},
    {"Canal","Canal","Canal","Kanal","Canale","Canal","运河","운하","運河"},
    {"Huerto","Orchard","Verger","Obstgarten","Frutteto","Pomar","果园","과수원","果樹園"},
    {"Cráter","Crater","Cratère","Krater","Cratere","Cratera","火山口","분화구","火口"},
    {"Tundra","Tundra","Toundra","Tundra","Tundra","Tundra","雪原","설원","雪原"},
    {"Cala","Cove","Crique","Lagune","Cala","Enseada","海角","포구","入り江"},
    {"Ruinas","Ruins","Ruines","Ruinen","Rovine","Ruínas","遗迹","유적","遺跡"},
    {"Pantano","Marsh","Marais","Moor","Palude","Brejo","湿地","습지","湿地"},
    {"Sierra","Ridge","Crête","Kamm","Cresta","Serra","山脊","산등성이","尾根"},
    {"Faro","Beacon","Phare","Leuchtturm","Faro","Farol","灯塔","등대","灯台"},
    {"Luna","Moon","Lune","Mond","Luna","Lua","月","달빛","月"},
    {"Molino","Windmill","Moulin","Mühle","Mulino","Moinho","风车","풍차","風車"},
    {"Arco","Arch","Arche","Bogen","Arco","Arco","拱门","아치","アーチ"},
    {"Campana","Bell","Cloche","Glocke","Campana","Sino","钟","종","鐘"},
    {"Cristal","Crystal","Cristal","Kristall","Cristallo","Cristal","水晶","수정","水晶"},
    {"Sol","Sun","Soleil","Sonne","Sole","Sol","太阳","태양","太陽"},
    {"Vela","Sail","Voile","Segel","Vela","Vela","风帆","돛","帆"},
    {"Corona","Crown","Couronne","Krone","Corona","Coroa","王冠","왕관","王冠"},
    {"Estrella","Star","Étoile","Stern","Stella","Estrela","星","별","星"},
    {"Pino","Pine","Pin","Kiefer","Pino","Pinheiro","松","솔바람","松"},
    {"Reloj","Clock","Horloge","Uhr","Orologio","Relógio","时钟","시계","時計"},
    {"Casa","Lodge","Chalet","Hütte","Baita","Cabana","木屋","오두막","山小屋"},
    {"Flor","Bloom","Fleur","Blüte","Fiore","Flor","花","꽃","花"},
    {"Puerta","Gate","Porte","Tor","Porta","Portal","大门","성문","門"},
    {"Torre","Spire","Flèche","Turm","Torre","Torre","尖塔","첨탑","塔"},
    {"Fuente","Fountain","Fontaine","Brunnen","Fontana","Fonte","喷泉","분수","噴水"},
    {"Globo","Balloon","Ballon","Ballon","Pallone","Balão","气球","풍선","気球"}
  };
  static_assert(sizeof(labels) / sizeof(labels[0]) == Themes + 18);
  return labels[id][gLang];
}
inline void name(char *out, size_t len, int id) {
  const char *a = word(Themes + motif(id)), *b = word(Names + terrain(id));
  const bool flip = gLang == LANG_ES || gLang == LANG_FR || gLang == LANG_IT || gLang == LANG_PT;
  snprintf(out, len, "%s%s%s", flip ? b : a, gLang == LANG_JA || gLang == LANG_ZH ? "" : " ", flip ? a : b);
}
}
