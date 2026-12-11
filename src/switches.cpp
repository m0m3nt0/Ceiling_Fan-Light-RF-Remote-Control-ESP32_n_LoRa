#include "switches.h"

#include "pins.h"
#include "tx.h"
#include "wifi_mgr.h"

// Solo edge: wait SYNC_PAIR_MS; if other doesn't join → TX that switch.
// Both edges within SYNC_PAIR_MS = one sync pair:
//   1st → delay SYNC_RF_DELAY_MS, then TX both
//   2nd → cancel pending RF (on then off → nothing)
//   3rd → Wi‑Fi reset
constexpr uint32_t DEBOUNCE_MS = 50;
constexpr uint32_t SYNC_PAIR_MS = 50;
constexpr uint32_t SYNC_RF_DELAY_MS = 250;
constexpr uint32_t GESTURE_WINDOW_MS = 6000;
constexpr uint8_t RESET_SYNC_PAIRS = 3;

struct SwitchInput {
  uint8_t pin;
  uint8_t buttonIndex0;
  bool stable;  // true = open (HIGH)
  bool lastRaw;
  uint32_t lastChangeMs;
  uint32_t lastEdgeMs;
  bool soloPending;
  uint32_t soloFireMs;
};

static SwitchInput g_sw[] = {
    {PIN_SW_FAN, 0, true, true, 0, 0, false, 0},
    {PIN_SW_LIGHT, 7, true, true, 0, 0, false, 0},
};

static uint8_t g_syncCount = 0;
static uint32_t g_lastSyncMs = 0;
static bool g_syncTxPending = false;
static uint32_t g_syncTxFireMs = 0;

static void cancelSoloPending() {
  for (auto &s : g_sw) {
    s.soloPending = false;
  }
}

static void expireGestureIfNeeded(uint32_t now) {
  if (g_syncCount > 0 && (now - g_lastSyncMs) > GESTURE_WINDOW_MS) {
    g_syncCount = 0;
    g_syncTxPending = false;
  }
}

static void onSyncPair(uint32_t now) {
  expireGestureIfNeeded(now);

  g_syncCount++;
  g_lastSyncMs = now;
  cancelSoloPending();

  Serial.print(F("sync pair #"));
  Serial.println(g_syncCount);

  if (g_syncCount == 1) {
    g_syncTxPending = true;
    g_syncTxFireMs = now + SYNC_RF_DELAY_MS;
  } else if (g_syncCount == 2) {
    g_syncTxPending = false;
    Serial.println(F("sync pair ×2 — RF cancelled"));
  } else if (g_syncCount >= RESET_SYNC_PAIRS) {
    Serial.println(F("sync pair ×3 — WiFi reset"));
    wifiMgrClearAndReboot();
  }
}

static void servicePending(uint32_t now) {
  expireGestureIfNeeded(now);

  if (g_syncTxPending && now >= g_syncTxFireMs) {
    g_syncTxPending = false;
    g_syncCount = 0;
    Serial.println(F("sync pair ×1 settled — TX fan + light"));
    requestTransmit(g_sw[0].buttonIndex0);
    requestTransmit(g_sw[1].buttonIndex0);
  }

  for (auto &s : g_sw) {
    if (!s.soloPending || now < s.soloFireMs) {
      continue;
    }
    s.soloPending = false;

    const SwitchInput &other = (&s == &g_sw[0]) ? g_sw[1] : g_sw[0];
    if (other.lastEdgeMs != 0) {
      const uint32_t dt = (s.lastEdgeMs > other.lastEdgeMs)
                              ? (s.lastEdgeMs - other.lastEdgeMs)
                              : (other.lastEdgeMs - s.lastEdgeMs);
      if (dt <= SYNC_PAIR_MS) {
        continue;
      }
    }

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
  }
  g_syncCount = 0;
  g_lastSyncMs = 0;
  g_syncTxPending = false;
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
    if (raw != s.stable && (now - s.lastChangeMs) >= DEBOUNCE_MS) {
      s.stable = raw;
      s.lastEdgeMs = now;
      Serial.print(F("switch GPIO"));
      Serial.print(s.pin);
      Serial.print(F(" -> "));
      Serial.println(raw ? F("OPEN") : F("CLOSED"));

      const SwitchInput &other = g_sw[1 - i];
      const bool synced =
          other.lastEdgeMs != 0 && (now - other.lastEdgeMs) <= SYNC_PAIR_MS;

      if (synced) {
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
