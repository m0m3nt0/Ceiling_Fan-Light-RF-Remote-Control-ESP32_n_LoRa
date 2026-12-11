#include "capture.h"

#include "tx.h"

namespace {

constexpr size_t PULSE_BUF_SIZE = 1024;
constexpr uint32_t REPEAT_GAP_US = 4500;
constexpr uint32_t MIN_PULSE_US = 80;
constexpr uint32_t STATUS_PRINT_MS = 2000;

bool g_enabled = false;
int16_t g_thresholdDbm = -90;

uint32_t g_pulseBuf[PULSE_BUF_SIZE];
size_t g_pulseWrite = 0;
bool g_armed = false;
bool g_lastOn = false;
uint32_t g_lastEdgeUs = 0;

void dumpPulses(const uint32_t *pulse, size_t count, bool levelAfterLastHigh) {
  Serial.println(F("--- capture ---"));
  if (count < 3) {
    Serial.println(F("(too short)"));
    Serial.println(F("--- end ---"));
    return;
  }
  const size_t last = count - 1;
  bool endedHigh = !levelAfterLastHigh;
  bool high = endedHigh;
  if ((last - 1) & 1U) {
    high = !high;
  }
  size_t printed = 0;
  for (size_t i = 1; i <= last; i++) {
    if (pulse[i] >= MIN_PULSE_US) {
      if (printed) {
        Serial.print(' ');
      }
      Serial.print(high ? '+' : '-');
      Serial.print(pulse[i]);
      printed++;
    }
    high = !high;
  }
  Serial.println();
  Serial.print(F("pulses="));
  Serial.println(printed);
  Serial.println(F("--- end ---"));
}

void calibrateThreshold() {
  int32_t sum = 0;
  for (int i = 0; i < 50; i++) {
    sum += radioRssiDbm();
    delay(5);
  }
  const int16_t noise = (int16_t)(sum / 50);
  g_thresholdDbm = (int16_t)(noise + 15);
  if (g_thresholdDbm > -60) {
    g_thresholdDbm = -60;
  }
  if (g_thresholdDbm < -100) {
    g_thresholdDbm = -100;
  }
  Serial.print(F("capture noise≈"));
  Serial.print(noise);
  Serial.print(F(" dBm thr="));
  Serial.println(g_thresholdDbm);
}

}  // namespace

bool captureEnabled() { return g_enabled; }

void captureSetEnabled(bool on) {
  if (on == g_enabled) {
    return;
  }
  g_enabled = on;
  g_armed = false;
  g_pulseWrite = 0;

  if (on) {
    Serial.println(F("CAPTURE ON — press OEM remote near the antenna"));
    Serial.println(F("Copy each --- capture --- block into captures/NN_name.txt"));
    Serial.println(F("Prefer frames with pulses≈59. Type 'capture off' when done."));
    if (!radioStartCaptureRx()) {
      Serial.println(F("CAPTURE RX failed"));
      g_enabled = false;
      return;
    }
    calibrateThreshold();
  } else {
    Serial.println(F("CAPTURE OFF — back to TX-ready idle"));
    radioIdle();
  }
}

void capturePoll() {
  if (!g_enabled) {
    return;
  }

  static uint32_t lastStatusMs = 0;
  const uint32_t now = micros();
  const int16_t rssi = radioRssiDbm();
  const bool on = rssi >= g_thresholdDbm;

  if (!g_armed) {
    if (on) {
      g_armed = true;
      g_lastOn = true;
      g_pulseWrite = 0;
      g_lastEdgeUs = now;
      g_pulseBuf[g_pulseWrite++] = 0;
    }
  } else if (on != g_lastOn) {
    if (g_pulseWrite < PULSE_BUF_SIZE) {
      g_pulseBuf[g_pulseWrite++] = now - g_lastEdgeUs;
    }
    g_lastEdgeUs = now;
    g_lastOn = on;
  }

  if (g_armed) {
    const uint32_t idle = now - g_lastEdgeUs;
    if (!on && idle >= REPEAT_GAP_US && g_pulseWrite >= 16) {
      dumpPulses(g_pulseBuf, g_pulseWrite, g_lastOn);
      g_pulseWrite = 0;
      g_armed = false;
    }
  }

  if (millis() - lastStatusMs >= STATUS_PRINT_MS) {
    lastStatusMs = millis();
    Serial.print(F("RSSI "));
    Serial.print(rssi);
    Serial.print(F(" dBm "));
    Serial.println(on ? F("ON") : F("idle"));
  }
}
