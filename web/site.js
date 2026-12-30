'use strict';
const languages = {en:'English', ko:'한국어', zh:'简体中文', es:'Español', fr:'Français', de:'Deutsch', it:'Italiano', pt:'Português', ja:'日本語'};
const url = new URL(location.href);
const lang = [url.searchParams.get('lang'), navigator.language.split('-')[0], 'en']
  .find(code => Object.hasOwn(languages, code));
const index = game.languages.indexOf(lang);
const pick = values => values[index];
function t(text) {
  const parts = text.split('|');
  if (parts.length !== 1 && parts.length !== Object.keys(languages).length) throw Error('Incomplete translation: '+parts[0]);
  const line = parts.length === 1 ? text : parts[Object.keys(languages).indexOf(lang)];
  return line.replace(/@([A-Z][A-Z_0-9]*)/g, (_, key) => pick(game.labels[key]));
}
function el(tag, text, cls) {
  const e = document.createElement(tag);
  if (cls) e.className = cls;
  if (text != null) e.textContent = text;
  return e;
}
const guideName = t('Player guide|플레이 가이드|游戏指南|Guía|Guide|Spielanleitung|Guida|Guia|プレイガイド');
const installerName = t('Installer|설치기|安装工具|Instalador|Installation|Installation|Installa|Instalar|インストーラー');
const searchName = t('Search the guide|가이드 검색|搜索指南|Buscar en la guía|Rechercher|Suchen|Cerca nella guida|Pesquisar|ガイドを検索');
const noResults = t('No results|검색 결과 없음|没有结果|Sin resultados|Aucun résultat|Keine Treffer|Nessun risultato|Sem resultados|該当なし');
const inGuide = document.body.id === 'guide';
const root = inGuide ? '../' : './';
function screenshot(name, title) {
  const img = el('img');
  img.src = root+'screens/'+lang+'/'+name+'.png';
  img.width = img.height = 466;
  img.alt = title;
  return img;
}
function hero(title, intro, shot) {
  const box = el('div', null, 'hero');
  const copy = el('div');
  copy.append(el('h1', title), el('p', intro));
  box.append(copy, screenshot(shot,title));
  return box;
}
function link(text, href, cls) {
  const a = el('a',text,cls);
  a.href = href;
  return a;
}
function menuItem(number,title,id) {
  const a = link('', '#'+id);
  a.append(el('b',String(number).padStart(2,'0')), el('span',title));
  return a;
}
function header() {
  document.documentElement.lang = lang === 'zh' ? 'zh-Hans' : lang;
  const bar = document.querySelector('header');
  const guide = root+'guide/index.html?lang='+lang;
  const install = root+'index.html?lang='+lang;
  const tabs = el('nav');
  const active = inGuide ? 0 : 1;
  tabs.append(link(guideName,guide), link(installerName,install));
  tabs.children[active].setAttribute('aria-current','page');
  const select = el('select');
  select.setAttribute('aria-label',t('@SET_LANG'));
  for (const [key,name] of Object.entries(languages)) select.add(new Option(name,key,false,key===lang));
  select.onchange = () => {
    const target = new URL(location.href);
    target.searchParams.set('lang',select.value);
    location.assign(target);
  };
  bar.append(link('TamaPoke Ultimate',guide,'brand'), tabs, select);
}
const privacy = 'Weather is opt-in. The board tries GPS, a fix up to 6 h old, public IP via ipwho.is, then shared browser location. Open-Meteo receives coordinates rounded to two decimals.|날씨 공유를 켜면 현재 GPS → 6시간 이내 GPS → ipwho.is에 공인 IP 노출을 통한 추정 → 브라우저 공유 위치 순입니다. Open-Meteo로 좌표를 소수 둘째 자리까지 반올림해 보냅니다.|自愿开启天气后，依次使用当前GPS、6小时内GPS、向ipwho.is提供公网IP估算、浏览器共享位置。坐标保留两位小数发送给Open-Meteo。|El clima es opcional. Se usa GPS actual, GPS de hasta 6 h, IP pública vía ipwho.is y ubicación del navegador, en orden. Open-Meteo recibe coordenadas con dos decimales.|Météo facultative. Priorité au GPS actuel, puis GPS de moins de 6 h, IP publique via ipwho.is et position du navigateur. Open-Meteo reçoit les coordonnées à deux décimales.|Wetter ist freiwillig. Reihenfolge GPS, GPS bis 6 h, öffentliche IP über ipwho.is, freigegebener Browserstandort. Open-Meteo erhält Koordinaten mit zwei Nachkommastellen.|Meteo opzionale. In ordine GPS, GPS entro 6 ore, IP pubblico tramite ipwho.is e posizione condivisa dal browser. Open-Meteo riceve coordinate con due decimali.|Clima opcional. A ordem é GPS, GPS de até 6 h, IP público via ipwho.is e local do navegador. Open-Meteo recebe coordenadas com duas casas decimais.|天気は任意で有効にできます。現在のGPS位置、6時間以内のGPS位置、ipwho.isによる公開IPからの推定、ブラウザで共有した位置の順に使用します。緯度と経度は小数第2位に丸めてOpen-Meteoに送信します。';
