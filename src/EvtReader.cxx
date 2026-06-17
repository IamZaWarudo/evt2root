#include "EvtReader.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <stdexcept>

namespace {
  std::uint32_t ReadLe32(const unsigned char* data) {
    return static_cast<std::uint32_t>(data[0]) |
           (static_cast<std::uint32_t>(data[1]) << 8) |
           (static_cast<std::uint32_t>(data[2]) << 16) |
           (static_cast<std::uint32_t>(data[3]) << 24);
  }

  std::uint64_t ReadLe64(const unsigned char* data) {
    std::uint64_t lo = ReadLe32(data);
    std::uint64_t hi = ReadLe32(data + 4);
    return lo | (hi << 32);
  }
  

  void PrintHexPreview(const std::vector<unsigned char>& bytes, std::size_t maxBytes) {
    const std::size_t n = std::min(bytes.size(), maxBytes);

    std::cout << "  body preview:";
    for(std::size_t i = 0; i < n; ++i) {
      if(i % 16 == 0) {
        std::cout << "\n    ";
      }

      std::cout << std::hex
                << std::setw(2)
                << std::setfill('0')
                << static_cast<int>(bytes[i])
                << " ";
    }

    std::cout << std::dec << std::setfill(' ') << "\n";
  }

  void PrintWords32(const unsigned char* data, std::size_t bytes, const std::string& indent) {
    const std::size_t words = bytes / 4;

    for(std::size_t i = 0; i < words; ++i) {
      const std::uint32_t word = ReadLe32(data + i * 4);

      std::cout << indent
                << "word[" << i << "]"
                << " dec=" << word
                << " hex=0x"
                << std::hex << std::setw(8) << std::setfill('0') << word
                << std::dec << std::setfill(' ')
                << "\n";
    }
  }


  void PrintDdasCandidates(const unsigned char* data, std::size_t bytes, const std::string& indent) {
    if(bytes < 24) {
      return;
    }

    const std::uint32_t w0 = ReadLe32(data + 0);
    const std::uint32_t w1 = ReadLe32(data + 4);
    const std::uint32_t w2 = ReadLe32(data + 8);
    const std::uint32_t w3 = ReadLe32(data + 12);
    const std::uint32_t w4 = ReadLe32(data + 16);
    const std::uint32_t w5 = ReadLe32(data + 20);

    const std::uint32_t channelLow4 = w1 & 0xf;
    const std::uint32_t slotHighNibble = (w1 >> 24) & 0xf;
    const std::uint32_t idCandidateSlot16 = slotHighNibble * 16 + channelLow4;

    const std::uint32_t low16Word1 = w1 & 0xffff;
    const std::uint32_t low16Word2 = w2 & 0xffff;
    const std::uint32_t high16Word2 = (w2 >> 16) & 0xffff;
    const std::uint32_t high16Word4 = (w4 >> 16) & 0xffff;

    std::cout << indent << "candidateDecode:\n";
    std::cout << indent << "  headerLengthCandidate=" << w0 << "\n";
    std::cout << indent << "  idCandidate_low16Word1=" << low16Word1 << "\n";
    std::cout << indent << "  idCandidate_slot16=" << idCandidateSlot16
              << " slotHighNibble=" << slotHighNibble
              << " channelLow4=" << channelLow4
              << "\n";
    std::cout << indent << "  timeCandidate_word3=" << w3
              << " timeCandidate_word3_times10=" << (w3 * 10)
              << "\n";
    std::cout << indent << "  energyCandidate_word5=" << w5 << "\n";
    std::cout << indent << "  cfdCandidate_low16Word2=" << low16Word2 << "\n";
    std::cout << indent << "  cfdCandidate_high16Word2=" << high16Word2 << "\n";
    std::cout << indent << "  cfdCandidate_high16Word4=" << high16Word4 << "\n";
  }



