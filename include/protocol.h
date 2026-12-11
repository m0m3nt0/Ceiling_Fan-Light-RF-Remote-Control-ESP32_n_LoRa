#pragma once

#include <Arduino.h>

// PWM OOK timings (µs) — matched to captures (~400 / ~1120)
constexpr uint16_t TE_SHORT_US = 400;
constexpr uint16_t TE_LONG_US = 1200;
constexpr uint16_t TE_GAP_US = 6000;
constexpr uint8_t TX_REPEATS = 15;

constexpr char DEVICE_ID[] = "11010110011010110000";

struct RemoteCommand {
  const char *name;
  const char *cmd9;  // 9-bit command after device ID
};

// Indexed 1..14 to match user button list
constexpr RemoteCommand REMOTE_COMMANDS[] = {
    {"fan_on_off", "110010001"},
    {"fan_speed_1", "111101000"},
    {"fan_speed_2", "111001000"},
    {"fan_speed_3", "110101001"},
    {"fan_speed_4", "110001001"},
    {"fan_speed_5", "101101010"},
    {"fan_speed_6", "101001010"},
    {"light_on_off", "010110101"},
    {"timer_1h", "010010101"},
    {"timer_2h", "000110111"},
    {"timer_4h", "001110110"},
    {"timer_8h", "101010010"},
    {"breeze", "100001011"},
    {"switch_directions", "100101011"},
};

constexpr size_t REMOTE_COMMAND_COUNT =
    sizeof(REMOTE_COMMANDS) / sizeof(REMOTE_COMMANDS[0]);

inline void buildFrameBits(const char *cmd9, char out29[30], bool invert = false) {
  for (size_t i = 0; i < 20; i++) {
    char b = DEVICE_ID[i];
    out29[i] = invert ? (char)(b == '1' ? '0' : '1') : b;
  }
  for (size_t i = 0; i < 9; i++) {
    char b = cmd9[i];
    out29[20 + i] = invert ? (char)(b == '1' ? '0' : '1') : b;
  }
  out29[29] = '\0';
}
