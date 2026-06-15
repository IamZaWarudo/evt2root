#include "ChannelMap.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

void ChannelMap::Load(const std::string& path) {
  std::ifstream input(path);
  if(!input.is_open()) {
    throw std::runtime_error("Could not open channel map: " + path);
  }

  std::string line;
  unsigned long lineNumber = 0;

  while(std::getline(input, line)) {
    lineNumber++;

    if(line.empty() || line[0] == '#') {
      continue;
    }

    std::istringstream ss(line);

    std::string rawKeyText;
    int betasortId = -1;
    std::string label;

    if(!(ss >> rawKeyText >> betasortId)) {
      throw std::runtime_error("Bad channel map line " + std::to_string(lineNumber));
    }

    const std::uint32_t rawKey =
      static_cast<std::uint32_t>(std::stoul(rawKeyText, nullptr, 0));

    fMap[rawKey] = betasortId;
  }
}

int ChannelMap::Map(std::uint32_t rawKey) const {
  auto it = fMap.find(rawKey);
  if(it == fMap.end()) {
    return -1;
  }

  return it->second;
}