  void PrintNestedRingItem(const unsigned char* data, std::size_t bytes, const std::string& indent) {
    if(bytes < 8) {
      std::cout << indent << "nested item too small: " << bytes << " bytes\n";
      return;
    }

    const std::uint32_t size = ReadLe32(data);
    const std::uint32_t type = ReadLe32(data + 4);

    std::cout << indent
              << "nestedRing size=" << size
              << " type=" << type
              << "\n";

    if(size > bytes) {
      std::cout << indent << "nested item claims more bytes than fragment contains\n";
      return;
    }

    if(size < 8) {
      std::cout << indent << "nested item has invalid size\n";
      return;
    }

    const unsigned char* body = data + 8;
    const std::size_t bodyBytes = size - 8;

    if(bodyBytes >= 20 && ReadLe32(body) == 20) {
      const std::uint64_t timestamp = ReadLe64(body + 4);
      const std::uint32_t sourceId = ReadLe32(body + 12);
      const std::uint32_t barrierType = ReadLe32(body + 16);

      std::cout << indent
                << "nestedBodyHeader"
                << " timestamp=" << timestamp
                << " sourceId=" << sourceId
                << " barrierType=" << barrierType
                << "\n";

      const unsigned char* hit = body + 20;
      const std::size_t hitBytes = bodyBytes - 20;

      std::cout << indent << "ddasHitPayloadBytes=" << hitBytes << "\n";
      PrintWords32(hit, hitBytes, indent + "  ");
      PrintDdasCandidates(hit, hitBytes, indent + " ");
    } else {
      std::cout << indent << "nested body has no 20-byte body header\n";
      PrintWords32(body, bodyBytes, indent + "  ");
    }
  }

  void PrintPhysicsEventPayload(const std::vector<unsigned char>& body) {
    if(body.size() < 24) {
      return;
    }

    const std::uint32_t bodyHeaderSize = ReadLe32(body.data());
    if(bodyHeaderSize != 20) {
      return;
    }

    const unsigned char* payload = body.data() + 20;
    const std::size_t payloadBytes = body.size() - 20;

    if(payloadBytes < 4) {
      return;
    }

    const std::uint32_t builtEventBytes = ReadLe32(payload);

    std::cout << "  decodedType30:"
              << " builtEventBytes=" << builtEventBytes
              << " fragmentBytes=" << (payloadBytes - 4)
              << "\n";

    std::size_t cursor = 4;
    std::size_t fragmentIndex = 0;

    while(cursor + 20 <= payloadBytes) {
      const unsigned char* fragment = payload + cursor;

      const std::uint64_t fragmentTimestamp = ReadLe64(fragment);
      const std::uint32_t fragmentSourceId = ReadLe32(fragment + 8);
      const std::uint32_t fragmentPayloadBytes = ReadLe32(fragment + 12);
      const std::uint32_t fragmentBarrier = ReadLe32(fragment + 16);

      std::cout << "    fragment " << fragmentIndex
                << " timestamp=" << fragmentTimestamp
                << " sourceId=" << fragmentSourceId
                << " payloadBytes=" << fragmentPayloadBytes
                << " barrier=" << fragmentBarrier
                << "\n";

      cursor += 20;

      if(cursor + fragmentPayloadBytes > payloadBytes) {
        std::cout << "      fragment payload runs past end of built event\n";
        break;
      }

      PrintNestedRingItem(payload + cursor, fragmentPayloadBytes, "      ");

      cursor += fragmentPayloadBytes;
      fragmentIndex++;
    }

    std::cout << "  decodedType30Fragments=" << fragmentIndex << "\n";
  }
}

EvtReader::EvtReader(const std::string& inputPath,
		     const DetectorMap* detectorMap)
  : fInput(inputPath, std::ios::binary),
    fInputPath(inputPath),
    fDetectorMap(detectorMap)  {
  if(!fInput.is_open()) {
    throw std::runtime_error("Could not open input EVT file: " + inputPath);
  }
}

const std::map<std::uint32_t, unsigned long long>& EvtReader::UnknownRawKeys() const {
  return fUnknownRawKeys;
}

unsigned long long EvtReader::BadRingItems() const {
  return fBadRingItems;
}

std::uint64_t EvtReader::FirstBadRingItemOffset() const {
  return fFirstBadRingItemOffset;
}

bool EvtReader::ReadNext(RingItem& item) {
  unsigned char header[8];

  const std::streampos offset = fInput.tellg();
  if(!fInput.read(reinterpret_cast<char*>(header), sizeof(header))) {
    return false;
  }

  item.offset = static_cast<std::uint64_t>(offset);
  item.size = ReadLe32(header);
  item.type = ReadLe32(header + 4);

  if(item.size < 8) {
    fBadRingItems++;
    if(fBadRingItems == 1) {
      fFirstBadRingItemOffset = item.offset;
    }
    return false;
  }

  const std::size_t bodySize = item.size - 8;
  item.body.assign(bodySize, 0);

  if(bodySize > 0) {
    if(!fInput.read(reinterpret_cast<char*>(item.body.data()), bodySize)) {
      throw std::runtime_error("Short read at offset " + std::to_string(item.offset));
    }
  }

  return true;
}

