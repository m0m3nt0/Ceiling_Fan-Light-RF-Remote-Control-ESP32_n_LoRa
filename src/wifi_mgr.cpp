#include "wifi_mgr.h"

#include <ESPmDNS.h>
#include <Preferences.h>
#include <WiFi.h>

namespace {

Preferences prefs;
WifiMode g_mode = WifiMode::SoftAP;
String g_hostname = WIFI_HOSTNAME_DEFAULT;

bool isValidHostname(const String &name) {
  if (name.length() < 1 || name.length() > 31) {
    return false;
  }
  const char c0 = name[0];
  if (!((c0 >= 'A' && c0 <= 'Z') || (c0 >= 'a' && c0 <= 'z'))) {
    return false;
  }
  for (size_t i = 0; i < name.length(); i++) {
    const char c = name[i];
    const bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '-';
    if (!ok) {
      return false;
    }
  }
  if (name[name.length() - 1] == '-') {
    return false;
  }
  return true;
}

String loadHostname() {
  if (!prefs.begin("wifi", true)) {
    return WIFI_HOSTNAME_DEFAULT;
  }
  String h = prefs.getString("host", WIFI_HOSTNAME_DEFAULT);
  prefs.end();
  if (!isValidHostname(h)) {
    return WIFI_HOSTNAME_DEFAULT;
  }
  return h;
}

bool loadCreds(String &ssid, String &pass) {
  if (!prefs.begin("wifi", true)) {
    return false;
  }
  ssid = prefs.getString("ssid", "");
  pass = prefs.getString("pass", "");
  prefs.end();
  return ssid.length() > 0;
}

bool startMdns() {
  if (!MDNS.begin(g_hostname.c_str())) {
    Serial.println(F("mDNS failed"));
    return false;
  }
  MDNS.addService("http", "tcp", 80);
  Serial.print(F("mDNS http://"));
  Serial.print(g_hostname);
  Serial.println(F(".local"));
  return true;
}

void startSoftAp() {
  WiFi.mode(WIFI_AP);
  // SoftAP SSID = hostname so multiple units are distinguishable in setup mode
  WiFi.softAP(g_hostname.c_str(), WIFI_AP_PASS);
  delay(100);
  g_mode = WifiMode::SoftAP;
  Serial.print(F("SoftAP SSID="));
  Serial.print(g_hostname);
  Serial.print(F(" IP="));
  Serial.println(WiFi.softAPIP());
  Serial.println(F("Open http://192.168.4.1  (setup home Wi‑Fi there)"));
  startMdns();
}

bool tryStation(const String &ssid, const String &pass) {
  Serial.print(F("STA connecting to "));
  Serial.println(ssid);
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(g_hostname.c_str());
  WiFi.begin(ssid.c_str(), pass.c_str());

  const uint32_t deadline = millis() + 20000;
  while (WiFi.status() != WL_CONNECTED && millis() < deadline) {
    delay(250);
    Serial.print('.');
  }
  Serial.println();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println(F("STA failed — falling back to SoftAP"));
    WiFi.disconnect(true);
    return false;
  }

  g_mode = WifiMode::Station;
  Serial.print(F("STA OK IP="));
  Serial.println(WiFi.localIP());
  startMdns();
  return true;
}

}  // namespace

bool wifiMgrValidHostname(const String &name) { return isValidHostname(name); }

void wifiMgrBegin() {
  g_hostname = loadHostname();
  Serial.print(F("hostname="));
  Serial.println(g_hostname);
  Serial.println(F("SoftAP password from secrets.h (or public default)"));

  String ssid, pass;
  if (loadCreds(ssid, pass) && tryStation(ssid, pass)) {
    return;
  }
  startSoftAp();
}

WifiMode wifiMgrMode() { return g_mode; }

bool wifiMgrHasCredentials() {
  String ssid, pass;
  return loadCreds(ssid, pass);
}

String wifiMgrConfiguredSsid() {
  String ssid, pass;
  loadCreds(ssid, pass);
  return ssid;
}

String wifiMgrIp() {
  if (g_mode == WifiMode::Station) {
    return WiFi.localIP().toString();
  }
  return WiFi.softAPIP().toString();
}

String wifiMgrHostname() { return g_hostname; }

bool wifiMgrSaveConfig(const String &ssid, const String &pass,
                       const String &hostname) {
  String host = hostname;
  host.trim();
  if (!isValidHostname(host)) {
    Serial.println(F("invalid hostname"));
    return false;
  }

  String curSsid, curPass;
  loadCreds(curSsid, curPass);

  String newSsid = ssid;
  newSsid.trim();
  String newPass = pass;

  if (newSsid.length() == 0) {
    // Hostname-only update
    if (!prefs.begin("wifi", false)) {
      return false;
    }
    prefs.putString("host", host);
    prefs.end();
    Serial.print(F("hostname saved: "));
    Serial.println(host);
    Serial.println(F("Rebooting…"));
    delay(300);
    ESP.restart();
    return true;
  }

  if (newSsid.length() > 32) {
    return false;
  }
  // Keep previous password when SSID unchanged and pass left blank
  if (newPass.length() == 0 && newSsid == curSsid) {
    newPass = curPass;
  }

  if (!prefs.begin("wifi", false)) {
    return false;
  }
  prefs.putString("ssid", newSsid);
  prefs.putString("pass", newPass);
  prefs.putString("host", host);
  prefs.end();
  Serial.print(F("WiFi saved ssid="));
  Serial.print(newSsid);
  Serial.print(F(" host="));
  Serial.println(host);
  Serial.println(F("Rebooting…"));
  delay(300);
  ESP.restart();
  return true;
}

void wifiMgrClearAndReboot() {
  // Keep hostname; only drop home Wi‑Fi credentials
  if (prefs.begin("wifi", false)) {
    prefs.remove("ssid");
    prefs.remove("pass");
    prefs.end();
  }
  Serial.println(F("WiFi credentials cleared — SoftAP after reboot"));
  delay(300);
  ESP.restart();
}
