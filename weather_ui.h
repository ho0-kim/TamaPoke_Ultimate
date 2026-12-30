#pragma once

// The scene may borrow snow for the winter effect. Forecasts and the badge
// always use the reported local condition, including when the effect is on.
enum WxText {
  WT_NOW, WT_HOUR, WT_WEEK, WT_FEELS, WT_HUMID, WT_CHANCE, WT_WIND,
  WT_UPDATED, WT_REFRESH, WT_WAIT, WT_NO_DATA, WT_SETUP, WT_RECENT, WT_BROWSER,
  WT_SUN, WT_CLOUD, WT_FOG, WT_RAIN, WT_SNOW, WT_STORM, WT_LAST, WT_COUNT
};
static const char *wxText(int key) {
  static const char *const text[LANG_COUNT][WT_COUNT] = {
    {"Ahora","Por horas","7 días","Sensación","Humedad","Precip.","Viento","Actualizado","Actualizar","Buscando...","Sin datos","Activa el clima en el instalador","GPS previo","Navegador","Despejado","Nublado","Niebla","Lluvia","Nieve","Tormenta","Anterior"},
    {"Now","Hourly","7 days","Feels like","Humidity","Precip.","Wind","Updated","Refresh","Updating...","No data","Enable weather in the installer","Last GPS","Browser","Clear","Cloudy","Fog","Rain","Snow","Storm","Last data"},
    {"Maintenant","Par heure","7 jours","Ressenti","Humidité","Précip.","Vent","Mis à jour","Actualiser","Recherche...","Indisponible","Activer la météo sur le site","GPS récent","Navigateur","Clair","Nuageux","Brouillard","Pluie","Neige","Orage","Ancien"},
    {"Jetzt","Stündlich","7 Tage","Gefühlt","Feuchte","Niederschlag","Wind","Stand","Aktualisieren","Suche...","Keine Daten","Wetter im Installer aktivieren","Letztes GPS","Browser","Klar","Bewölkt","Nebel","Regen","Schnee","Gewitter","Veraltet"},
    {"Ora","Oraria","7 giorni","Percepita","Umidità","Precip.","Vento","Aggiornato","Aggiorna","Ricerca...","Nessun dato","Attiva il meteo sul sito","GPS recente","Browser","Sereno","Nuvoloso","Nebbia","Pioggia","Neve","Temporale","Precedente"},
    {"Agora","Por hora","7 dias","Sensação","Umidade","Precip.","Vento","Atualizado","Atualizar","Buscando...","Sem dados","Ative o clima no instalador","GPS recente","Navegador","Limpo","Nublado","Névoa","Chuva","Neve","Tempestade","Anterior"},
    {"现在","逐小时","7天","体感","湿度","降水概率","风速","更新","刷新","更新中...","暂无数据","请在安装页面启用天气","上次GPS","浏览器","晴","多云","雾","雨","雪","雷暴","旧数据"},
    {"현재","시간별","7일","체감온도","습도","강수확률","풍속","갱신","새로고침","갱신 중...","정보 없음","설치 페이지에서 날씨를 켜세요","최근 GPS","브라우저","맑음","흐림","안개","비","눈","뇌우","이전 자료"},
    {"現在", "時間別", "週間", "体感温度", "湿度", "降水確率", "風速", "更新", "今すぐ更新", "更新中…", "情報なし", "インストーラーで天気を有効に", "最近のGPS", "ブラウザ", "晴れ", "曇り", "霧", "雨", "雪", "雷雨", "前回の情報"}
  };
  return text[gLang][key];
}

static void wxTemp(char *out, size_t n, int temp, bool unit) {
  if (temp == WX_UNKNOWN) snprintf(out, n, "--");
  else snprintf(out, n, "%d%s", tempInUnit(temp, gTempF), !unit ? "" : gTempF ? "F" : "C");
}

static void drawWeatherButton() {
  const auto &w = weatherLast();
  bool live = weatherFresh(millis()) && w.kind;
  int x = WX_BUTTON_X, y = WX_BUTTON_Y;
  gfx->fillRoundRect(x-44, y-22, 88, 44, 19, UI_WHITE);
  gfx->drawRoundRect(x-44, y-22, 88, 44, 19, UI_INK);
  standbyWxIcon(live ? w.kind : (uint8_t)WX_CLOUDY, x-22, y, C565(0x45,0x74,0x94));
  char t[12];
  wxTemp(t, sizeof(t), live ? w.tempC : WX_UNKNOWN, true);
  uiTextFit(UIF_SMALL, x+18, y+7, t, UI_INK, 1, 47);
}

