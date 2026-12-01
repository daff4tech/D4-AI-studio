#pragma once
#include <map>
#include <string>
#include <stdint.h>
class Preferences {
public:
  static inline std::map<std::string,uint32_t> data;
  static inline unsigned writes=0;
  static inline bool fail=false;
  bool begin(const char*,bool) { return !fail; }
  uint8_t getUChar(const char* k,uint8_t def) { return data.count(k)?data[k]:def; }
  uint32_t getUInt(const char* k,uint32_t def) { return data.count(k)?data[k]:def; }
  size_t putUInt(const char* k,uint32_t v) { if(fail)return 0; ++writes; data[k]=v; return 4; }
  size_t putUChar(const char* k,uint8_t v) { if(fail)return 0; ++writes; data[k]=v; return 1; }
};
