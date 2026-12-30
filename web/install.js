'use strict';
header();
document.title = installerName+' · TamaPoke Ultimate';
const byId = id => document.getElementById(id);
const side = document.querySelector('aside nav');
const usbHelp = 'Use desktop Chrome or Edge with HTTPS or localhost and a USB data cable.|컴퓨터에서 Chrome 또는 Edge로 HTTPS나 localhost를 열고 USB 데이터 케이블을 사용하세요.|电脑用 Chrome 或 Edge 打开 HTTPS 或 localhost，连接 USB 数据线。|Usa Chrome o Edge de escritorio con HTTPS o localhost y un cable USB de datos.|Utilisez Chrome ou Edge sur ordinateur avec HTTPS ou localhost et un câble USB de données.|Nutze Chrome oder Edge am Computer mit HTTPS oder localhost und einem USB-Datenkabel.|Usa Chrome o Edge sul computer con HTTPS o localhost e un cavo USB dati.|Use Chrome ou Edge no computador com HTTPS ou localhost e cabo USB de dados.|パソコンのChromeかEdgeでHTTPSまたはlocalhostから開き、データ通信対応のUSBケーブルを使います。';
document.querySelector('main').prepend(hero(installerName,t(usbHelp),'starter'));
function step(id,title,help) {
  const n = side.childElementCount+1;
  const head = el('h2',t(title));
  head.prepend(el('b',String(n).padStart(2,'0')));
  byId(id).prepend(head,el('p',t(help)));
  side.append(menuItem(n,t(title),id));
}
step('flash','Firmware|펌웨어|固件|Firmware|Micrologiciel|Firmware|Firmware|Firmware|ファームウェア',
'Select your board. For updates, save in step 3 first. Then install and select the USB port.|기기를 선택하세요. 업데이트라면 3번에서 먼저 백업하세요. 설치 버튼을 누르고 USB 포트를 선택합니다.|选择设备。更新前先在第3步备份，再点安装并选择 USB 端口。|Elige la placa. Antes de actualizar guarda en el paso 3. Pulsa instalar y elige el puerto USB.|Choisissez la carte. Avant une mise à jour, sauvegardez à l’étape 3. Lancez l’installation et choisissez le port USB.|Wähle das Board. Sichere vor Updates in Schritt 3. Starte die Installation und wähle den USB-Port.|Scegli la scheda. Prima di aggiornare salva al punto 3. Installa e scegli la porta USB.|Escolha a placa. Antes de atualizar salve no passo 3. Instale e escolha a porta USB.|ボードを選びます。更新前に手順3でセーブをバックアップしてください。インストールを押してUSBポートを選択します。');
step('packs','Region packs|지역 팩|地区包|Regiones|Régions|Regionen|Regioni|Regiões|地方パック',
'Close the installer dialog. Insert a FAT32 microSD, restart and connect. Pick a region. Keep this tab open. Retry the same pack to resume. Restart and enable installed regions. Reload this page to free USB.|설치 창을 닫고 FAT32 microSD를 넣어 재시작한 뒤 연결하세요. 지역을 선택하고 탭을 유지하세요. 멈추면 같은 팩을 눌러 이어 보냅니다. 재시작 후 설치한 지역을 켜고, USB를 해제하려면 페이지를 새로고침하세요.|关闭安装窗口，插入 FAT32 卡，重启并连接。选地区，保持页面打开。中断后点同一包续传。重启后启用地区，刷新本页释放 USB。|Cierra el diálogo. Inserta la microSD FAT32, reinicia y conecta. Elige región y deja la pestaña abierta. Repite para reanudar. Reinicia y activa las regiones. Recarga para liberar USB.|Fermez la fenêtre. Insérez la carte FAT32, redémarrez et connectez. Choisissez une région et gardez l’onglet ouvert. Réessayez pour reprendre. Redémarrez, activez les régions et rechargez pour libérer le port.|Schließe den Dialog. Setze die FAT32-Karte ein, starte neu und verbinde. Wähle die Region. Lass den Tab offen. Erneutes Wählen setzt fort. Starte neu und aktiviere die Regionen. Lade die Seite neu, um USB freizugeben.|Chiudi la finestra. Inserisci la scheda FAT32, riavvia e connetti. Scegli una regione e lascia aperta la pagina. Riprova per riprendere. Riavvia e attiva le regioni. Ricarica per liberare USB.|Feche o diálogo. Insira o cartão FAT32, reinicie e conecte. Escolha a região e deixe a aba aberta. Repita para retomar. Reinicie e ative as regiões. Recarregue para liberar USB.|インストール画面を閉じ、FAT32のmicroSDを挿して再起動し、接続します。地方を選び、タブを開いたままにしてください。中断したら同じパックを選んで再開できます。転送後に再起動し、地方を有効にします。USB接続を解放するにはページを再読み込みします。');
step('backup','Save & restore|백업과 복원|备份与恢复|Copia y restauración|Sauvegarde|Spielstand|Salvataggio|Backup|バックアップと復元',
'Keep the verified .txt private. Restoring replaces the current game. Select the file and confirm after validation. Wi-Fi passwords are excluded.|검사된 .txt 파일을 비공개로 보관하세요. 복원하면 현재 게임을 덮어씁니다. 파일을 고른 뒤 검사 결과를 보고 확정하세요. Wi-Fi 암호는 제외됩니다.|私下保管已验证的 .txt。恢复会覆盖当前进度。选文件，验证后确认。不含 Wi-Fi 密码。|Guarda el .txt verificado en privado. Restaurar reemplaza el juego. Selecciona y confirma tras validar. Sin claves Wi-Fi.|Gardez le .txt vérifié privé. La restauration remplace la partie. Choisissez le fichier et confirmez après vérification. Sans mots de passe Wi-Fi.|Bewahre die geprüfte .txt privat auf. Wiederherstellen ersetzt den Spielstand. Datei wählen und nach Prüfung bestätigen. Ohne WLAN-Passwörter.|Conserva il .txt verificato in privato. Il ripristino sostituisce la partita. Scegli il file e conferma dopo la verifica. Senza password Wi-Fi.|Guarde o .txt verificado em privado. Restaurar substitui a partida. Selecione e confirme após a verificação. Sem senhas Wi-Fi.|検証済みの.txtファイルは公開せず保管してください。復元すると現在のセーブが上書きされます。ファイルを選び、検証後に確定します。Wi-Fiのパスワードは含まれません。');
step('network','Wi-Fi & weather|Wi-Fi와 날씨|Wi-Fi 与天气|Wi-Fi y clima|Wi-Fi et météo|WLAN und Wetter|Wi-Fi e meteo|Wi-Fi e clima|Wi-Fiと天気',
'Optional. Load networks first. Scan or add a 2.4 GHz network. Use the arrows to set priority. Time sync works without weather sharing.|선택 사항입니다. 목록을 불러오고 2.4GHz 네트워크를 검색하거나 추가하세요. 화살표로 우선순위를 바꿉니다. 날씨 공유 없이도 시각 동기화가 됩니다.|可选。先加载列表，扫描或添加 2.4 GHz 网络。箭头调整优先级。校时无需共享天气。|Opcional. Carga la lista y busca o añade una red de 2,4 GHz. Ordena con las flechas. El reloj funciona sin compartir ubicación.|Facultatif. Chargez la liste et cherchez ou ajoutez un réseau 2,4 GHz. Réglez la priorité avec les flèches. L’heure fonctionne sans partage météo.|Optional. Lade die Liste, suche oder ergänze ein 2,4-GHz-Netz. Sortiere mit Pfeilen. Die Uhr braucht keine Wetterfreigabe.|Facoltativo. Carica la lista e cerca o aggiungi una rete a 2,4 GHz. Ordina con le frecce. L’ora funziona senza condivisione meteo.|Opcional. Carregue a lista, busque ou adicione uma rede de 2,4 GHz. Ordene pelas setas. A hora funciona sem compartilhar a localização.|任意の設定です。まず登録一覧を読み込み、2.4 GHzのネットワークを検索または追加します。矢印で優先順位を変更できます。天気用の位置共有をオフにしても時刻は同期できます。');
step('gift','Start message|시작 메시지|开机留言|Dedicatoria|Dédicace|Startgruß|Dedica|Dedicatória|起動メッセージ',
'Optional. Plain ASCII without the vertical bar. Up to 20 characters per line, three lines. Restart to view.|선택 사항입니다. 세로줄을 제외한 영문·숫자·기호를 한 줄 20자, 세 줄까지 입력하세요. 재시작하면 표시됩니다.|可选。仅 ASCII，不含竖线。每行20字，最多3行。重启查看。|Opcional. ASCII sin barra vertical. Tres líneas de 20 caracteres. Reinicia para ver.|Facultatif. ASCII sans barre verticale. Trois lignes de 20 caractères. Redémarrez pour voir.|Optional. ASCII ohne senkrechten Strich. Drei Zeilen mit je 20 Zeichen. Zum Anzeigen neu starten.|Facoltativo. ASCII senza barra verticale. Tre righe da 20 caratteri. Riavvia per vedere.|Opcional. ASCII sem barra vertical. Três linhas de 20 caracteres. Reinicie para ver.|任意です。縦線を除く半角ASCII文字で、1行20文字、最大3行まで。再起動すると表示されます。');
function currentStep() {
  for (const a of side.children) {
    if (a.hash === (location.hash || '#flash')) a.setAttribute('aria-current','page');
    else a.removeAttribute('aria-current');
  }
}
window.addEventListener('hashchange',currentStep);
currentStep();
const labels = {
  unsupported:usbHelp,noSerial:usbHelp,privacy,snow:'@NY_SNOW',
  erase:'Leave “Erase device” unchecked. Erasing permanently deletes your game.|“Erase device”를 해제하세요. 선택하면 저장한 게임이 영구 삭제됩니다.|请勿勾选“Erase device”，否则存档会永久删除。|No marques “Erase device”. Borra tu partida para siempre.|Ne cochez pas « Erase device ». Cela efface définitivement la partie.|„Erase device“ deaktiviert lassen. Löschen entfernt deinen Spielstand dauerhaft.|Non selezionare “Erase device”. Cancella definitivamente la partita.|Não marque “Erase device”. Isso apaga a partida para sempre.|「Erase device」はオフのままにしてください。消去したセーブは元に戻せません。',
  confirmSave:'I have a backup or this board has no save.|백업을 마쳤거나 저장 기록이 없는 보드입니다.|已有备份或设备上没有存档。|Tengo copia o no hay partida.|J’ai une copie ou aucune partie en cours.|Sicherung vorhanden oder kein Spielstand.|Ho una copia o non ci sono salvataggi.|Fiz backup ou não há partida salva.|バックアップ済み、またはこのボードにセーブはありません。',
  installhint:'Confirm the backup first.|먼저 백업 여부를 체크하세요.|请先确认备份。|Confirma la copia.|Confirmez la sauvegarde.|Bestätige die Sicherung.|Conferma la copia.|Confirme o backup.|先にバックアップを確認してください。',
  activate:'Install now|설치하기|安装|Instalar|Installer|Installieren|Installa|Instalar|インストール',
  connect:'Connect board|보드 연결|连接设备|Conectar|Connecter|Verbinden|Connetti|Conectar|ボードに接続',
  manual:'Custom .bin files|개별 .bin 파일|自选 .bin|Archivos .bin|Fichiers .bin|Eigene .bin|File .bin|Arquivos .bin|手元の.binファイル',
  sendover:'Reset transfer progress for a new card|카드 교체 시 전송 기록 지우기|换卡后清除传输进度|Reiniciar progreso para otra tarjeta|Réinitialiser le transfert pour une autre carte|Fortschritt für neue Karte löschen|Azzera per una nuova scheda|Zerar progresso para outro cartão|新しいカード用に転送履歴を消去',
  petsave:'Save my pet|저장 파일 받기|备份存档|Guardar|Sauvegarder|Sichern|Salva|Salvar|セーブを保存',
  petload:'Restore from file|파일에서 복원|从文件恢复|Restaurar|Restaurer|Wiederherstellen|Ripristina|Restaurar|ファイルから復元',
  share:'Share approximate location for weather|날씨용 대략적인 위치 공유|共享大致位置获取天气|Compartir ubicación aproximada|Partager la position approximative|Ungefähren Ort teilen|Condividi posizione approssimativa|Compartilhar local aproximado|天気のためにおおよその位置を共有',
  wsend:'Apply time zone & weather|시간대와 날씨 적용|应用时区与天气|Aplicar zona horaria y clima|Appliquer fuseau et météo|Zeitzone und Wetter anwenden|Applica fuso e meteo|Aplicar fuso e clima|タイムゾーンと天気を適用',
  wenable:'Enable weather sharing|날씨 공유 켜기|开启天气共享|Activar clima|Activer la météo|Wetter aktivieren|Attiva meteo|Ativar clima|天気の位置共有を有効化',
  wdisable:'Disable weather|날씨 끄기|关闭天气|Desactivar clima|Couper la météo|Wetter abschalten|Disattiva meteo|Desativar clima|天気を無効化',
  wforget:'Forget all networks|모든 네트워크 삭제|删除全部网络|Olvidar todas las redes|Oublier tous les réseaux|Alle Netze vergessen|Elimina tutte le reti|Esquecer todas as redes|登録したネットワークをすべて削除',
  dsend:'Send to board|보드로 보내기|发送至设备|Enviar|Envoyer|Senden|Invia|Enviar|本体に送信',
  dclear:'Clear message|메시지 지우기|清除留言|Borrar|Effacer|Löschen|Cancella|Apagar|メッセージを消去'
};
for (const [id,label] of Object.entries(labels)) byId(id).textContent = t(label);
for (const [id,label] of [['dname','@NAME'],['dmsg','Message|메시지|留言|Mensaje|Message|Nachricht|Messaggio|Mensagem|メッセージ']]) {
  byId(id).placeholder = t(label);
  byId(id).setAttribute('aria-label',t(label));
}
const packs = [...pick(game.regions),t('@SCENERY'), t('Mega forms|메가진화|超级进化|Megaevolución|Méga-Évolution|Mega-Entwicklung|Megaevoluzione|Megaevolução|メガシンカ'),t('Backgrounds|배경|背景|Fondos|Décors|Hintergründe|Sfondi|Fundos|背景')];
document.querySelectorAll('[data-region]').forEach((b,i)=>{
  b.textContent = packs[i]+' · '+b.textContent.match(/[\d.]+ MB/)[0];
});
if (!('serial' in navigator))
  for (const id of ['petsave','petload','wsend','wenable','wdisable','wforget','dsend','dclear']) byId(id).disabled=true;
