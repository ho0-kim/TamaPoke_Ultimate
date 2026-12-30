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
    {"Reposo","Standby","En veille","Ruhe","Riposo","Espera","待机","절전 대기","待機中"},
    {"Conectando","Connecting","Connexion","Verbindung","Connessione","Conectando","正在连接","연결 중","接続中"},
    {"Conectado","Connected","Connecté","Verbunden","Connesso","Conectado","连接成功","연결 성공","接続成功"},
    {"Sin red","Not found","Introuvable","Kein Netz","Rete assente","Sem rede","未找到网络","주변에 없음","見つかりません"},
    {"Error de clave","Check password","Mot de passe","Passwort prüfen","Verifica chiave","Ver senha","密码错误","암호 확인","パスワード確認"},
    {"Sin Internet","No internet","Hors ligne","Kein Internet","Senza rete","Sem internet","无互联网","인터넷 없음","ネット接続なし"},
    {"Error","Failed","Échec","Fehler","Errore","Falha","失败","실패","失敗"},
    {"Ocupado","Busy","Occupé","Belegt","Occupato","Ocupado","忙碌","사용 중","使用中"},
    {"Revisa datos","Check input","Vérifier","Eingabe prüfen","Verifica","Verificar","检查输入","입력 확인","入力を確認"},
    {"Lista llena","List full","Liste pleine","Liste voll","Lista piena","Lista cheia","列表已满","목록 가득 참","登録上限"},
    {"Sin espacio","Storage error","Stockage","Speicherfehler","Memoria","Memória","保存失败","저장 실패","保存エラー"},
    {"Recargar","Reload","Recharger","Neu laden","Ricarica","Recarregar","重新加载","다시 열기","再読込"},
    {"Desactivado","Wi-Fi off","Wi-Fi arrêté","WLAN aus","Wi-Fi spento","Wi-Fi desligado","无线关闭","무선 꺼짐","Wi-Fiオフ"},
    {"Guardado","Saved","Enregistré","Gespeichert","Salvato","Salvo","已保存","저장 완료","保存完了"},
    {"Usar móvil","Phone setup","Téléphone","Smartphone","Telefono","Celular","手机设置","스마트폰 설정","スマホ設定"},
    {"Mis redes","Saved networks","Mes réseaux","Gespeichert","Reti salvate","Redes salvas","已保存网络","저장된 네트워크","登録済み"},
    {"Buscar redes","Scan nearby","Rechercher","Netze suchen","Cerca reti","Buscar redes","搜索网络","주변 검색","周辺を検索"},
    {"Opciones","Options","Options","Optionen","Opzioni","Opções","设置","연결 설정","オプション"},
    {"Añadir SSID","Add SSID","Ajouter SSID","SSID eingeben","Nuovo SSID","Adicionar SSID","添加网络","직접 추가","SSID追加"},
    {"Guardar","Save","Valider","Speichern","Salva","Salvar","保存","저장","保存"},
    {"Clave","Password","Mot de passe","Passwort","Password","Senha","密码","비밀번호","パスワード"},
    {"Probar","Test now","Tester","Testen","Prova","Testar","测试连接","연결 테스트","接続テスト"},
    {"Más","More","Suite","Mehr","Altro","Mais","更多","더 보기","その他"},
    {"Clima","Weather","Météo","Wetter","Meteo","Clima","天气","날씨 위치 공유","天気"},
    {"Intervalo","Refresh","Intervalle","Intervall","Intervallo","Intervalo","更新间隔","갱신 주기","更新間隔"},
    {"Estado","Status","État","Status","Stato","Estado","状态","연결 정보","状態"},
    {"Prioridad","Priority","Priorité","Priorität","Priorità","Prioridade","优先级","우선순위","優先順位"},
    {"¿Borrar?","Delete?","Supprimer ?","Löschen?","Elimina?","Excluir?","删除网络吗","삭제할까요","削除する？"},
    {"Oculta","Hidden","Masqué","Versteckt","Nascosta","Oculta","隐藏","숨김","非公開"},
    {"Datos móviles","Metered","Limité","Datentarif","Consumo","Dados móveis","按流量计费","데이터 절약","従量制"},
    {"Ver","Show","Voir","Zeigen","Mostra","Ver","显示","보기","表示"},
    {"Próxima","Next","Suivant","Nächste","Prossima","Próxima","下次","다음 갱신","次回"},
    {"Última","Last","Dernière","Letzte","Ultima","Última","上次","마지막 연결","前回"},
    {"Abierta","Open","Ouvert","Offen","Aperta","Aberta","开放网络","공개망","暗号化なし"},
    {"¿Conectar?","Connect?","Connexion ?","Verbinden?","Connetti?","Conectar?","连接吗","연결할까요","接続する？"},
    {"Sincronizar","Sync now","Synchroniser","Abgleichen","Sincronizza","Sincronizar","立即同步","지금 동기화","今すぐ同期"},
    {"¿Dar ubicación?","Share location?","Partager le lieu ?","Ort teilen?","Inviare posizione?","Enviar local?","分享位置吗","위치를 공유할까요","位置を共有？"},
    {"IP si falla GPS","IP if GPS fails","IP sans GPS","IP ohne GPS","IP senza GPS","IP sem GPS","无定位时使用IP","위치가 없으면 IP 사용","GPSなしならIP"},
    {"Última sinc.","Last sync","Synchro","Abgleich","Sincronizzato","Sincronizado","上次同步","마지막 동기화","前回の同期"}
  };
  static_assert(sizeof(words)/sizeof(words[0])==NumberOfLabels,"Translate Wi-Fi labels");
  static_assert((int)Done==(int)networks::Saved,"Map each network status to a label");
  return words[id][gLang];
}
}
