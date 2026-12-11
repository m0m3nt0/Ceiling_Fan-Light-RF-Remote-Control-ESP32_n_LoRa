#pragma once

#include <Arduino.h>

// RSSI-envelope OOK pulse capture for learning a new OEM remote.
// Serial: "capture" / "capture on" / "capture off"
bool captureEnabled();
void captureSetEnabled(bool on);
void capturePoll();
