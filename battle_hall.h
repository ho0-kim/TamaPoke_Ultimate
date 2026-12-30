#pragma once
#include "i18n.h"
#include "battle_progress.h"

namespace hall {
enum Page : uint8_t { Closed, Menu, Trainers, Tower, Cup, Streak, Practice, Encounter };
enum Label : uint8_t { Battles, Wild, Spar, Rivals, Spire, Series, Tournament, Daily, Best, Safe, Grass, Round, RegionHint, Rule, Challenge, Lost, Final, Scout, Ranger, Ace, Order, ChoosePair, ChooseNext, Active, Count };
static const char *const words[Count][LANG_COUNT] = {
  {"Combates","Battles","Combats","Kämpfe","Lotte","Batalhas","对战","배틀","バトル"},
  {"Salvaje","Wild","Sauvage","Wild","Selvatico","Selvagem","野生对战","야생 배틀","野生バトル"},
  {"Práctica","Practice","Exercice","Übung","Pratica","Treino","练习赛","연습 배틀","練習試合"},
  {"Entrenadores","Trainers","Dresseurs","Trainer","Allenatori","Treinadores","训练家","트레이너","トレーナー"},
  {"Torre Batalla","Battle Tower","Tour de Combat","Duellturm","Torre Lotta","Torre de Batalha","对战塔","배틀타워","バトルタワー"},
  {"Racha","Win streak","Série","Siegesserie","Serie","Sequência","连胜挑战","연승 도전","連勝チャレンジ"},
  {"Torneo","Tournament","Tournoi","Turnier","Torneo","Torneio","锦标赛","토너먼트","トーナメント"},
  {"Victorias hoy","Wins today","Victoires du jour","Siege heute","Vittorie oggi","Vitórias hoje","今日胜场","오늘의 승리","今日の勝利"},
  {"Récord","Best","Record","Rekord","Record","Recorde","纪录","최고 기록","最高記録"},
  {"Sin daño ni premios","No lasting damage or rewards","Sans dégâts ni gains","Ohne Schaden oder Preis","Nessun danno o premio","Sem dano ou prêmio","不扣体力，无奖励","HP 유지 · 보상 없음","HP維持・報酬なし"},
  {"¡Algo se mueve!","The grass rustles!","Ça bouge !","Es raschelt!","Si muove!","Algo se mexeu!","草丛在动！","풀숲이 흔들린다!","草むらが揺れた！"},
  {"Ronda","Round","Manche","Runde","Turno","Rodada","回合","라운드","ラウンド"},
  {"Desliza: región","Swipe for regions","Balayer: région","Wischen: Region","Scorri: regione","Deslize: região","左右滑动换地区","좌우로 지방 변경","左右にスワイプで地方変更"},
  {"3 victorias o caminar","Win 3 or walk","3 victoires ou marche","3 Siege oder laufen","3 vittorie o passi","3 vitórias ou passos","胜三场或步行","3승 또는 걷기","3勝または歩く"},
  {"Enemigo","Opponent","Adversaire","Gegner","Avversario","Rival","对手","상대","相手"},
  {"Perder o huir reinicia","Lose or flee to reset","Défaite ou fuite = zéro","Flucht oder Niederlage: 0","Fuga o sconfitta: zero","Fuga ou derrota: zero","失败或逃跑则重置","패배·도망 시 초기화","敗北・逃走でリセット"},
  {"Final","Final","Finale","Finale","Finale","Final","决赛","결승","決勝"},
  {"Explorador","Scout","Éclaireur","Pfadfinder","Esploratore","Explorador","侦察员","정찰대원","スカウト"},
  {"Guardabosques","Ranger","Ranger","Ranger","Guardaboschi","Guarda","巡护员","레인저","レンジャー"},
  {"Veterano","Ace","Topdresseur","Ass-Trainer","Fantallenatore","Veterano","精英训练家","엘리트 트레이너","エリートトレーナー"},
  {"Orden","Order","Ordre","Reihe","Ordine","Ordem","顺序","순서","順番"},
  {"Toca dos para intercambiar","Tap two to swap places","Touchez deux pour permuter","Zwei zum Tauschen antippen","Tocca due per scambiarli","Toque em dois para trocar","点选两只交换顺序","두 마리를 눌러 순서 교환","2匹をタップして入れ替え"},
  {"Elige el segundo","Tap the second member","Choisissez le second","Zweites wählen","Scegli il secondo","Escolha o segundo","请选择第二只","바꿀 상대를 선택","入れ替える相手を選択"},
  {"En combate","In battle","En jeu","Im Kampf","In campo","Em campo","出战中","전투 중","バトル中"}
};
inline const char *text(Label label) { return words[label][gLang]; }
inline Page page = Closed;
inline Match mode = Match::Normal;
inline uint8_t region = 0, count = 0, level = 1;
inline uint16_t foes[3] = {};
inline uint32_t nextCheck = 0, until = 0, lastSteps = 0;
inline uint8_t terrain = T_NONE;
inline uint16_t prize = 0;
void tap(int x, int y);
void render();
void enter(Page p);
void swipe(int dir);
void check(uint32_t now);
void banner();
bool intercept(int x, int y);
uint8_t habitat();
uint8_t affinity(uint8_t wx, unsigned hour, uint8_t place, unsigned roll);
int16_t pick(uint8_t tier);
void finish(bool won);
void returnAfterMatch();
}
