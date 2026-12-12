// Host test for wall-switch gestures. Run:
//   c++ -std=c++17 -Itest/stubs -Iinclude test/switches_host_test.cpp src/switches.cpp -o /tmp/sw && /tmp/sw
#include <cassert>
#include <cstdio>
#include <vector>

#include "Arduino.h"
#include "pins.h"
#include "switches.h"

uint32_t g_now = 1000;
int g_pin[64];
FakeSerial Serial;
std::vector<int> g_tx;
int g_resets = 0;
bool requestTransmit(uint8_t i) { g_tx.push_back(i); return true; }
void wifiMgrClearAndReboot() { g_resets++; }

static void run(uint32_t ms) {
  for (uint32_t i = 0; i < ms; i++) { g_now++; switchesPoll(); }
}
static void flip(int pin) { g_pin[pin] = !g_pin[pin]; }
static void reset() {
  g_tx.clear(); g_resets = 0;
  g_pin[PIN_SW_FAN] = g_pin[PIN_SW_LIGHT] = HIGH;
  switchesBegin(); run(2000);
}

int main() {
  // Solo fan flip → fan only.
  reset(); flip(PIN_SW_FAN); run(400);
  assert(g_tx == std::vector<int>({0}));

  // One-finger sweep (light 80ms after fan) → one pair → fan + light after settle.
  reset(); flip(PIN_SW_FAN); run(80); flip(PIN_SW_LIGHT); run(500);
  assert(g_tx.empty());
  run(1000);
  assert((g_tx == std::vector<int>({0, 7})) && g_resets == 0);

  // Two pairs ~0.6s apart (on, off) → nothing.
  reset(); flip(PIN_SW_FAN); flip(PIN_SW_LIGHT); run(600);
  flip(PIN_SW_LIGHT); run(30); flip(PIN_SW_FAN); run(2000);
  assert(g_tx.empty() && g_resets == 0);

  // Three pairs ~0.8s apart → Wi-Fi reset, no RF.
  reset();
  for (int k = 0; k < 3; k++) { flip(PIN_SW_FAN); run(20); flip(PIN_SW_LIGHT); run(800); }
  assert(g_resets == 1 && g_tx.empty());

  // Fan then light 1s apart → two solo toggles, no pair.
  reset(); flip(PIN_SW_FAN); run(1000); flip(PIN_SW_LIGHT); run(400);
  assert((g_tx == std::vector<int>({0, 7})) && g_resets == 0);

  // Contact chatter 200ms after the flip (after solo TX fired) → still one TX.
  reset(); flip(PIN_SW_FAN); run(200); flip(PIN_SW_FAN); run(60); flip(PIN_SW_FAN); run(1000);
  assert(g_tx == std::vector<int>({0}));

  // Real quick on/off (250ms) → both sent, second just delayed.
  reset(); flip(PIN_SW_FAN); run(250); flip(PIN_SW_FAN); run(1000);
  assert(g_tx == std::vector<int>({0, 0}));

  puts("switches: all ok");
}
