#ifndef DETECTOR_MAP_H
#define DETECTOR_MAP_H

#include <cstdint>
#include <string>
#include <unordered_map>

struct DetectorMapEntry {
  std::uint32_t address = 0;
  std::uint32_t rawKey = 0;
  int crate = -1;
  int slot = -1;
  int channel = -1;
  std::string name;
  int number = -1;
  int strip = 0;
  double offset = 0.0;
  double gain = 1.0;
  int quad = 0;
  double time = 0.0;
};

class DetectorMap {
public:
  void Load(const std::string& path);
  const DetectorMapEntry* FindByAddress(std::uint32_t address) const;
  const DetectorMapEntry* FindByRawKey(std::uint32_t rawKey) const;

private:
  std::unordered_map<std::uint32_t, DetectorMapEntry> fEntriesByAddress;
  std::unordered_map<std::uint32_t, DetectorMapEntry> fEntriesByRawKey;
};

#endif