void EvtReader::PrintItem(const RingItem& item, std::size_t index) const {
  std::cout << "item " << index
            << " offset=" << item.offset
            << " size=" << item.size
            << " type=" << item.type
            << " bodyBytes=" << item.body.size()
            << "\n";

  if(item.body.size() >= 4) {
    const std::uint32_t bodyHeaderSize = ReadLe32(item.body.data());

    std::cout << "  possibleBodyHeaderSize=" << bodyHeaderSize << "\n";

    if(bodyHeaderSize == 20 && item.body.size() >= 20) {
      const std::uint64_t timestamp = ReadLe64(item.body.data() + 4);
      const std::uint32_t sourceId = ReadLe32(item.body.data() + 12);
      const std::uint32_t barrierType = ReadLe32(item.body.data() + 16);

      std::cout << "  bodyHeader:"
                << " timestamp=" << timestamp
                << " sourceId=" << sourceId
                << " barrierType=" << barrierType
                << " payloadBytes=" << (item.body.size() - 20)
                << "\n";
    }
  }

  if(item.type == 30) {
    PrintPhysicsEventPayload(item.body);
  }

  PrintHexPreview(item.body, 64);
}

void EvtReader::PrintItems(std::size_t maxItems) {
  std::cout << "Inspecting " << fInputPath << "\n\n";

  for(std::size_t i = 0; i < maxItems; ++i) {
    RingItem item;
    if(!ReadNext(item)) {
      break;
    }

    PrintItem(item, i);
    std::cout << "\n";
  }
}

bool EvtReader::DecodeFragmentPayload(const unsigned char* data,
                                      std::size_t bytes,
                                      std::uint64_t fragmentTimestamp,
				      std::uint32_t fragmentSourceId,
				      std::uint32_t nestedSourceId,
                                      DdasHitRecord& hit) {
  if(bytes < 24) {
    return false;
  }

  const std::uint32_t word0 = ReadLe32(data + 0);
  const std::uint32_t word1 = ReadLe32(data + 4);
  const std::uint32_t word2 = ReadLe32(data + 8);
  const std::uint32_t word5 = ReadLe32(data + 20);

  hit.raw[0] = word0;
  hit.raw[1] = word1;
  hit.raw[2] = word2;
  hit.raw[3] = ReadLe32(data + 12);
  hit.raw[4] = ReadLe32(data + 16);
  hit.raw[5] = word5;
  hit.fragmentSourceId = fragmentSourceId;
  hit.nestedSourceId = nestedSourceId;

  if(word0 != 12) {
    return false;
  }

  if(fDetectorMap) {
    const DetectorMapEntry* entry = fDetectorMap->FindByRawKey(word1);
    if(entry) {
      hit.crate = entry->crate;
      hit.slot = entry->slot;
      hit.channel = entry->channel;
      hit.address = entry->address;
      hit.id = entry->number;
      hit.hasDetectorMapEntry = true;
      hit.detectorName = entry->name;
      hit.calibratedEnergy = entry->offset + entry->gain * static_cast<double>(word5);
    } else {
      hit.id = -1;
      hit.hasDetectorMapEntry = false;
      hit.calibratedEnergy = static_cast<double>(word5);
      fUnknownRawKeys[word1]++;
    }
  } else {
    hit.id = static_cast<int>(word1 & 0xffff);
    hit.calibratedEnergy = static_cast<double>(word5);
  }
 
  hit.rawEnergy = static_cast<double>(word5);
  hit.energy = hit.rawEnergy;
  hit.time = static_cast<double>(fragmentTimestamp);
  
  const std::uint32_t cfdWord = word2 & 0xffff;
  hit.cfdForced = (cfdWord & 0x8000) != 0;
  hit.cfdSource = (cfdWord & 0x4000) != 0;
  hit.cfd = static_cast<int>(cfdWord & 0x3fff);

  hit.pileup = 0;
  hit.qdc.clear();
  hit.trace.clear();

  return true;
}

