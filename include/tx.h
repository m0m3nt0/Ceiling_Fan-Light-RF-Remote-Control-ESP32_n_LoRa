#pragma once

#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>

// Shared dio2raw TX for Serial, web UI, and wall switches.
bool radioBegin();
void radioIdle();
bool transmitButton(uint8_t index0);

// OOK RX helpers for Serial "capture" mode (RSSI envelope).
bool radioStartCaptureRx();
int16_t radioRssiDbm();

// Non-blocking queue (web / switches set; loop drains).
bool requestTransmit(uint8_t index0);
void serviceTxQueue();
