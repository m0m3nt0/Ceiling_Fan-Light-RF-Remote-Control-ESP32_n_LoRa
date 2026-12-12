#include "switches.h"

#include <Arduino.h>

#include "pins.h"
#include "tx.h"
#include "wifi_mgr.h"

// Solo edge: wait SYNC_PAIR_MS; if the other switch doesn't join → TX that switch.
// Both edges within SYNC_PAIR_MS = one sync pair (one finger across both rockers works).
// Each sync pair restarts a SYNC_SETTLE_MS timer; when it expires:
//   1 pair  → TX fan + light
//   2 pairs → nothing (on then off)
// RESET_SYNC_PAIRS-th pair → Wi‑Fi reset immediately.
constexpr uint32_t DEBOUNCE_MS = 50;
constexpr uint32_t SYNC_PAIR_MS = 150;
constexpr uint32_t SYNC_SETTLE_MS = 1000;
constexpr uint8_t RESET_SYNC_PAIRS = 3;
// After an accepted edge, hold that switch's next edge this long: late contact
// chatter settles back and is ignored; a real quick flip-back is only delayed.
constexpr uint32_t LOCKOUT_MS = 400;

struct SwitchInput {
  uint8_t pin;
  uint8_t buttonIndex0;
  bool stable;  // true = open (HIGH)
  bool lastRaw;
  uint32_t lastChangeMs;
  uint32_t lastEdgeMs;  // 0 = no unpaired edge
  bool soloPending;
  uint32_t soloFireMs;
  uint32_t acceptMs;  // last accepted edge
};

static SwitchInput g_sw[] = {
    {PIN_SW_FAN, 0, true, true, 0, 0, false, 0, 0},
    {PIN_SW_LIGHT, 7, true, true, 0, 0, false, 0, 0},
};

static uint8_t g_syncCount = 0;
static uint32_t g_syncSettleMs = 0;

// Wraparound-safe "now has reached t".
static bool reached(uint32_t now, uint32_t t) { return (int32_t)(now - t) >= 0; }

static void onSyncPair(uint32_t now) {
  for (auto &s : g_sw) {
    s.soloPending = false;
    s.lastEdgeMs = 0;  // consume both edges so neither pairs again
  }
  g_syncCount++;
  g_syncSettleMs = now + SYNC_SETTLE_MS;

  Serial.print(F("sync pair #"));
  Serial.println(g_syncCount);

  if (g_syncCount >= RESET_SYNC_PAIRS) {
    Serial.println(F("sync pair ×3 — WiFi reset"));
    wifiMgrClearAndReboot();
  }
}

static void servicePending(uint32_t now) {
  if (g_syncCount > 0 && reached(now, g_syncSettleMs)) {
    if (g_syncCount == 1) {
      Serial.println(F("sync pair ×1 settled — TX fan + light"));
      requestTransmit(g_sw[0].buttonIndex0);
      requestTransmit(g_sw[1].buttonIndex0);
    } else {
      Serial.println(F("sync pair ×2 settled — no RF"));
    }
    g_syncCount = 0;
  }

  for (auto &s : g_sw) {
    if (!s.soloPending || !reached(now, s.soloFireMs)) {
      continue;
    }
    s.soloPending = false;
    if (!requestTransmit(s.buttonIndex0)) {
      Serial.println(F("switch TX busy — dropped"));
    }
  }
}

void switchesBegin() {
  for (auto &s : g_sw) {
    pinMode(s.pin, INPUT_PULLUP);
    const bool raw = digitalRead(s.pin) == HIGH;
    s.stable = raw;
    s.lastRaw = raw;
    s.lastChangeMs = millis();
    s.lastEdgeMs = 0;
    s.soloPending = false;
    s.soloFireMs = 0;
    s.acceptMs = s.lastChangeMs - LOCKOUT_MS;
  }
  g_syncCount = 0;
}

void switchesPoll() {
  const uint32_t now = millis();

  for (size_t i = 0; i < 2; i++) {
    SwitchInput &s = g_sw[i];
    const bool raw = digitalRead(s.pin) == HIGH;
    if (raw != s.lastRaw) {
      s.lastRaw = raw;
      s.lastChangeMs = now;
    }
    if (raw != s.stable && (now - s.lastChangeMs) >= DEBOUNCE_MS &&
        (now - s.acceptMs) >= LOCKOUT_MS) {
      s.stable = raw;
      s.acceptMs = now;
      s.lastEdgeMs = now ? now : 1;
      Serial.print(F("switch GPIO"));
      Serial.print(s.pin);
      Serial.print(F(" -> "));
      Serial.println(raw ? F("OPEN") : F("CLOSED"));

      const SwitchInput &other = g_sw[1 - i];
      if (other.lastEdgeMs != 0 && (now - other.lastEdgeMs) <= SYNC_PAIR_MS) {
        onSyncPair(now);
      } else {
        s.soloPending = true;
        s.soloFireMs = now + SYNC_PAIR_MS;
      }
    }
  }

  servicePending(now);
}

bool switchFanClosed() { return !g_sw[0].stable; }

bool switchLightClosed() { return !g_sw[1].stable; }