static void weatherMove(int dir) {
  if (weatherFresh(millis())) weatherPage = 1 + (weatherPage - 1 + (dir > 0 ? 3 : 1)) % 4;
}
static void weatherTap(int x, int y) {
  if (exitHit(x,y)) { weatherPage = 0; return; }
  if (y >= 348 && y < 400 && abs(x-CX) <= 139) {
    if (wifiNetwork()[0] && wifiWeatherEnabled()) wifiWeatherRefresh();
    return;
  }
  if (y >= 400 && abs(x-CX) <= 96 && weatherFresh(millis())) {
    int index = (x-CX+96)/48;
    weatherPage = 1 + (index > 3 ? 3 : index);
  } else if (y > 65 && y < 348) weatherMove(x < CX ? 1 : -1);
}

static void wxMetric(int i, const char *value) {
  int x = CX + (i%2 ? 77 : -77), y = 203 + i/2*61;
  gfx->fillRoundRect(x-73, y, 146, 55, 13, UI_WHITE);
  uiTextFit(UIF_TINY, x, y+18, wxText(WT_FEELS+i), C565(0x38,0x63,0x82), 1, 136);
  uiTextFit(UIF_SMALL, x, y+44, value, UI_INK, 1, 136);
}

// Leave room for rain and lightning inside the 29-pixel daily rows.
static void wxForecastIcon(uint8_t kind, int x, int y) {
  uint16_t yellow = C565(0xff,0xd9,0x4a);
  if (kind == WX_CLEAR) {
    gfx->fillCircle(x,y,6,yellow);
    for (int i = 0; i < 8; i++) {
      float dx = cosf(i*0.785398f), dy = sinf(i*0.785398f);
      gfx->drawLine(x+roundf(8*dx),y+roundf(8*dy),x+roundf(11*dx),y+roundf(11*dy),yellow);
    }
  } else if (kind == WX_FOG) {
    for (int i = -1; i <= 1; i++) gfx->fillRect(x-10+abs(i)*2,y+i*5,19,2,UI_WHITE);
  } else {
    int cy = kind == WX_CLOUDY ? y : y-4;
    gfx->fillCircle(x-6,cy+1,5,UI_WHITE);
    gfx->fillCircle(x+1,cy-2,6,UI_WHITE);
    gfx->fillCircle(x+7,cy+2,4,UI_WHITE);
    gfx->fillRect(x-6,cy+1,14,6,UI_WHITE);
    if (kind == WX_STORM) {
      gfx->fillTriangle(x,y+3,x+4,y+3,x-4,y+12,yellow);
    } else for (int i = x-6; i <= x+6; i += 6) {
      if (kind == WX_RAIN) gfx->drawLine(i,y+5,i-2,y+10,C565(0x94,0xd9,0xff));
      if (kind == WX_SNOW) gfx->fillCircle(i,y+8,2,UI_WHITE);
    }
  }
}

