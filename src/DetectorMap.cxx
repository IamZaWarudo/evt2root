#include "DetectorMap.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

void DetectorMap::Load(const std::string& path) {
  std::ifstream input(path);
  if(!input.is_open()) {
    throw std::runtime_error("Could not open detector map: " + path);
  }

  std::string line;
  unsigned long lineNumber = 0;

  while(std::getline(input, line)) {
    lineNumber++;

    if(line.empty() || line[0] == '#') {
      continue;
    }

    if(lineNumber == 1 && line.find("address") != std::string::npos) {
      continue;
    }

    std::istringstream ss(line);

    std::string addressText;
    std::string rawKeyText;
    DetectorMapEntry entry;

    if(!(ss >> addressText
            >> rawKeyText
            >> entry.crate
            >> entry.slot
            >> entry.channel
            >> entry.name
            >> entry.number
            >> entry.strip
            >> entry.offset
            >> entry.gain
            >> entry.quad
            >> entry.time)) {
      throw std::runtime_error("Bad detector map line " + std::to_string(lineNumber));
    }

    entry.address =
      static_cast<std::uint32_t>(std::stoul(addressText, nullptr, 0));
    entry.rawKey =
      static_cast<std::uint32_t>(std::stoul(rawKeyText, nullptr, 0));

    fEntriesByAddress[entry.address] = entry;

    if(entry.rawKey != 0) {
      fEntriesByRawKey[entry.rawKey] = entry;
    }
  }
}

const DetectorMapEntry* DetectorMap::FindByAddress(std::uint32_t address) const {
  auto it = fEntriesByAddress.find(address);
  if(it == fEntriesByAddress.end()) {
    return nullptr;
  }

  return &it->second;
}

const DetectorMapEntry* DetectorMap::FindByRawKey(std::uint32_t rawKey) const {
  auto it = fEntriesByRawKey.find(rawKey);
  if(it == fEntriesByRawKey.end()) {
    return nullptr;
  }

  return &it->second;
}
