#pragma once
namespace networkUi {
enum Label {
  Standby, Connecting, Connected, NoNetwork, PasswordError, NoInternet, Failure, InUse, BadInput,
  Limit, NoSpace, Reload, Off, Done, Phone, Stored, Nearby, Options, Add, Enter, Password,
  Check, More, Share, Interval, Info, Order, Remove, Hide, Meter, Show, Next, Last, Open, Ask, SyncNow,
  Permission, Address, LastSync, NumberOfLabels
};
static const char *label(int id) {
  static const char *const words[][LANG_COUNT]={
    {"Reposo","Standby","En veille","Ruhe","Riposo","Espera","待机","절전 대기"},
    {"Conectando","Connecting","Connexion","Verbindung","Connessione","Conectando","正在连接","연결 중"},
    {"Conectado","Connected","Connecté","Verbunden","Connesso","Conectado","连接成功","연결 성공"},
    {"Sin red","Not found","Introuvable","Kein Netz","Rete assente","Sem rede","未找到网络","주변에 없음"},
    {"Error de clave","Check password","Mot de passe","Passwort prüfen","Verifica chiave","Ver senha","密码错误","암호 확인"},
    {"Sin Internet","No internet","Hors ligne","Kein Internet","Senza rete","Sem internet","无互联网","인터넷 없음"},
    {"Error","Failed","Échec","Fehler","Errore","Falha","失败","실패"},
    {"Ocupado","Busy","Occupé","Belegt","Occupato","Ocupado","忙碌","사용 중"},
    {"Revisa datos","Check input","Vérifier","Eingabe prüfen","Verifica","Verificar","检查输入","입력 확인"},
    {"Lista llena","List full","Liste pleine","Liste voll","Lista piena","Lista cheia","列表已满","목록 가득 참"},
    {"Sin espacio","Storage error","Stockage","Speicherfehler","Memoria","Memória","保存失败","저장 실패"},
    {"Recargar","Reload","Recharger","Neu laden","Ricarica","Recarregar","重新加载","다시 열기"},
    {"Desactivado","Wi-Fi off","Wi-Fi arrêté","WLAN aus","Wi-Fi spento","Wi-Fi desligado","无线关闭","무선 꺼짐"},
    {"Guardado","Saved","Enregistré","Gespeichert","Salvato","Salvo","已保存","저장 완료"},
    {"Usar móvil","Phone setup","Téléphone","Smartphone","Telefono","Celular","手机设置","스마트폰 설정"},
    {"Mis redes","Saved networks","Mes réseaux","Gespeichert","Reti salvate","Redes salvas","已保存网络","저장된 네트워크"},
    {"Buscar redes","Scan nearby","Rechercher","Netze suchen","Cerca reti","Buscar redes","搜索网络","주변 검색"},
    {"Opciones","Options","Options","Optionen","Opzioni","Opções","设置","연결 설정"},
    {"Añadir SSID","Add SSID","Ajouter SSID","SSID eingeben","Nuovo SSID","Adicionar SSID","添加网络","직접 추가"},
    {"Guardar","Save","Valider","Speichern","Salva","Salvar","保存","저장"},
    {"Clave","Password","Mot de passe","Passwort","Password","Senha","密码","비밀번호"},
    {"Probar","Test now","Tester","Testen","Prova","Testar","测试连接","연결 테스트"},
    {"Más","More","Suite","Mehr","Altro","Mais","更多","더 보기"},
    {"Clima","Weather","Météo","Wetter","Meteo","Clima","天气","날씨 위치 공유"},
    {"Intervalo","Refresh","Intervalle","Intervall","Intervallo","Intervalo","更新间隔","갱신 주기"},
    {"Estado","Status","État","Status","Stato","Estado","状态","연결 정보"},
    {"Prioridad","Priority","Priorité","Priorität","Priorità","Prioridade","优先级","우선순위"},
    {"¿Borrar?","Delete?","Supprimer ?","Löschen?","Elimina?","Excluir?","删除网络吗","삭제할까요"},
    {"Oculta","Hidden","Masqué","Versteckt","Nascosta","Oculta","隐藏","숨김"},
    {"Datos móviles","Metered","Limité","Datentarif","Consumo","Dados móveis","按流量计费","데이터 절약"},
    {"Ver","Show","Voir","Zeigen","Mostra","Ver","显示","보기"},
    {"Próxima","Next","Suivant","Nächste","Prossima","Próxima","下次","다음 갱신"},
    {"Última","Last","Dernière","Letzte","Ultima","Última","上次","마지막 연결"},
    {"Abierta","Open","Ouvert","Offen","Aperta","Aberta","开放网络","공개망"},
    {"¿Conectar?","Connect?","Connexion ?","Verbinden?","Connetti?","Conectar?","连接吗","연결할까요"},
    {"Sincronizar","Sync now","Synchroniser","Abgleichen","Sincronizza","Sincronizar","立即同步","지금 동기화"},
    {"¿Dar ubicación?","Share location?","Partager le lieu ?","Ort teilen?","Inviare posizione?","Enviar local?","分享位置吗","위치를 공유할까요"},
    {"IP si falla GPS","IP if GPS fails","IP sans GPS","IP ohne GPS","IP senza GPS","IP sem GPS","无定位时使用IP","위치가 없으면 IP 사용"},
    {"Última sinc.","Last sync","Synchro","Abgleich","Sincronizzato","Sincronizado","上次同步","마지막 동기화"}
  };
  static_assert(sizeof(words)/sizeof(words[0])==NumberOfLabels,"Translate Wi-Fi labels");
  static_assert((int)Done==(int)networks::Saved,"Map each network status to a label");
  return words[id][gLang];
}
}