const wifiLabels = [
  'Load networks|목록 불러오기|读取网络|Cargar redes|Charger les réseaux|Netze laden|Carica reti|Carregar redes|登録一覧を読み込む',
  'Scan nearby|주변 검색|扫描附近|Buscar redes|Rechercher|Suchen|Cerca reti|Buscar redes|周辺を検索',
  'Waiting for device…|기기 응답 대기 중…|等待设备…|Esperando…|En attente…|Warten…|In attesa…|Aguardando…|本体の応答を待っています…',
  'Connection cancelled.|연결 취소|连接已取消|Cancelado|Annulé|Abgebrochen|Annullato|Cancelado|接続をキャンセルしました。',
  'Edit network|네트워크 수정|编辑网络|Editar red|Modifier le réseau|Netz bearbeiten|Modifica rete|Editar rede|ネットワークを編集',
  'Add network|네트워크 추가|添加网络|Añadir red|Ajouter un réseau|Netz hinzufügen|Aggiungi rete|Adicionar rede|ネットワークを追加',
  'Password mode|암호 설정|密码选项|Clave|Sécurité|Sicherheit|Sicurezza|Segurança|パスワード設定',
  'Keep current password|기존 암호 유지|保留原密码|Mantener clave|Conserver le mot de passe|Passwort behalten|Mantieni password|Manter senha|現在のパスワードを使う',
  'New password|새 암호|新密码|Nueva clave|Nouveau mot de passe|Neues Passwort|Nuova password|Nova senha|新しいパスワード',
  'Open network|암호 없는 공개망|开放网络|Red abierta|Réseau ouvert|Offenes Netz|Rete aperta|Rede aberta|暗号化なし',
  'Password|비밀번호|密码|Contraseña|Mot de passe|Passwort|Password|Senha|パスワード',
  'Auto join|자동 연결|自动连接|Automática|Auto|Automatisch|Automatica|Automática|自動接続',
  'Hidden|숨김|隐藏|Oculta|Masqué|Versteckt|Nascosta|Oculta|非公開',
  'Metered|데이터 절약|按量计费|Uso medido|Limité|Getaktet|A consumo|Limitada|従量制',
  'Set a new password when renaming.|이름 변경 시 암호를 다시 설정하세요.|更名请重设密码。|Actualiza la clave al cambiar el nombre.|Modifiez le mot de passe avec le nom.|Bei neuem Namen Passwort setzen.|Reimposta la password se rinomini.|Redefina a senha ao renomear.|名前を変更する場合はパスワードを再設定してください。',
  'Test & save|테스트 후 저장|测试并保存|Probar y guardar|Tester et enregistrer|Testen und speichern|Prova e salva|Testar e salvar|テストして保存',
  'Save offline|테스트 없이 저장|离线保存|Guardar sin probar|Enregistrer sans test|Ohne Test speichern|Salva senza test|Salvar sem testar|テストせず保存',
  'Cancel|취소|取消|Cancelar|Annuler|Abbrechen|Annulla|Cancelar|キャンセル',
  'Saved networks|저장된 네트워크|已保存网络|Redes guardadas|Réseaux enregistrés|Gespeicherte Netze|Reti salvate|Redes salvas|登録済みネットワーク',
  'Edit|수정|编辑|Editar|Modifier|Ändern|Modifica|Editar|編集',
  'Test|테스트|测试|Probar|Tester|Testen|Prova|Testar|テスト',
  'Delete|삭제|删除|Borrar|Supprimer|Löschen|Elimina|Apagar|削除',
  'Delete network? |삭제할까요? |删除网络？|¿Borrar red? |Supprimer le réseau ? |Netz löschen? |Eliminare la rete? |Apagar rede? |このネットワークを削除しますか？',
  'Nearby networks|주변 네트워크|附近网络|Redes cercanas|Réseaux proches|Netze in der Nähe|Reti vicine|Redes próximas|周辺のネットワーク',
  'Ready|대기|就绪|Listo|Prêt|Bereit|Pronto|Pronto|準備完了',
  'Connecting|연결 중|连接中|Conectando|Connexion|Verbindet|Connessione|Conectando|接続中',
  'Success|성공|成功|Éxito|Succès|Erfolg|Successo|Sucesso|成功',
  'Network not found|네트워크 없음|未找到网络|Red no encontrada|Réseau introuvable|Netz fehlt|Rete assente|Rede ausente|ネットワークが見つかりません',
  'Authentication failed|인증 실패|认证失败|Falló la autenticación|Échec de connexion|Anmeldung fehlgeschlagen|Autenticazione fallita|Falha de autenticação|認証に失敗しました',
  'Internet unavailable|인터넷 연결 실패|无法上网|Sin internet|Pas d’Internet|Kein Internet|Senza Internet|Sem internet|インターネットに接続できません',
  'Request failed|요청 실패|请求失败|Error|Échec|Fehler|Errore|Falha|リクエストに失敗しました',
  'Busy. Try again.|사용 중입니다. 다시 시도하세요.|设备忙，请重试。|Ocupado. Reintenta.|Occupé. Réessayez.|Belegt. Erneut versuchen.|Occupato. Riprova.|Ocupado. Tente de novo.|使用中です。再試行してください。',
  'Check name and password.|이름 또는 암호를 확인하세요.|检查名称和密码。|Revisa nombre y clave.|Vérifiez nom et mot de passe.|Name und Passwort prüfen.|Verifica nome e password.|Confira nome e senha.|名前とパスワードを確認してください。',
  'Limit of 10 reached|10개까지 저장할 수 있습니다.|上限10个|Máximo 10|Maximum 10|Maximal 10|Massimo 10|Máximo 10|登録できるのは10件までです',
  'Storage error|저장 오류|存储错误|Error de memoria|Erreur de stockage|Speicherfehler|Errore di memoria|Erro de memória|保存エラー',
  'List changed. Reload.|목록이 변경되었습니다. 다시 불러오세요.|列表已变更，请重载。|Lista modificada. Recarga.|Liste modifiée. Rechargez.|Liste geändert. Neu laden.|Lista cambiata. Ricarica.|Lista alterada. Recarregue.|一覧が変わりました。再読み込みしてください。',
  'Enable Wi-Fi on the device.|기기에서 Wi-Fi를 켜세요.|请开启设备 Wi-Fi。|Activa Wi-Fi en la placa.|Activez le Wi-Fi sur l’appareil.|WLAN am Gerät aktivieren.|Attiva Wi-Fi sul dispositivo.|Ative o Wi-Fi no aparelho.|本体のWi-Fiをオンにしてください。',
  'Saved|저장 완료|已保存|Guardado|Enregistré|Gespeichert|Salvato|Salvo|保存しました'
];
const dictionary = new Map(wifiLabels.map(row=>[row.split('|')[0], t(row)]));
dictionary.set('+ Add network','+ '+dictionary.get('Add network'));
globalThis.translateWifi = key => dictionary.get(key) ?? key;
globalThis.confirmForget = t(labels.wforget)+'?';
globalThis.replaceGame = t('Replace game with|이 파일로 덮어쓰기|覆盖存档|Reemplazar partida con|Remplacer par|Spielstand ersetzen durch|Sostituisci con|Substituir partida por|次のファイルでセーブを上書きしますか？');
