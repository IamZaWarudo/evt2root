#ifndef EVT_READER_H
#define EVT_READER_H

#include "ChannelMap.h"

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

struct DdasHitRecord {
  int id = 0;
  double energy = 0.0;
  double time = 0.0;
  int cfd = 0;
  int pileup = 0;
  std::vector<int> qdc;
  std::vector<unsigned short> trace;

  std::uint32_t raw[6] = {0,0,0,0,0,0};
  std::uint32_t fragmentSourceId = 0;
  std::uint32_t nestedSourceId = 0;
};

struct DdasEventRecord {
  unsigned long long evID = 0;
  std::vector<DdasHitRecord> hits;
};

class EvtReader {
public:
  explicit EvtReader(const std::string& inputPath,
		     const ChannelMap* channelMap = nullptr);

  void PrintItems(std::size_t maxItems);
  void ScanPhysicsHits(std::size_t maxEvents);
  void ScanRawHits(std::size_t maxEvents);
  bool ReadNextPhysicsEvent(DdasEventRecord& event);

private:
  struct RingItem {
    std::uint64_t offset = 0;
    std::uint32_t size = 0;
    std::uint32_t type = 0;
    std::vector<unsigned char> body;
  };

  std::ifstream fInput;
  std::string fInputPath;
  unsigned long long fNextEventId = 0;

  const ChannelMap* fChannelMap = nullptr;

  bool ReadNext(RingItem& item);
  bool DecodePhysicsEvent(const RingItem& item, DdasEventRecord& event);
  bool DecodeFragmentPayload(const unsigned char* data,
                             std::size_t bytes,
                             std::uint64_t fragmentTimestamp,
			     std::uint32_t fragmentSourceId,
 			     std::uint32_t nestedSourceId,
                             DdasHitRecord& hit) const;

  void PrintItem(const RingItem& item, std::size_t index) const;
};

#endif
