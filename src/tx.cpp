#include "tx.h"

#include <RadioLib.h>
#include <SPI.h>

#include "pins.h"
#include "protocol.h"
#include "raw_pulses.h"

static SX1278 radio = new Module(PIN_LORA_NSS, PIN_LORA_DIO0, PIN_LORA_RST, -1);

static volatile bool g_txBusy = false;
static volatile int8_t g_pendingTx[4];
static volatile uint8_t g_pendingHead = 0;
static volatile uint8_t g_pendingTail = 0;
static volatile uint8_t g_pendingCount = 0;

static bool prepareOokTxDirect() {
  int16_t st = radio.standby();
  st = radio.beginFSK(433.92, 4.8, 5.0, 125.0, 17, 16);
  if (st != RADIOLIB_ERR_NONE) {
    Serial.print(F("TX beginFSK "));
    Serial.println(st);
    return false;
  }
  st = radio.setOOK(true);
  if (st != RADIOLIB_ERR_NONE) {
    return false;
  }
  radio.setDataShapingOOK(0);
  radio.setEncoding(RADIOLIB_ENCODING_NRZ);
  radio.setOutputPower(17);
  radio.setCurrentLimit(100);

  pinMode(PIN_LORA_DIO2, OUTPUT);
  digitalWrite(PIN_LORA_DIO2, LOW);

  st = radio.transmitDirect();
  if (st != RADIOLIB_ERR_NONE) {
    Serial.print(F("transmitDirect "));
    Serial.println(st);
    return false;
  }
  delay(2);
  return true;
}

static void dataPin(bool mark) {
  if (mark) {
    GPIO.out_w1ts = (1u << PIN_LORA_DIO2);
  } else {
    GPIO.out_w1tc = (1u << PIN_LORA_DIO2);
  }
}

static void txRaw(const int16_t *pulses, size_t len) {
  for (size_t i = 0; i < len; i++) {
    const bool mark = pulses[i] > 0;
    const uint32_t us = (uint32_t)(pulses[i] > 0 ? pulses[i] : -pulses[i]);
    dataPin(mark);
    delayMicroseconds(us);
  }
  dataPin(false);
}

bool radioBegin() {
  SPI.begin(PIN_LORA_SCK, PIN_LORA_MISO, PIN_LORA_MOSI);
  pinMode(PIN_LORA_DIO2, INPUT);
  radio.standby();
  return true;
}

void radioIdle() {
  dataPin(false);
  radio.standby();
  pinMode(PIN_LORA_DIO2, INPUT);
}

bool txBusy() { return g_txBusy; }

bool transmitButton(uint8_t index0) {
  if (index0 >= REMOTE_COMMAND_COUNT || index0 >= RAW_BY_BUTTON_COUNT) {
    return false;
  }
  if (g_txBusy) {
    return false;
  }
  g_txBusy = true;

  char frame[30];
  buildFrameBits(REMOTE_COMMANDS[index0].cmd9, frame, false);

  Serial.print(F("TX "));
  Serial.print(REMOTE_COMMANDS[index0].name);
  Serial.print(F(" bits="));
  Serial.print(frame);
  Serial.println(F(" style=dio2raw"));

  if (!prepareOokTxDirect()) {
    Serial.println(F("FAIL prepare TX"));
    radioIdle();
    g_txBusy = false;
    return false;
  }

  const RawCapture &raw = RAW_BY_BUTTON[index0];
  for (uint8_t r = 0; r < TX_REPEATS; r++) {
    txRaw(raw.pulses, raw.len);
    delayMicroseconds(TE_GAP_US);
    yield();
  }

  radioIdle();
  Serial.println(F("TX done"));
  g_txBusy = false;
  return true;
}

bool requestTransmit(uint8_t index0) {
  if (index0 >= REMOTE_COMMAND_COUNT) {
    return false;
  }
  if (g_pendingCount >= sizeof(g_pendingTx) / sizeof(g_pendingTx[0])) {
    return false;
  }
  g_pendingTx[g_pendingTail] = (int8_t)index0;
  g_pendingTail = (uint8_t)((g_pendingTail + 1) %
                             (sizeof(g_pendingTx) / sizeof(g_pendingTx[0])));
  g_pendingCount++;
  return true;
}

void serviceTxQueue() {
  if (g_txBusy || g_pendingCount == 0) {
    return;
  }
  const uint8_t id = (uint8_t)g_pendingTx[g_pendingHead];
  g_pendingHead = (uint8_t)((g_pendingHead + 1) %
                            (sizeof(g_pendingTx) / sizeof(g_pendingTx[0])));
  g_pendingCount--;
  transmitButton(id);
}
