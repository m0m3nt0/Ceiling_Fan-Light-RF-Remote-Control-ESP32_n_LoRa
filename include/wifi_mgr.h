#pragma once

#include <Arduino.h>

#if __has_include("secrets.h")
#include "secrets.h"
#endif

#ifndef WIFI_AP_PASS
// Public default when secrets.h is absent (clone without local secrets).
#warning "WIFI_AP_PASS not set: SoftAP uses public default 'changeme' (copy include/secrets.h.example to include/secrets.h)"
#define WIFI_AP_PASS "changeme"
#endif

constexpr const char *WIFI_HOSTNAME_DEFAULT = "FanLight";

enum class WifiMode : uint8_t { SoftAP, Station };

void wifiMgrBegin();
WifiMode wifiMgrMode();
bool wifiMgrHasCredentials();
String wifiMgrConfiguredSsid();
String wifiMgrIp();
String wifiMgrHostname();
bool wifiMgrValidHostname(const String &name);

// Persist hostname and optional Wi‑Fi (empty ssid = hostname only), then reboot.
bool wifiMgrSaveConfig(const String &ssid, const String &pass, const String &hostname);
void wifiMgrClearAndReboot();
