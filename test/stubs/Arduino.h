#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
using std::min;
using std::max;
using byte=uint8_t;
using boolean=bool;
#define INPUT_PULLUP 2
#define LOW 0
#define HIGH 1
inline uint32_t fakeMillis=0, rngState=1;
inline int pins[32]={};
inline long random(long hi) { rngState=rngState*1664525u+1013904223u; return hi>0 ? rngState%(uint32_t)hi : 0; }
inline long random(long lo,long hi) { return lo+random(hi-lo); }
inline void randomSeed(uint32_t s) { rngState=s; }
inline void pinMode(int,int) {}
inline int digitalRead(int p) { return pins[p]; }
inline uint32_t millis() { return fakeMillis; }
inline void yield() {}
inline unsigned uxTaskGetStackHighWaterMark(void*) { return 0; }
struct FakeSerial {
  void begin(int) {}
  template<class... T> void printf(const char*,T...) {}
};
inline FakeSerial Serial;

// Match a real Arduino macro which previously exposed an API naming conflict.
#define bit(b) (1UL << (b))
