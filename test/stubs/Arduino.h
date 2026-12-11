#pragma once
// Minimal host stubs so src/switches.cpp compiles off-target.
#include <cstddef>
#include <cstdint>
#define HIGH 1
#define LOW 0
#define INPUT_PULLUP 2
#define F(s) s
extern uint32_t g_now;
extern int g_pin[64];
inline uint32_t millis() { return g_now; }
inline int digitalRead(uint8_t p) { return g_pin[p]; }
inline void pinMode(uint8_t, uint8_t) {}
struct FakeSerial {
  template <class T> void print(T) {}
  template <class T> void println(T) {}
};
extern FakeSerial Serial;