static void renderWeather() {
  const WeatherNow &w = weatherLast();
  const bool live = weatherFresh(millis()) && w.kind;
  if (!live) weatherPage = 1;
  bool daily = weatherPage == 4;
  int offset = weatherPage == 3 ? 6 : 0;
  uint16_t sky = C565(0x16,0x40,0x60), blue = C565(0x32,0x70,0xa2);
  gfx->fillScreen(sky);
  drawExitBtn();
  char title[56], buf[48];
  const char *tab = wxText(daily ? WT_WEEK : weatherPage == 1 ? WT_NOW : WT_HOUR);
  if (weatherPage == 2 || weatherPage == 3) snprintf(title,sizeof(title),"%s  %d/2",tab,weatherPage-1);
  else if (daily) snprintf(title,sizeof(title),"%s  /  %s",tab,gTempF ? "F" : "C");
  else snprintf(title,sizeof(title),"%s",tab);
  uiTextFit(UIF_SMALL,CX,67,title,UI_WHITE,1,244);
  const char *src = w.place.source == WX_GPS ? "GPS" : w.place.source == WX_RECENT ? wxText(WT_RECENT) :
                    w.place.source == WX_IP ? "IP" : w.place.source == WX_BROWSER ? wxText(WT_BROWSER) : "";
  const char *city = weatherCity(w.place, gLang == LANG_JA ? CityLanguage::Japanese :
                                 gLang == LANG_KO ? CityLanguage::Korean : CityLanguage::Latin);
  if (w.place.source) {
    if (*city) snprintf(buf,sizeof(buf),"~ %s  /  %s",city,src);
    else snprintf(buf,sizeof(buf),"%.2f, %.2f  /  %s",w.place.lat/100.0,w.place.lon/100.0,src);
    uiTextFit(UIF_TINY,CX,92,buf,C565(0xb5,0xe4,0xff),1,310);
  }
  bool setupNeeded = !wifiNetwork()[0] || !wifiWeatherEnabled();
  bool busy = wifiWeatherUpdating();
  if (!live) {
    if (w.kind && w.updated[0]) {
      wxTemp(buf,sizeof(buf),w.tempC,true);
      uiTextFit(UIF_MID,CX,152,buf,UI_WHITE,1,220);
    } else standbyWxIcon(WX_CLOUDY,CX,144,UI_WHITE);
    uiTextFit(UIF_MID,CX,205,wxText(busy && !setupNeeded ? WT_WAIT : w.kind && w.updated[0] ? WT_LAST : WT_NO_DATA),UI_WHITE,1,330);
    if (setupNeeded) {
      uiTextFit(UIF_SMALL,CX,249,wxText(WT_SETUP),UI_WHITE,1,360);
      uiTextFit(UIF_SMALL,CX,288,"Web  /  4. Wi-Fi",UI_WHITE,1,300);
    }
  } else if (weatherPage == 1) {
    wxTemp(buf,sizeof(buf),w.tempC,true);
    int tw = uiTextWidth(UIF_HUGE,buf);
    standbyWxIcon(w.kind,CX-tw/2-13,132,UI_WHITE);
    uiText(UIF_HUGE,CX+23,153,buf,UI_WHITE,1);
    uiTextFit(UIF_SMALL,CX,187,wxText(WT_SUN+w.kind-WX_CLEAR),UI_WHITE,1,290);
    wxTemp(buf,sizeof(buf),w.feels,true);
    wxMetric(0,buf);
    snprintf(buf,sizeof(buf),"%d%%",w.humidity);
    wxMetric(1,w.humidity < 0 ? "--" : buf);
    int chance = w.hours ? w.hourly[0].chance : -1;
    snprintf(buf,sizeof(buf),"%d%%",chance);
    wxMetric(2,chance < 0 ? "--" : buf);
    snprintf(buf,sizeof(buf),"%d.%d m/s",w.wind10/10,w.wind10%10);
    wxMetric(3,w.wind10 < 0 ? "--" : buf);
  } else {
    int count = daily ? w.days : w.hours - offset;
    if (!daily && count > 6) count = 6;
    if (count <= 0) uiTextFit(UIF_MID,CX,222,wxText(WT_NO_DATA),UI_WHITE,1,280);
    for (int i = 0; i < count; ++i) {
      const WxPeriod &row = daily ? w.daily[i] : w.hourly[i+offset];
      int y = (daily ? 115 : 119) + i*(daily ? 32 : 38);
      gfx->fillRoundRect(74,y-14,318,daily ? 29 : 35,10,i%2 ? blue : C565(0x20,0x56,0x7d));
      // Forecast dates arrive as MM/DD. Keep the cached response independent of settings.
      if (daily && gDateOrder == DATE_DMY && row.label[2] == '/') {
        snprintf(buf, sizeof(buf), "%.2s/%.2s", row.label+3, row.label);
        uiText(UIF_TINY,90,y+7,buf,UI_WHITE,0);
      } else uiText(UIF_TINY,90,y+7,row.label,UI_WHITE,0);
      if (row.kind) wxForecastIcon(row.kind,167,y+1);
      char high[12], low[12];
      wxTemp(high,sizeof(high),row.temp,!daily);
      wxTemp(low,sizeof(low),row.low,false);
      if (daily) snprintf(buf,sizeof(buf),"%s / %s",low,high);
      else snprintf(buf,sizeof(buf),"%s",high);
      uiTextFit(UIF_SMALL,250,y+8,buf,UI_WHITE,1,108);
      snprintf(buf,sizeof(buf),"%d%%",row.chance);
      uiTextFit(UIF_TINY,375,y+7,row.chance < 0 ? "--" : buf,C565(0xc5,0xf1,0xff),2,62);
    }
  }
  if (w.updated[0]) {
    snprintf(buf,sizeof(buf),"%s %s",wxText(live ? WT_UPDATED : WT_LAST),w.updated);
    uiTextFit(UIF_TINY,CX,341,buf,UI_WHITE,1,274);
  }
  if (!setupNeeded || live) {
    pressPaint.paint(CX-94,351,188,39,17,UI_WHITE,!busy && pressPaint.inside(CX-139,348,278,51));
    uiTextFit(UIF_SMALL,CX,376,wxText(busy ? WT_WAIT : WT_REFRESH),sky,1,170);
  }
  if (live) for (int i=0; i<4; ++i)
    gfx->fillCircle(CX-72+i*48,408,weatherPage==i+1 ? 6 : 4,weatherPage==i+1 ? UI_WHITE : blue);
  uiTextFit(UIF_TINY,CX,435,"Open-Meteo / GeoNames",C565(0xb5,0xe4,0xff),1,198);
  drawTouchPreview();
  gfx->flush();
}
