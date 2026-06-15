#ifndef CHANNEL_MAP_H
#define CHANNEL_MAP_H

#include <cstdint>
#include <string>
#include <unordered_map>

class ChannelMap {
public:
  void Load(const std::string& path);
  int Map(std::uint32_t rawKey) const;

private:
  std::unordered_map<std::uint32_t, int> fMap;
};

#endif

