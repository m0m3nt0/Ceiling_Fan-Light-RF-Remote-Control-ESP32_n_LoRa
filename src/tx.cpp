#include "tx.h"

#include <RadioLib.h>
#include <SPI.h>

#include "pins.h"
#include "protocol.h"
#include "raw_pulses.h"

static SX1278 radio = new Module(PIN_LORA_NSS, PIN_LORA_DIO0, PIN_LORA_RST, -1);

// Queue is filled from the async web task and the loop task: guard with a spinlock.
static portMUX_TYPE g_queueMux = portMUX_INITIALIZER_UNLOCKED;
static bool g_txBusy = false;  // loop task only
static uint8_t g_pendingTx[4];
static uint8_t g_pendingHead = 0;
static uint8_t g_pendingTail = 0;
static uint8_t g_pendingCount = 0;
constexpr uint8_t QUEUE_LEN = sizeof(g_pendingTx) / sizeof(g_pendingTx[0]);

static bool beginRadioFsk() {
  return radio.beginFSK(433.92, 4.8, 5.0, 125.0, 17, 16) == RADIOLIB_ERR_NONE;
}

static bool prepareOokTxDirect() {
  if (!beginRadioFsk()) {
    Serial.println(F("TX beginFSK failed"));
    return false;
  }
  int16_t st = radio.setOOK(true);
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
  const bool ok = beginRadioFsk();  // verifies chip over SPI
  radio.standby();
  return ok;
}

void radioIdle() {
  dataPin(false);
  radio.standby();
  pinMode(PIN_LORA_DIO2, INPUT);
}

bool radioStartCaptureRx() {
  int16_t st = radio.beginFSK(433.92, 4.8, 5.0, 125.0, 10, 16);
  if (st != RADIOLIB_ERR_NONE) {
    Serial.print(F("capture beginFSK "));
    Serial.println(st);
    return false;
  }
  st = radio.setOOK(true);
  if (st != RADIOLIB_ERR_NONE) {
    Serial.print(F("capture setOOK "));
    Serial.println(st);
    return false;
  }
  radio.setDataShapingOOK(0);
  radio.setEncoding(RADIOLIB_ENCODING_NRZ);
  radio.receiveDirect();
  st = radio.startReceive();
  if (st != RADIOLIB_ERR_NONE) {
    Serial.print(F("capture startReceive "));
    Serial.println(st);
  }
  pinMode(PIN_LORA_DIO2, INPUT);
  return true;
}

int16_t radioRssiDbm() { return (int16_t)radio.getRSSI(false, true); }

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

  // Burst must be contiguous: if another task preempts us between repeats, the
  // fan sees a released button then a new press and toggles twice (2 beeps).
  // ponytail: ISRs can still add µs jitter; wrap txRaw in a critical section if that ever matters.
  const UBaseType_t prio = uxTaskPriorityGet(NULL);
  vTaskPrioritySet(NULL, configMAX_PRIORITIES - 1);
  const RawCapture &raw = RAW_BY_BUTTON[index0];
  for (uint8_t r = 0; r < TX_REPEATS; r++) {
    txRaw(raw.pulses, raw.len);
    delayMicroseconds(TE_GAP_US);
  }
  vTaskPrioritySet(NULL, prio);

  radioIdle();
  Serial.println(F("TX done"));
  g_txBusy = false;
  return true;
}

bool requestTransmit(uint8_t index0) {
  if (index0 >= REMOTE_COMMAND_COUNT) {
    return false;
  }
  bool ok = false;
  portENTER_CRITICAL(&g_queueMux);
  if (g_pendingCount < QUEUE_LEN) {
    g_pendingTx[g_pendingTail] = index0;
    g_pendingTail = (uint8_t)((g_pendingTail + 1) % QUEUE_LEN);
    g_pendingCount++;
    ok = true;
  }
  portEXIT_CRITICAL(&g_queueMux);
  return ok;
}

void serviceTxQueue() {
  if (g_txBusy) {
    return;
  }
  uint8_t id = 0;
  bool have = false;
  portENTER_CRITICAL(&g_queueMux);
  if (g_pendingCount > 0) {
    id = g_pendingTx[g_pendingHead];
    g_pendingHead = (uint8_t)((g_pendingHead + 1) % QUEUE_LEN);
    g_pendingCount--;
    have = true;
  }
  portEXIT_CRITICAL(&g_queueMux);
  if (have) {
    transmitButton(id);
  }
}
