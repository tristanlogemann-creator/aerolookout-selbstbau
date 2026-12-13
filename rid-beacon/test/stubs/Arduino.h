// Tiny stand-in for the Arduino core so src/main.cpp can run on a PC (see sim_test.cpp).
#pragma once
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <string>
using std::isnan;
typedef uint8_t byte;
typedef bool boolean;
#define TWO_PI 6.283185307179586
#define PI 3.141592653589793
#define radians(d) ((d) * PI / 180.0)
#define degrees(r) ((r) * 180.0 / PI)
#define sq(x) ((x) * (x))
#define SERIAL_8N1 0
#define OUTPUT 1
extern uint32_t simMs;
extern int ledLevel;
inline uint32_t millis() { return simMs; }
inline void pinMode(int, int) {}
inline void digitalWrite(int, int v) { ledLevel = v; }
struct SerialStub {
  void begin(unsigned long) {}
  void printf(const char *f, ...) { va_list a; va_start(a, f); vprintf(f, a); va_end(a); }
};
// The GPS port only understands the module if the baud rate fits, like the real one.
struct GpsPort {
  unsigned long baud = 0, moduleBaud = 9600;
  std::deque<int> rx;
  void begin(unsigned long b, int, int, int) { baud = b; }
  void end() { rx.clear(); }
  int available() { return (int)rx.size(); }
  int read() { int c = rx.front(); rx.pop_front(); return c; }
  void feed(const char *s) { for (; *s; s++) rx.push_back(baud == moduleBaud ? *s : (*s * 37 + 11) & 255); }
};
extern SerialStub Serial;
extern GpsPort Serial1;
struct EspStub { uint64_t getEfuseMac() { return 0x102F4A05613CULL; } };
extern EspStub ESP;
