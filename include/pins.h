#pragma once

// ESP32 DevKitC / DOIT DevKit V1 ↔ Ai-Thinker Ra-01 (SX1278)

#define PIN_LORA_SCK   18
#define PIN_LORA_MISO  19
#define PIN_LORA_MOSI  23
#define PIN_LORA_NSS    5
#define PIN_LORA_RST   14
#define PIN_LORA_DIO0  26
#define PIN_LORA_DIO2  27  // required for TX: solder Ra-01 module pin 7 (DIO2) → GPIO27

// Dry-contact switches → GND (INPUT_PULLUP; closed = LOW). Edge → RF toggle.
#define PIN_SW_FAN     32
#define PIN_SW_LIGHT   33

