#include <Arduino.h>

#include "capture.h"
#include "pins.h"
#include "protocol.h"
#include "switches.h"
#include "tx.h"
#include "web_ui.h"
#include "wifi_mgr.h"

void printHelp() {
  Serial.println(F("help | send <1-14|name> | capture [on|off] | wifi reset"));
  Serial.print(F("web: http://"));
  Serial.print(wifiMgrHostname());
  Serial.println(F(".local  (SoftAP IP http://192.168.4.1)"));
  for (size_t i = 0; i < REMOTE_COMMAND_COUNT; i++) {
    Serial.print(F(" "));
    Serial.print(i + 1);
    Serial.print(F(" "));
    Serial.println(REMOTE_COMMANDS[i].name);
  }
}

void handleSerialLine(String line) {
  line.trim();
  line.toLowerCase();
  if (!line.length()) {
    return;
  }
  if (line == "help" || line == "list" || line == "?") {
    printHelp();
    return;
  }
  if (line == "capture" || line == "capture on") {
    captureSetEnabled(true);
    return;
  }
  if (line == "capture off") {
    captureSetEnabled(false);
    return;
  }
  if (line == "wifi reset" || line == "wifi clear") {
    wifiMgrClearAndReboot();
    return;
  }
  if (line.startsWith("send ")) {
    String arg = line.substring(5);
    arg.trim();
    int sp = arg.indexOf(' ');
    if (sp > 0) {
      arg = arg.substring(0, sp);
    }
    bool digits = true;
    for (size_t i = 0; i < arg.length(); i++) {
      if (!isDigit(arg[i])) {
        digits = false;
        break;
      }
    }
    if (digits) {
      int n = arg.toInt();
      if (n >= 1 && n <= (int)REMOTE_COMMAND_COUNT) {
        if (captureEnabled()) {
          Serial.println(F("exit capture first (capture off)"));
          return;
        }
        if (!requestTransmit((uint8_t)(n - 1))) {
          Serial.println(F("TX busy"));
        }
        return;
      }
    }
    for (size_t i = 0; i < REMOTE_COMMAND_COUNT; i++) {
      if (arg == REMOTE_COMMANDS[i].name) {
        if (captureEnabled()) {
          Serial.println(F("exit capture first (capture off)"));
          return;
        }
        if (!requestTransmit((uint8_t)i)) {
          Serial.println(F("TX busy"));
        }
        return;
      }
    }
    Serial.println(F("unknown target"));
    return;
  }
  if (line.length() && isDigit(line[0])) {
    int n = line.toInt();
    if (n >= 1 && n <= (int)REMOTE_COMMAND_COUNT) {
      if (captureEnabled()) {
        Serial.println(F("exit capture first (capture off)"));
        return;
      }
      if (!requestTransmit((uint8_t)(n - 1))) {
        Serial.println(F("TX busy"));
      }
      return;
    }
  }
  Serial.println(F("unknown — help"));
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println(F("RF Fan/Light — WiFi + switches + dio2raw TX"));

  if (!radioBegin()) {
    Serial.println(F("radio init failed"));
  } else {
    Serial.println(F("radio idle @ 433.92 (dio2raw TX ready)"));
  }

  switchesBegin();
  wifiMgrBegin();
  webUiBegin();
  printHelp();
}

void loop() {
  static String serialBuf;
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (serialBuf.length()) {
        handleSerialLine(serialBuf);
        serialBuf = "";
      }
    } else {
      serialBuf += c;
      if (serialBuf.length() > 80) {
        serialBuf = "";
      }
    }
  }

  if (captureEnabled()) {
    capturePoll();
    return;
  }

  switchesPoll();
  serviceTxQueue();
  webUiLoop();
}
