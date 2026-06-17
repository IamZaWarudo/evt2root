#ifndef EVT_READER_H
#define EVT_READER_H

#include "DetectorMap.h"

#include <map>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>


 struct DdasHitRecord {
  int id = -1;

  double energy = 0.0;
  double rawEnergy = 0.0;
  double calibratedEnergy = 0.0;

  double time = 0.0;
  int cfd = 0;
  int pileup = 0;

  int crate = -1;
  int slot = -1;
  int channel = -1;
  std::uint32_t address = 0;

  int headerLength = 0;
  int eventLength = 0;
  int traceLength = 0;
  bool cfdForced = false;
  bool cfdSource = false;
  bool traceOutOfRange = false;

  bool hasDetectorMapEntry = false;
  std::string detectorName;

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
		     const DetectorMap* detectorMap = nullptr);

  void PrintItems(std::size_t maxItems);
  void ScanPhysicsHits(std::size_t maxEvents);
  void ScanRawHits(std::size_t maxEvents);
  bool ReadNextPhysicsEvent(DdasEventRecord& event);
  const std::map<std::uint32_t, unsigned long long>& UnknownRawKeys() const;
  unsigned long long BadRingItems() const;
  std::uint64_t FirstBadRingItemOffset() const;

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

  const DetectorMap* fDetectorMap = nullptr;
  std::map<std::uint32_t, unsigned long long> fUnknownRawKeys;
  unsigned long long fBadRingItems = 0;
  std::uint64_t fFirstBadRingItemOffset = 0;

  bool ReadNext(RingItem& item);
  bool DecodePhysicsEvent(const RingItem& item, DdasEventRecord& event);
  bool DecodeFragmentPayload(const unsigned char* data,
                             std::size_t bytes,
                             std::uint64_t fragmentTimestamp,
			     std::uint32_t fragmentSourceId,
 			     std::uint32_t nestedSourceId,
                             DdasHitRecord& hit) ;

  void PrintItem(const RingItem& item, std::size_t index) const;
};

#endif
