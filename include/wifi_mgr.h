#pragma once

#include <Arduino.h>

#if __has_include("secrets.h")
#include "secrets.h"
#else
// Public default when secrets.h is absent (clone without local secrets).
#ifndef WIFI_AP_PASS
#define WIFI_AP_PASS "changeme"
#endif
#endif

constexpr const char *WIFI_HOSTNAME_DEFAULT = "FanLight";
#ifndef WIFI_AP_PASS
#define WIFI_AP_PASS "changeme"
#endif

enum class WifiMode : uint8_t { SoftAP, Station };

void wifiMgrBegin();
WifiMode wifiMgrMode();
bool wifiMgrHasCredentials();
String wifiMgrConfiguredSsid();
String wifiMgrIp();
String wifiMgrHostname();
const char *wifiMgrApPassword();

// Persist hostname and optional Wi‑Fi (empty ssid = hostname only), then reboot.
bool wifiMgrSaveConfig(const String &ssid, const String &pass, const String &hostname);
void wifiMgrClearAndReboot();
