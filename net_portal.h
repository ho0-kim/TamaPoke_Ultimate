#pragma once
#include <DNSServer.h>
#include <WebServer.h>
#include <qrcode.h>
#include <esp_random.h>
#include "net_page.h"

namespace {
WebServer portalServer(80);
DNSServer portalDns;
uint32_t closeAfter=0;

void captureQr(esp_qrcode_handle_t qr) {
  auto &m=networks::net;
  int n=esp_qrcode_get_size(qr);
  if (n<1 || n>41) return;
  m.qrSize=n;
  for (int y=0;y<n;y++) for (int x=0;x<n;x++)
    m.modules[y][x]=esp_qrcode_get_module(qr,x,y);
}

bool localPhone() {
  return portalServer.client().localIP()==WiFi.softAPIP() &&
         portalServer.client().remoteIP()[0]==192 && portalServer.client().remoteIP()[1]==168 &&
         portalServer.client().remoteIP()[2]==4;
}
void registerHandlers() {
  const char *keys[]={"X-Tama","Origin"};
  portalServer.collectHeaders(keys,2);
  portalServer.on("/net",HTTP_POST,[]() {
    auto &n=networks::net;
    if (!localPhone() || portalServer.hostHeader()!="192.168.4.1" ||
        portalServer.header("X-Tama")!="1" || portalServer.header("Origin")!="http://192.168.4.1" ||
        !portalServer.hasArg("plain") || portalServer.arg("plain").length()>255) {
      portalServer.send(403,"text/plain","Denied");
      return;
    }
    portalServer.sendHeader("Cache-Control","no-store");
    String cmd=portalServer.arg("plain");
    const char *json=n.reply(cmd.c_str(),true);
    portalServer.send(200,"application/json",json);
    if (cmd=="close") closeAfter=millis()+600;
  });
  portalServer.onNotFound([](){
    if (!localPhone()) { portalServer.send(403); return; }
    if (portalServer.hostHeader()!="192.168.4.1" || portalServer.uri()!="/") {
      portalServer.sendHeader("Location","http://192.168.4.1/");
      portalServer.send(302,"text/plain","");
      return;
    }
    portalServer.sendHeader("Cache-Control","no-store");
    portalServer.sendHeader("X-Frame-Options","DENY");
    portalServer.send_P(200,"text/html; charset=utf-8",netPage);
  });
}
}

bool wifiPortalOpen() {
  auto &m=networks::net;
  if (m.busy() || m.portal || m.book.off) return false;
  static bool registered=false;
  if (!registered) { registerHandlers(); registered=true; }
  if (!WiFi.mode(WIFI_AP_STA)) return false;
  WiFi.setAutoReconnect(false);
  snprintf(m.apName,sizeof(m.apName),"TamaPoke-%04X",(unsigned)(esp_random()&65535));
  const char alphabet[]="ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
  for (int i=0;i<16;i++) m.apKey[i]=alphabet[esp_random()%32];
  char payload[96];
  snprintf(payload,sizeof(payload),"WIFI:T:WPA;S:%s;P:%s;;",m.apName,m.apKey);
  m.qrSize=0;
  esp_qrcode_config_t config=ESP_QRCODE_CONFIG_DEFAULT();
  config.display_func=captureQr;
  config.max_qrcode_version=6;
  if (esp_qrcode_generate(&config,payload)!=ESP_OK || !m.qrSize ||
      !WiFi.softAP(m.apName,m.apKey,1,0,1)) {
    WiFi.mode(WIFI_OFF);
    memset(m.apKey,0,sizeof(m.apKey));
    return false;
  }
  if (!portalDns.start(53,"*",WiFi.softAPIP())) {
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_OFF);
    memset(m.apKey,0,sizeof(m.apKey));
    return false;
  }
  portalServer.begin();
  m.portalUntil=millis()+300000;
  closeAfter=0;
  m.stop=false;
  m.portal=true;
  return true;
}

void wifiPortalClose() {
  auto &m=networks::net;
  if (!m.portal) return;
  m.stop=true;
  if (m.radio) return;
  if (m.job!=networks::None) m.finish(networks::Failed);
  portalServer.stop();
  portalDns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  memset(m.apKey,0,sizeof(m.apKey));
  memset(m.modules,0,sizeof(m.modules));
  m.qrSize=0;
  m.portal=m.stop=false;
}
static void portalTick(uint32_t now) {
  auto &m=networks::net;
  if ((int32_t)(now-m.portalUntil)>=0 || (m.stop && (!closeAfter || (int32_t)(now-closeAfter)>=0))) {
    wifiPortalClose();
    return;
  }
  if (!m.stop) portalServer.handleClient();
}
