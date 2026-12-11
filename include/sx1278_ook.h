#pragma once

#include <Arduino.h>
#include <SPI.h>
#include <string.h>
#include "pins.h"

// SX1278 OOK: RX via RSSI envelope; TX via packet-mode FIFO chips (no DIO2).

namespace sx1278 {

constexpr uint8_t REG_FIFO = 0x00;
constexpr uint8_t REG_OP_MODE = 0x01;
constexpr uint8_t REG_BITRATE_MSB = 0x02;
constexpr uint8_t REG_BITRATE_LSB = 0x03;
constexpr uint8_t REG_FRF_MSB = 0x06;
constexpr uint8_t REG_FRF_MID = 0x07;
constexpr uint8_t REG_FRF_LSB = 0x08;
constexpr uint8_t REG_PA_CONFIG = 0x09;
constexpr uint8_t REG_PA_RAMP = 0x0A;
constexpr uint8_t REG_LNA = 0x0C;
constexpr uint8_t REG_RX_CONFIG = 0x0D;
constexpr uint8_t REG_RX_BW = 0x12;
constexpr uint8_t REG_OOK_PEAK = 0x14;
constexpr uint8_t REG_OOK_FIX = 0x15;
constexpr uint8_t REG_OOK_AVG = 0x16;
constexpr uint8_t REG_PREAMBLE_MSB = 0x25;
constexpr uint8_t REG_PREAMBLE_LSB = 0x26;
constexpr uint8_t REG_SYNC_CONFIG = 0x27;
constexpr uint8_t REG_PACKET_CONFIG_1 = 0x30;
constexpr uint8_t REG_PACKET_CONFIG_2 = 0x31;
constexpr uint8_t REG_PAYLOAD_LENGTH = 0x32;
constexpr uint8_t REG_FIFO_THRESH = 0x35;
constexpr uint8_t REG_IRQ_FLAGS_1 = 0x3E;
constexpr uint8_t REG_IRQ_FLAGS_2 = 0x3F;
constexpr uint8_t REG_DIO_MAPPING_1 = 0x40;
constexpr uint8_t REG_DIO_MAPPING_2 = 0x41;
constexpr uint8_t REG_VERSION = 0x42;
constexpr uint8_t REG_RSSI_VALUE = 0x11;

constexpr uint8_t OPMODE_MODULATION_OOK = 0x20;
constexpr uint8_t OPMODE_LOW_FREQ_ON = 0x08;
constexpr uint8_t MODE_SLEEP = 0x00;
constexpr uint8_t MODE_STDBY = 0x01;
constexpr uint8_t MODE_TX = 0x03;
constexpr uint8_t MODE_FSRX = 0x04;
constexpr uint8_t MODE_RX = 0x05;

constexpr uint8_t IRQ1_MODE_READY = 0x80;
constexpr uint8_t IRQ2_PACKET_SENT = 0x08;
constexpr uint8_t PACKET_CONFIG2_DATA_MODE = 0x40;

constexpr uint32_t FREQ_HZ = 433920000UL;
constexpr uint32_t FXOSC = 32000000UL;

// Chip period ≈ 360 µs → bitrate ≈ 2778 bps → FR = FXOSC/bitrate ≈ 11519
constexpr uint16_t OOK_CHIP_BITRATE_REG = 11519;  // 0x2CFF

constexpr uint8_t PA_CONFIG_TX = 0x8F;  // PA_BOOST ~17 dBm

inline uint8_t lastOpMode = 0;

inline void writeReg(uint8_t reg, uint8_t value) {
  digitalWrite(PIN_LORA_NSS, LOW);
  SPI.transfer(reg | 0x80);
  SPI.transfer(value);
  digitalWrite(PIN_LORA_NSS, HIGH);
}

inline uint8_t readReg(uint8_t reg) {
  digitalWrite(PIN_LORA_NSS, LOW);
  SPI.transfer(reg & 0x7F);
  uint8_t value = SPI.transfer(0x00);
  digitalWrite(PIN_LORA_NSS, HIGH);
  return value;
}

inline void writeFifo(const uint8_t *data, size_t len) {
  digitalWrite(PIN_LORA_NSS, LOW);
  SPI.transfer(REG_FIFO | 0x80);
  for (size_t i = 0; i < len; i++) {
    SPI.transfer(data[i]);
  }
  digitalWrite(PIN_LORA_NSS, HIGH);
}

inline bool waitModeReadyUs(uint32_t timeoutUs = 5000) {
  const uint32_t start = micros();
  while ((micros() - start) < timeoutUs) {
    if (readReg(REG_IRQ_FLAGS_1) & IRQ1_MODE_READY) {
      return true;
    }
  }
  return false;
}

inline void setMode(uint8_t mode) {
  writeReg(REG_OP_MODE, OPMODE_MODULATION_OOK | OPMODE_LOW_FREQ_ON | (mode & 0x07));
  waitModeReadyUs(10000);
  lastOpMode = readReg(REG_OP_MODE);
}

inline void hardReset() {
  pinMode(PIN_LORA_RST, OUTPUT);
  digitalWrite(PIN_LORA_RST, LOW);
  delay(10);
  digitalWrite(PIN_LORA_RST, HIGH);
  delay(10);
}

inline void setFrequency(uint32_t hz) {
  const uint32_t frf = (uint32_t)((((uint64_t)hz << 19) + (FXOSC / 2)) / FXOSC);
  writeReg(REG_FRF_MSB, (frf >> 16) & 0xFF);
  writeReg(REG_FRF_MID, (frf >> 8) & 0xFF);
  writeReg(REG_FRF_LSB, frf & 0xFF);
}

inline void setContinuousMode() {
  uint8_t pc2 = readReg(REG_PACKET_CONFIG_2);
  writeReg(REG_PACKET_CONFIG_2, (uint8_t)(pc2 & ~PACKET_CONFIG2_DATA_MODE));
}

inline void setPacketMode() {
  uint8_t pc2 = readReg(REG_PACKET_CONFIG_2);
  writeReg(REG_PACKET_CONFIG_2, (uint8_t)(pc2 | PACKET_CONFIG2_DATA_MODE));
}

inline uint8_t begin() {
  pinMode(PIN_LORA_NSS, OUTPUT);
  digitalWrite(PIN_LORA_NSS, HIGH);

  SPI.begin(PIN_LORA_SCK, PIN_LORA_MISO, PIN_LORA_MOSI, -1);
  SPI.beginTransaction(SPISettings(8000000, MSBFIRST, SPI_MODE0));

  hardReset();
  writeReg(REG_OP_MODE, MODE_SLEEP);
  delay(10);
  writeReg(REG_OP_MODE, OPMODE_MODULATION_OOK | OPMODE_LOW_FREQ_ON | MODE_SLEEP);
  delay(10);
  return readReg(REG_VERSION);
}

inline bool startOokContinuousRx() {
  setMode(MODE_SLEEP);
  setFrequency(FREQ_HZ);

  writeReg(REG_BITRATE_MSB, 0x1A);
  writeReg(REG_BITRATE_LSB, 0x0B);
  writeReg(REG_RX_BW, 0x02);
  writeReg(REG_LNA, 0x23);
  writeReg(REG_OOK_PEAK, 0x08);
  writeReg(REG_OOK_FIX, 0x0C);
  writeReg(REG_OOK_AVG, 0x80);
  writeReg(0x1F, 0x00);
  writeReg(REG_RX_CONFIG, 0x09);
  setContinuousMode();
  writeReg(REG_SYNC_CONFIG, 0x00);
  writeReg(REG_DIO_MAPPING_1, 0x00);
  writeReg(REG_DIO_MAPPING_2, 0x00);
  writeReg(REG_PA_CONFIG, 0x00);

  setMode(MODE_STDBY);
  writeReg(REG_OP_MODE, OPMODE_MODULATION_OOK | OPMODE_LOW_FREQ_ON | MODE_RX);
  const uint32_t start = millis();
  while ((millis() - start) < 250) {
    lastOpMode = readReg(REG_OP_MODE);
    if ((lastOpMode & 0x07) == MODE_RX) {
      return true;
    }
    if ((lastOpMode & 0x07) == MODE_FSRX) {
      writeReg(REG_RX_CONFIG, 0x29);
      writeReg(REG_RX_CONFIG, 0x09);
    }
    delay(2);
  }
  lastOpMode = readReg(REG_OP_MODE);
  return (lastOpMode & 0x07) == MODE_RX;
}

inline void standby() {
  setMode(MODE_STDBY);
  writeReg(REG_PA_CONFIG, 0x00);
}

// Encode 29 PWM bits into OOK chips (MSB first).
// normal: 1→1110 (L-S), 0→1000 (S-L)
// swapSymbol: 1→1000, 0→1110
inline size_t encodePwmToChips(const char *bits29, uint8_t *out, size_t maxLen,
                               bool swapSymbol = false) {
  memset(out, 0, maxLen);
  size_t bitCount = 0;
  auto push = [&](uint8_t one) {
    const size_t byte = bitCount / 8;
    const size_t bit = 7 - (bitCount % 8);
    if (byte < maxLen && one) {
      out[byte] = (uint8_t)(out[byte] | (1u << bit));
    }
    bitCount++;
  };

  for (uint8_t i = 0; i < 29; i++) {
    const bool one = (bits29[i] == '1') ^ swapSymbol;
    if (one) {
      push(1);
      push(1);
      push(1);
      push(0);
    } else {
      push(1);
      push(0);
      push(0);
      push(0);
    }
  }
  while (bitCount % 8) {
    push(0);
  }
  return (bitCount + 7) / 8;
}

// Continuous-mode OOK TX using DIO2 as DATA (GPIO PIN_LORA_DIO2).
inline void prepareContinuousTx() {
  setMode(MODE_SLEEP);
  setFrequency(FREQ_HZ);

  // Async OOK: BitSync OFF (bit5), peak thresh type ignored for TX
  writeReg(REG_OOK_PEAK, 0x00);
  writeReg(REG_BITRATE_MSB, (uint8_t)(OOK_CHIP_BITRATE_REG >> 8));
  writeReg(REG_BITRATE_LSB, (uint8_t)(OOK_CHIP_BITRATE_REG & 0xFF));
  writeReg(REG_PA_RAMP, 0x05);  // 10 µs
  writeReg(REG_PA_CONFIG, PA_CONFIG_TX);
  writeReg(REG_SYNC_CONFIG, 0x00);
  writeReg(REG_PREAMBLE_MSB, 0x00);
  writeReg(REG_PREAMBLE_LSB, 0x00);

  setContinuousMode();
  writeReg(REG_DIO_MAPPING_1, 0x00);  // DIO2 = Data in continuous mode

  pinMode(PIN_LORA_DIO2, OUTPUT);
  digitalWrite(PIN_LORA_DIO2, LOW);

  setMode(MODE_STDBY);
  delay(1);
  setMode(MODE_TX);
  delay(2);  // let PA settle before first edge
}

inline void continuousData(bool mark) {
  // Faster than digitalWrite on ESP32 Arduino
  if (mark) {
    GPIO.out_w1ts = (1u << PIN_LORA_DIO2);
  } else {
    GPIO.out_w1tc = (1u << PIN_LORA_DIO2);
  }
}

// Mode-switch OOK (no DIO2): TX = carrier, STDBY = off.
inline void prepareModeSwitchTx() {
  setMode(MODE_STDBY);
  setFrequency(FREQ_HZ);
  setContinuousMode();
  writeReg(REG_PA_RAMP, 0x05);  // 10 µs — sharper edges
  writeReg(REG_PA_CONFIG, PA_CONFIG_TX);
  writeReg(REG_DIO_MAPPING_1, 0x00);
}

inline void modeSwitchCarrier(bool on) {
  if (on) {
    writeReg(REG_PA_CONFIG, PA_CONFIG_TX);
    writeReg(REG_OP_MODE, OPMODE_MODULATION_OOK | OPMODE_LOW_FREQ_ON | MODE_TX);
  } else {
    writeReg(REG_OP_MODE, OPMODE_MODULATION_OOK | OPMODE_LOW_FREQ_ON | MODE_STDBY);
  }
}

// One OOK packet TX from FIFO (no DIO2). Returns false on timeout.
inline bool transmitOokChips(const uint8_t *data, uint8_t len) {
  setMode(MODE_STDBY);
  setFrequency(FREQ_HZ);

  writeReg(REG_BITRATE_MSB, (uint8_t)(OOK_CHIP_BITRATE_REG >> 8));
  writeReg(REG_BITRATE_LSB, (uint8_t)(OOK_CHIP_BITRATE_REG & 0xFF));
  writeReg(REG_PA_RAMP, 0x09);
  writeReg(REG_PA_CONFIG, PA_CONFIG_TX);

  // Packet mode, fixed length, no CRC, no DC-free whitening
  setPacketMode();
  writeReg(REG_PACKET_CONFIG_1, 0x00);
  writeReg(REG_PAYLOAD_LENGTH, len);
  writeReg(REG_PREAMBLE_MSB, 0x00);
  writeReg(REG_PREAMBLE_LSB, 0x00);  // no preamble
  writeReg(REG_SYNC_CONFIG, 0x00);    // SyncOn=0
  writeReg(REG_FIFO_THRESH, 0x8F);   // TxStartCondition = FifoNotEmpty

  // Clear IRQs
  writeReg(REG_IRQ_FLAGS_1, 0xFF);
  writeReg(REG_IRQ_FLAGS_2, 0xFF);

  writeFifo(data, len);

  setMode(MODE_TX);

  const uint32_t start = millis();
  while ((millis() - start) < 500) {
    if (readReg(REG_IRQ_FLAGS_2) & IRQ2_PACKET_SENT) {
      setMode(MODE_STDBY);
      writeReg(REG_PA_CONFIG, 0x00);
      return true;
    }
    yield();
  }
  setMode(MODE_STDBY);
  writeReg(REG_PA_CONFIG, 0x00);
  return false;
}

inline int16_t readRssiDbm() {
  const uint8_t raw = readReg(REG_RSSI_VALUE);
  return (int16_t)(-(int)raw / 2);
}

}  // namespace sx1278
