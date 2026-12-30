'use strict';
// Keep USB protocol strings independent of the language shown to the player.
function localStatus(message) {
  if (lang==='en') return message;
  const matches = (pattern,label) => {
    const found = message.match(pattern);
    if (found) return t(label)+(found[1]?' · '+found[1]:'');
  };
  return matches(/^Connected\./,'Connected. Select a pack.|연결했습니다. 팩을 선택하세요.|已连接，请选包。|Conectado. Elige un paquete.|Connecté. Choisissez un pack.|Verbunden. Paket wählen.|Connesso. Scegli un pacchetto.|Conectado. Escolha um pacote.|接続しました。パックを選んでください。') ||
    matches(/^Downloading the (\w+)/,'Downloading|다운로드 중|下载中|Descargando|Téléchargement|Lädt|Download|Baixando|ダウンロード中') ||
    matches(/^Sending (\d+)/,'Sending files|파일 전송 중|正在传输|Enviando|Envoi|Übertragung|Invio|Enviando|ファイル転送中') ||
    matches(/^Resumed (\d+)/,'Skipped completed files|전송 완료 파일 건너뜀|跳过已完成文件|Archivos omitidos|Fichiers déjà envoyés|Dateien übersprungen|File già inviati|Arquivos já enviados|転送済みファイルをスキップ') ||
    matches(/^Done \(([\d/]+)/,'Complete. Restart after all packs.|완료했습니다. 모든 팩 설치 후 재시작하세요.|完成。所有包安装后重启。|Listo. Reinicia al terminar.|Terminé. Redémarrez après le dernier pack.|Fertig. Nach dem letzten Paket neu starten.|Fatto. Riavvia dopo tutti i pacchetti.|Concluído. Reinicie após o último pacote.|完了。全パック転送後に再起動してください。') ||
    matches(/^Forgot what/,'Transfer progress cleared.|전송 기록을 지웠습니다.|传输记录已清除。|Progreso borrado.|Progression effacée.|Fortschritt gelöscht.|Progresso azzerato.|Progresso apagado.|転送履歴を消去しました。') ||
    matches(/^Reading the save/,'Reading save…|저장 파일 읽는 중…|读取存档…|Leyendo…|Lecture…|Lesen…|Lettura…|Lendo…|セーブを読み込み中…') ||
    matches(/^Saved (tamapoke-save-[\d-]+\.txt)/,'Backup verified. Store privately.|백업 검사 완료. 안전한 곳에 보관하세요.|备份已验证，请妥善保管。|Copia verificada. Guárdala en privado.|Copie vérifiée. Gardez-la en lieu sûr.|Sicherung geprüft. Privat aufbewahren.|Copia verificata. Conservala in privato.|Backup verificado. Guarde em segurança.|バックアップを検証しました。大切に保管してください。') ||
    matches(/^Checked /,'Verified. Confirm to overwrite the current game.|검사 완료. 확정하면 현재 게임을 덮어씁니다.|已验证。确认将覆盖当前存档。|Verificado. Confirma para sobrescribir.|Vérifié. Confirmer écrase la partie.|Geprüft. Bestätigen überschreibt den Spielstand.|Verificato. Conferma per sovrascrivere.|Verificado. Confirme para substituir a partida.|検証済みです。確定するとセーブを上書きします。') ||
    matches(/^Restoring /,'Restoring…|복원 중…|恢复中…|Restaurando…|Restauration…|Wiederherstellung…|Ripristino…|Restaurando…|復元中…') ||
    matches(/^Restored!/,'Restored. Restarting…|복원 완료. 재시작합니다.|已恢复，正在重启。|Restaurado. Reiniciando…|Restauré. Redémarrage…|Wiederhergestellt. Neustart…|Ripristinato. Riavvio…|Restaurado. Reiniciando…|復元しました。再起動中…') ||
    matches(/^Asking the browser/,'Requesting location…|위치 권한 요청 중…|请求位置…|Solicitando ubicación…|Demande de position…|Standortanfrage…|Richiesta posizione…|Solicitando local…|位置情報を取得中…') ||
    matches(/^No browser location/,'Browser location unavailable. GPS → IP|브라우저 위치 없음. GPS → IP|浏览器无位置。GPS → IP|Sin ubicación. GPS → IP|Position indisponible. GPS → IP|Kein Browserstandort. GPS → IP|Posizione assente. GPS → IP|Sem localização. GPS → IP|ブラウザの位置情報を使えません。GPS → IP') ||
    matches(/^Weather sharing is off/,'Weather off. Locations deleted.|날씨 공유를 끄고 위치를 삭제했습니다.|天气已关闭，位置已删除。|Clima desactivado. Ubicaciones borradas.|Météo désactivée. Positions supprimées.|Wetter aus. Orte gelöscht.|Meteo disattivato. Posizioni eliminate.|Clima desativado. Locais apagados.|天気をオフにし、位置情報を削除しました。') ||
    matches(/^Weather sharing is on/,'Weather on. Refresh on device.|날씨 공유를 켰습니다. 기기에서 새로고침하세요.|天气已开启，请在设备刷新。|Clima activado. Actualiza en la placa.|Météo activée. Actualisez sur l’appareil.|Wetter an. Am Gerät aktualisieren.|Meteo attivo. Aggiorna sul dispositivo.|Clima ativado. Atualize no aparelho.|天気をオンにしました。本体で更新してください。') ||
    matches(/^The board forgot/,'All networks removed.|모든 네트워크를 지웠습니다.|网络已清空。|Redes borradas.|Réseaux supprimés.|Netze gelöscht.|Reti eliminate.|Redes apagadas.|全ネットワークを削除しました。') ||
    matches(/^Saved\. The board/,'Saved. GPS → NTP → RTC|저장 완료. GPS → NTP → RTC|已保存。GPS → NTP → RTC|Guardado. GPS → NTP → RTC|Enregistré. GPS → NTP → RTC|Gespeichert. GPS → NTP → RTC|Salvato. GPS → NTP → RTC|Salvo. GPS → NTP → RTC|保存しました。GPS → NTP → RTC') ||
    matches(/^Done!/,'Restart to see the message.|재시작하면 메시지가 표시됩니다.|重启可见留言。|Reinicia para verlo.|Redémarrez pour voir le message.|Neustart zeigt die Nachricht.|Riavvia per vedere il messaggio.|Reinicie para ver a mensagem.|再起動するとメッセージが表示されます。') ||
    matches(/^The dedication/,'Message removed.|메시지를 지웠습니다.|留言已清除。|Mensaje borrado.|Message supprimé.|Nachricht gelöscht.|Messaggio eliminato.|Mensagem apagada.|メッセージを消去しました。') ||
    matches(/^Close the board/,'Reload to release USB.|새로고침으로 USB 연결을 해제하세요.|刷新以释放 USB。|Recarga para liberar USB.|Rechargez pour libérer le port.|Neu laden, um USB freizugeben.|Ricarica per liberare USB.|Recarregue para liberar USB.|再読み込みでUSBを解放します。') ||
    matches(/^(?:That file|The board refused|The backup)/,'Invalid backup. No change.|백업 검사 실패. 변경 사항이 없습니다.|备份无效，未更改。|Copia inválida. Sin cambios.|Copie invalide. Aucun changement.|Ungültige Sicherung. Keine Änderung.|Copia non valida. Nessuna modifica.|Backup inválido. Sem alterações.|無効なバックアップです。変更はありません。') ||
    matches(/^(?:No answer|No save|Could not connect|The connection|Reload the page|Transfer stopped|Failed files)/,'Check USB, restart the board and retry.|USB를 확인하고 기기를 재시작한 뒤 다시 시도하세요.|检查USB，重启设备再试。|Comprueba USB, reinicia e inténtalo de nuevo.|Vérifiez le câble, redémarrez et réessayez.|USB prüfen, neu starten und wiederholen.|Controlla USB, riavvia e riprova.|Confira o USB, reinicie e tente novamente.|USB接続を確認し、本体を再起動してから再試行してください。') ||
    message;
}