bool EvtReader::DecodePhysicsEvent(const RingItem& item, DdasEventRecord& event) {
  event.hits.clear();

  if(item.type != 30 || item.body.size() < 24) {
    return false;
  }

  const std::uint32_t bodyHeaderSize = ReadLe32(item.body.data());
  if(bodyHeaderSize != 20) {
    return false;
  }

  const unsigned char* payload = item.body.data() + 20;
  const std::size_t payloadBytes = item.body.size() - 20;

  if(payloadBytes < 4) {
    return false;
  }

  const std::uint32_t builtEventBytes = ReadLe32(payload);
  if(builtEventBytes > payloadBytes) {
    return false;
  }

  std::size_t cursor = 4;

  while(cursor + 20 <= payloadBytes) {
    const unsigned char* fragment = payload + cursor;

    const std::uint64_t fragmentTimestamp = ReadLe64(fragment);
    const std::uint32_t fragmentSourceId = ReadLe32(fragment +8);
    const std::uint32_t fragmentPayloadBytes = ReadLe32(fragment + 12);

    cursor += 20;

    if(cursor + fragmentPayloadBytes > payloadBytes) {
      return false;
    }

    const unsigned char* nested = payload + cursor;
    const std::size_t nestedBytes = fragmentPayloadBytes;

    if(nestedBytes >= 8) {
      const std::uint32_t nestedSize = ReadLe32(nested);
      const std::uint32_t nestedType = ReadLe32(nested + 4);

      if(nestedType == 30 && nestedSize <= nestedBytes && nestedSize >= 28) {
        const unsigned char* nestedBody = nested + 8;
        const std::size_t nestedBodyBytes = nestedSize - 8;

        if(nestedBodyBytes >= 20 && ReadLe32(nestedBody) == 20) {
          const std::uint32_t nestedSourceId = ReadLe32(nestedBody + 12);
 	  const unsigned char* hitPayload = nestedBody + 20;
          const std::size_t hitPayloadBytes = nestedBodyBytes - 20;

          DdasHitRecord hit;
          if(DecodeFragmentPayload(hitPayload, hitPayloadBytes, fragmentTimestamp, fragmentSourceId, nestedSourceId, hit)) {
            event.hits.push_back(hit);
          }
        }
      }
    }

    cursor += fragmentPayloadBytes;
  }

  if(event.hits.empty()) {
    return false;
  }

  event.evID = fNextEventId++;
  return true;
}

bool EvtReader::ReadNextPhysicsEvent(DdasEventRecord& event) {
  RingItem item;

  while(ReadNext(item)) {
    if(DecodePhysicsEvent(item, event)) {
      return true;
    }
  }

  return false;
}

void EvtReader::ScanPhysicsHits(std::size_t maxEvents) {
  DdasEventRecord event;

  std::size_t events = 0;
  std::size_t hits = 0;

  std::cout << "event,hit,id,energy,time,cfd\n";

  while(ReadNextPhysicsEvent(event)) {
    for(std::size_t i = 0; i < event.hits.size(); ++i) {
      const DdasHitRecord& hit = event.hits.at(i);

      std::cout << event.evID << ","
                << i << ","
                << hit.id << ","
                << hit.energy << ","
                << hit.time << ","
                << hit.cfd << "\n";

      hits++;
    }

    events++;
    if(maxEvents > 0 && events >= maxEvents) {
      break;
    }
  }

  std::cerr << "Scanned " << events << " events, "
            << hits << " hits\n";
}

void EvtReader::ScanRawHits(std::size_t maxEvents) {
  DdasEventRecord event;

  std::size_t events = 0;
  std::size_t hits = 0;

  std::cout << "event,hit,id,energy,time,cfd,fragmentSource,nestedSource,"
            << "w0,w1,w2,w3,w4,w5,"
            << "w1_low16,w1_high16,w1_b0,w1_b1,w1_b2,w1_b3,"
            << "w2_low16,w2_high16,w4_low16,w4_high16\n";

  while(ReadNextPhysicsEvent(event)) {
    for(std::size_t i = 0; i < event.hits.size(); ++i) {
      const DdasHitRecord& hit = event.hits.at(i);

      const std::uint32_t w1 = hit.raw[1];
      const std::uint32_t w2 = hit.raw[2];
      const std::uint32_t w4 = hit.raw[4];

      std::cout << event.evID << ","
                << i << ","
                << hit.id << ","
                << hit.energy << ","
                << hit.time << ","
                << hit.cfd << ","
                << hit.fragmentSourceId << ","
                << hit.nestedSourceId << ","
                << hit.raw[0] << ","
                << hit.raw[1] << ","
                << hit.raw[2] << ","
                << hit.raw[3] << ","
                << hit.raw[4] << ","
                << hit.raw[5] << ","
                << (w1 & 0xffff) << ","
                << ((w1 >> 16) & 0xffff) << ","
                << (w1 & 0xff) << ","
                << ((w1 >> 8) & 0xff) << ","
                << ((w1 >> 16) & 0xff) << ","
                << ((w1 >> 24) & 0xff) << ","
                << (w2 & 0xffff) << ","
                << ((w2 >> 16) & 0xffff) << ","
                << (w4 & 0xffff) << ","
                << ((w4 >> 16) & 0xffff) << "\n";

      hits++;
    }

    events++;
    if(maxEvents > 0 && events >= maxEvents) {
      break;
    }
  }

  std::cerr << "Scanned " << events << " events, "
            << hits << " hits\n";
}
