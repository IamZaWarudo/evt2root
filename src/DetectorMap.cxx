#include "DetectorMap.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

void DetectorMap::Load(const std::string& path) {
  std::ifstream input(path);
  if(!input.is_open()) {
    throw std::runtime_error("Could not open detector map: " + path);
  }

  fEntriesByAddress.clear();

  std::string line;
  unsigned long lineNumber = 0;

  while(std::getline(input, line)) {
    lineNumber++;

    if(line.empty() || line[0] == '#') {
      continue;
    }

    if(lineNumber == 1 &&
       line.find("address") != std::string::npos) {
      continue;
    }

    std::istringstream ss(line);

    std::string addressText;
    DetectorMapEntry entry;

    if(!(ss >> addressText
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
      throw std::runtime_error(
        "Bad detector map line " + std::to_string(lineNumber)
      );
    }

    entry.address =
      static_cast<std::uint32_t>(
        std::stoul(addressText, nullptr, 0)
      );

    if(entry.crate < 0 || entry.crate > 255 ||
       entry.slot < 0 || entry.slot > 255 ||
       entry.channel < 0 || entry.channel > 255) {
      throw std::runtime_error(
        "Invalid hardware coordinates on detector map line " +
        std::to_string(lineNumber)
      );
    }

    const std::uint32_t computedAddress =
      (static_cast<std::uint32_t>(entry.crate) << 16) |
      (static_cast<std::uint32_t>(entry.slot) << 8) |
      static_cast<std::uint32_t>(entry.channel);

    if(entry.address != computedAddress) {
      throw std::runtime_error(
        "Address does not match crate/slot/channel on detector map line " +
        std::to_string(lineNumber)
      );
    }

    if(fEntriesByAddress.find(entry.address) !=
       fEntriesByAddress.end()) {
      throw std::runtime_error(
        "Duplicate detector address on line " +
        std::to_string(lineNumber)
      );
    }

    fEntriesByAddress.emplace(entry.address, entry);
  }
}

const DetectorMapEntry*
DetectorMap::FindByAddress(std::uint32_t address) const {
  const auto it = fEntriesByAddress.find(address);

  if(it == fEntriesByAddress.end()) {
    return nullptr;
  }

  return &it->second;
}
