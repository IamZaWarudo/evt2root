#include "EvtReader.h"

#include <cmath>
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

const std::map<std::uint32_t, unsigned long long>& EvtReader::UnknownAddresses() const {
  return fUnknownAddresses;
}

unsigned long long EvtReader::BadRingItems() const {
  return fBadRingItems;
}

std::uint64_t EvtReader::FirstBadRingItemOffset() const {
  return fFirstBadRingItemOffset;
}

unsigned long long EvtReader::DdasPayloadsSeen() const {
  return fDdasPayloadsSeen;
}

unsigned long long EvtReader::DdasHitsDecoded() const {
  return fDdasHitsDecoded;
}

unsigned long long EvtReader::RejectedDdasPayloads() const {
  return fRejectedDdasPayloads;
}

unsigned long long EvtReader::HitsWithEnergySums() const {
  return fHitsWithEnergySums;
}

unsigned long long EvtReader::HitsWithQdcSums() const {
  return fHitsWithQdcSums;
}

unsigned long long EvtReader::HitsWithExternalTimestamp() const {
  return fHitsWithExternalTimestamp;
}

unsigned long long EvtReader::HitsWithTraces() const {
  return fHitsWithTraces;
}

unsigned long long EvtReader::HitsWithoutEnergyCalibration() const {
  return fHitsWithoutEnergyCalibration;
}

bool EvtReader::RunDecoderSelfTest() {
  int passed = 0;
  int failed = 0;

  const auto check = [&](bool condition, const std::string& name) {
    if(condition) {
      std::cout << "[PASS] " << name << "\n";
      passed++;
    } else {
      std::cout << "[FAIL] " << name << "\n";
      failed++;
    }
  };

  const auto appendWord =
    [](std::vector<unsigned char>& bytes, std::uint32_t word) {
      bytes.push_back(static_cast<unsigned char>(word & 0xff));
      bytes.push_back(static_cast<unsigned char>((word >> 8) & 0xff));
      bytes.push_back(static_cast<unsigned char>((word >> 16) & 0xff));
      bytes.push_back(static_cast<unsigned char>((word >> 24) & 0xff));
    };

  const auto makePacket =
    [&](int msps,
        int adcResolution,
        int hardwareRevision,
        const std::vector<std::uint32_t>& pixieWords) {
      std::vector<unsigned char> packet;

      const std::uint32_t totalWords =
        static_cast<std::uint32_t>(pixieWords.size() + 2);

      appendWord(packet, totalWords * 2);

      const std::uint32_t moduleInfo =
        static_cast<std::uint32_t>(msps) |
        (static_cast<std::uint32_t>(adcResolution) << 16) |
        (static_cast<std::uint32_t>(hardwareRevision) << 24);

      appendWord(packet, moduleInfo);

      for(const std::uint32_t word : pixieWords) {
        appendWord(packet, word);
      }

      return packet;
    };

  EvtReader reader;
  DdasHitRecord hit;

  // Full 100-MSPS packet:
  // base header + energy sums + QDC sums + external timestamp + trace.
  const std::uint32_t fullWord0 =
    2u |
    (6u << 4) |
    (1u << 8) |
    (18u << 12) |
    (20u << 17);

  const std::uint32_t fullWord1 = 1234;
  const std::uint32_t fullWord2 =
    (16384u << 16) | 2u;
  const std::uint32_t fullWord3 =
    4321u | (4u << 16);

  const std::vector<std::uint32_t> fullPixieWords = {
    fullWord0,
    fullWord1,
    fullWord2,
    fullWord3,

    // Four energy sums:
    11, 22, 33, 44,

    // Eight QDC sums:
    101, 102, 103, 104,
    105, 106, 107, 108,

    // External timestamp:
    0x89abcdef,
    0x00001234,

    // Four 16-bit trace samples packed into two words:
    100u | (101u << 16),
    102u | (103u << 16)
  };

  const std::vector<unsigned char> fullPacket =
    makePacket(100, 12, 12, fullPixieWords);

  bool decoded = reader.DecodeFragmentPayload(
    fullPacket.data(),
    fullPacket.size(),
    0,
    7,
    8,
    hit
  );

  check(decoded, "decode full 100-MSPS packet");
  check(hit.crate == 1 && hit.slot == 6 && hit.channel == 2,
        "traditional crate slot channel");
  check(hit.address == 0x00010602,
        "traditional detector address");
  check(hit.rawEnergy == 4321,
        "raw energy");
  check(hit.headerLength == 18 && hit.eventLength == 20,
        "header and event lengths");
  check(hit.energySums.size() == 4 &&
        hit.energySums.front() == 11 &&
        hit.energySums.back() == 44,
        "energy sums");
  check(hit.qdc.size() == 8 &&
        hit.qdc.front() == 101 &&
        hit.qdc.back() == 108,
        "QDC sums");
  check(hit.hasExternalTimestamp &&
        hit.externalTimestamp ==
          ((0x1234ULL << 32) | 0x89abcdefULL),
        "external timestamp");
  check(hit.trace.size() == 4 &&
        hit.trace[0] == 100 &&
        hit.trace[1] == 101 &&
        hit.trace[2] == 102 &&
        hit.trace[3] == 103,
        "trace samples");
  check(hit.cfd == 16384 &&
        std::abs(hit.cfdCorrection - 5.0) < 1.0e-9,
        "100-MSPS CFD");

  // Test every valid optional-header combination individually.
  struct OptionalHeaderCase {
    int headerLength;
    bool energySums;
    bool qdcSums;
    bool externalTimestamp;
  };

  const std::vector<OptionalHeaderCase> optionalHeaderCases = {
    {4,  false, false, false},
    {6,  false, false, true},
    {8,  true,  false, false},
    {10, true,  false, true},
    {12, false, true,  false},
    {14, false, true,  true},
    {16, true,  true,  false},
    {18, true,  true,  true}
  };

  for(const OptionalHeaderCase& testCase : optionalHeaderCases) {
    const std::uint32_t headerLength =
      static_cast<std::uint32_t>(testCase.headerLength);

    const std::uint32_t headerWord0 =
      1u |
      (2u << 4) |
      (headerLength << 12) |
      (headerLength << 17);

    std::vector<std::uint32_t> pixieWords = {
      headerWord0,
      100,
      (1000u << 16),
      2000
    };

    if(testCase.energySums) {
      pixieWords.push_back(11);
      pixieWords.push_back(22);
      pixieWords.push_back(33);
      pixieWords.push_back(44);
    }

    if(testCase.qdcSums) {
      for(std::uint32_t value = 101; value <= 108; ++value) {
        pixieWords.push_back(value);
      }
    }

    if(testCase.externalTimestamp) {
      pixieWords.push_back(0x89abcdef);
      pixieWords.push_back(0x00001234);
    }

    const std::vector<unsigned char> packet =
      makePacket(100, 12, 12, pixieWords);

    hit = DdasHitRecord{};

    const bool layoutDecoded = reader.DecodeFragmentPayload(
      packet.data(),
      packet.size(),
      0,
      0,
      0,
      hit
    );

    const bool energyCorrect =
      testCase.energySums
        ? hit.energySums.size() == 4
        : hit.energySums.empty();

    const bool qdcCorrect =
      testCase.qdcSums
        ? hit.qdc.size() == 8
        : hit.qdc.empty();

    const bool timestampCorrect =
      testCase.externalTimestamp
        ? hit.hasExternalTimestamp &&
          hit.externalTimestamp ==
            ((0x1234ULL << 32) | 0x89abcdefULL)
        : !hit.hasExternalTimestamp;

    check(
      layoutDecoded &&
      hit.headerLength == testCase.headerLength &&
      hit.eventLength == testCase.headerLength &&
      hit.trace.empty() &&
      energyCorrect &&
      qdcCorrect &&
      timestampCorrect,
      "optional header length " +
        std::to_string(testCase.headerLength)
    );
  }

  // Header length 5 is not a valid FRIB DDAS layout.
  const std::vector<unsigned char> invalidHeaderPacket =
    makePacket(
      100,
      12,
      12,
      {
        1u | (2u << 4) | (5u << 12) | (5u << 17),
        100,
        (1000u << 16),
        2000,
        999
      }
    );

  check(
    !LooksLikeDdasHit(
      invalidHeaderPacket.data(),
      invalidHeaderPacket.size()
    ),
    "reject unsupported header length"
  );

  // Base 250-MSPS packet.
  const std::uint32_t word250_0 =
    3u | (4u << 4) | (1u << 8) | (4u << 12) | (4u << 17);

  const std::vector<unsigned char> packet250 =
    makePacket(
      250,
      14,
      15,
      {
        word250_0,
        10,
        (1u << 30) | (8192u << 16),
        2000
      }
    );

  hit = DdasHitRecord{};

  decoded = reader.DecodeFragmentPayload(
    packet250.data(), packet250.size(), 0, 0, 0, hit
  );

  check(decoded, "decode 250-MSPS packet");
  check(hit.cfd == 8192 &&
        hit.cfdTriggerSource == 1 &&
        std::abs(hit.cfdCorrection + 2.0) < 1.0e-9,
        "250-MSPS CFD");
  check(hit.time == 80.0,
        "250-MSPS coarse timestamp");

  // Revision-H 500-MSPS packet.
  const std::uint32_t word500_0 =
    33u |
    (7u << 6) |
    (2u << 10) |
    (4u << 12) |
    (4u << 17);

  const std::vector<unsigned char> packet500 =
    makePacket(
      500,
      14,
      17,
      {
        word500_0,
        20,
        (3u << 29) | (4096u << 16),
        3000
      }
    );

  hit = DdasHitRecord{};

  decoded = reader.DecodeFragmentPayload(
    packet500.data(), packet500.size(), 0, 0, 0, hit
  );

  check(decoded, "decode revision-H 500-MSPS packet");
  check(hit.crate == 2 && hit.slot == 7 && hit.channel == 33,
        "revision-H address fields");
  check(hit.cfd == 4096 &&
        hit.cfdTriggerSource == 3 &&
        !hit.cfdFailed &&
        std::abs(hit.cfdCorrection - 5.0) < 1.0e-9,
        "500-MSPS CFD");
  check(hit.time == 200.0,
        "500-MSPS coarse timestamp");

  // Corrupt DDAS packet size.
  std::vector<unsigned char> corruptSize = fullPacket;
  corruptSize[0] = 43;

  check(!LooksLikeDdasHit(corruptSize.data(), corruptSize.size()),
        "reject odd DDAS packet size");

  // Corrupt trace length: change four samples to three.
  std::vector<unsigned char> corruptTrace = fullPacket;
  const std::size_t word3Offset = 5 * sizeof(std::uint32_t);

  const std::uint32_t corruptWord3 =
    4321u | (3u << 16);

  corruptTrace[word3Offset + 0] =
    static_cast<unsigned char>(corruptWord3 & 0xff);
  corruptTrace[word3Offset + 1] =
    static_cast<unsigned char>((corruptWord3 >> 8) & 0xff);
  corruptTrace[word3Offset + 2] =
    static_cast<unsigned char>((corruptWord3 >> 16) & 0xff);
  corruptTrace[word3Offset + 3] =
    static_cast<unsigned char>((corruptWord3 >> 24) & 0xff);

  check(!LooksLikeDdasHit(corruptTrace.data(), corruptTrace.size()),
        "reject odd trace length");

  std::cout << "Self-test summary: "
            << passed << " passed, "
            << failed << " failed\n";

  return failed == 0;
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

bool EvtReader::LooksLikeDdasHit(const unsigned char* data,
                                 std::size_t bytes) {
  if(bytes < 24) {
    return false;
  }

  const std::uint32_t sizeInShorts = ReadLe32(data);
  const std::size_t declaredBytes =
    static_cast<std::size_t>(sizeInShorts) * sizeof(std::uint16_t);

  if(declaredBytes < 24 || declaredBytes > bytes) {
    return false;
  }

  const std::uint32_t moduleInfo = ReadLe32(data + 4);
  const std::uint32_t moduleMSPS = moduleInfo & 0xffff;

  if(moduleMSPS != 100 &&
     moduleMSPS != 250 &&
     moduleMSPS != 500) {
    return false;
  }

  if((sizeInShorts % 2) != 0) {
    return false;
  }

  const unsigned char* pixieData = data + 8;
  const std::size_t pixieBytes = declaredBytes - 8;

  if(!LooksLikePixieHit(pixieData, pixieBytes)) {
    return false;
  }

  const std::uint32_t pixieWord0 = ReadLe32(pixieData);
  const std::uint32_t eventLength =
    (pixieWord0 >> 17) & 0x3fff;

  const std::size_t expectedPixieBytes =
    static_cast<std::size_t>(eventLength) *
    sizeof(std::uint32_t);

  return expectedPixieBytes == pixieBytes; 
}

bool EvtReader::LooksLikePixieHit(const unsigned char* data,
                                  std::size_t bytes) {
  if(bytes < 16) {
    return false;
  }

  const std::uint32_t word0 = ReadLe32(data);
  const std::uint32_t word3 = ReadLe32(data + 12);

  const std::uint32_t headerLength = (word0 >> 12) & 0x1f;
  const std::uint32_t eventLength = (word0 >> 17) & 0x3fff;
  const std::uint32_t traceLength = (word3 >> 16) & 0x7fff;

  const bool validHeaderLength =
    headerLength == 4  ||
    headerLength == 6  ||
    headerLength == 8  ||
    headerLength == 10 ||
    headerLength == 12 ||
    headerLength == 14 ||
    headerLength == 16 ||
    headerLength == 18;

  if(!validHeaderLength) {
    return false;
  }

  if(eventLength < headerLength) {
    return false;
  }
 
  if((traceLength % 2) != 0) {
    return false;
  }

  const std::size_t traceWords =
    static_cast<std::size_t>(traceLength) / 2;

  if(eventLength != headerLength + traceWords) {
    return false;
  }

  const std::size_t eventBytes =
    static_cast<std::size_t>(eventLength) * sizeof(std::uint32_t);

  return eventBytes <= bytes;
}

bool EvtReader::DecodeFragmentPayload(const unsigned char* data,
                                      std::size_t bytes,
                                      std::uint64_t fragmentTimestamp,
                                      std::uint32_t fragmentSourceId,
                                      std::uint32_t nestedSourceId,
                                      DdasHitRecord& hit) {
  fDdasPayloadsSeen++;

  if(!LooksLikeDdasHit(data, bytes)) {
    fRejectedDdasPayloads++;
    return false;
  }

  if(!DecodeDdasHit(data,
                    bytes,
                    fragmentTimestamp,
                    fragmentSourceId,
                    nestedSourceId,
                    hit)) {
    fRejectedDdasPayloads++;
    return false;
  }

  fDdasHitsDecoded++;

  if(!hit.energySums.empty()) {
    fHitsWithEnergySums++;
  }

  if(!hit.qdc.empty()) {
    fHitsWithQdcSums++;
  }

  if(hit.hasExternalTimestamp) {
    fHitsWithExternalTimestamp++;
  }

  if(!hit.trace.empty()) {
    fHitsWithTraces++;
  }

  if(hit.hasDetectorMapEntry &&
     !hit.hasEnergyCalibration) {
    fHitsWithoutEnergyCalibration++;
  }

  return true;  
}

bool EvtReader::DecodeDdasHit(const unsigned char* data,
                              std::size_t bytes,
                              std::uint64_t fragmentTimestamp,
                              std::uint32_t fragmentSourceId,
                              std::uint32_t nestedSourceId,
                              DdasHitRecord& hit) {
  if(!LooksLikeDdasHit(data, bytes)) {
    return false;
  }

  const std::size_t declaredBytes =
    static_cast<std::size_t>(ReadLe32(data)) *
    sizeof(std::uint16_t);

  const std::uint32_t moduleInfo = ReadLe32(data + 4);

  hit.moduleMSPS = static_cast<int>(moduleInfo & 0xffff);
  hit.adcResolution =
    static_cast<int>((moduleInfo >> 16) & 0xff);
  hit.hardwareRevision =
    static_cast<int>((moduleInfo >> 24) & 0xff);

  if(!DecodePixieHit(data + 8,
                     declaredBytes - 8,
                     fragmentTimestamp,
                     fragmentSourceId,
                     nestedSourceId,
                     hit)) {
    return false;
  }

  // Preserve all six original DDAS words for diagnostics.
  for(std::size_t i = 0; i < 6; ++i) {
    hit.raw[i] = ReadLe32(data + i * 4);
  }
    return true;
}

bool EvtReader::DecodePixieHit(const unsigned char* data,
                               std::size_t bytes,
                               std::uint64_t fragmentTimestamp,
                               std::uint32_t fragmentSourceId,
                               std::uint32_t nestedSourceId,
                               DdasHitRecord& hit) {
  if(!LooksLikePixieHit(data, bytes)) {
    return false;
  }

  const std::uint32_t word0 = ReadLe32(data + 0);
  const std::uint32_t word1 = ReadLe32(data + 4);
  const std::uint32_t word2 = ReadLe32(data + 8);
  const std::uint32_t word3 = ReadLe32(data + 12);

  hit.raw[0] = word0;
  hit.raw[1] = word1;
  hit.raw[2] = word2;
  hit.raw[3] = word3;
  hit.raw[4] = 0;
  hit.raw[5] = 0;

  hit.fragmentSourceId = fragmentSourceId;
  hit.nestedSourceId = nestedSourceId;

  if(hit.hardwareRevision == 17) {
    hit.channel = static_cast<int>(word0 & 0x3f);
    hit.slot = static_cast<int>((word0 >> 6) & 0xf);
    hit.crate = static_cast<int>((word0 >> 10) & 0x3);
  } else {
    hit.channel = static_cast<int>(word0 & 0xf);
    hit.slot = static_cast<int>((word0 >> 4) & 0xf);
    hit.crate = static_cast<int>((word0 >> 8) & 0xf);
  }

  hit.headerLength = static_cast<int>((word0 >> 12) & 0x1f);
  hit.eventLength = static_cast<int>((word0 >> 17) & 0x3fff);
  hit.pileup = static_cast<int>((word0 >> 31) & 0x1);

  hit.address =
    (static_cast<std::uint32_t>(hit.crate) << 16) |
    (static_cast<std::uint32_t>(hit.slot) << 8) |
    static_cast<std::uint32_t>(hit.channel);

  const std::uint64_t coarseTimestamp =
    (static_cast<std::uint64_t>(word2 & 0xffff) << 32) |
    static_cast<std::uint64_t>(word1);

  if(hit.moduleMSPS == 100) {
    // 100-MSPS modules use a 15-bit CFD value and no source field.
    hit.cfdFailed = ((word2 >> 31) & 0x1) != 0;
    hit.cfdTriggerSource = 0;
    hit.cfd = static_cast<int>((word2 >> 16) & 0x7fff);

    hit.cfdCorrection =
      static_cast<double>(hit.cfd) / 32768.0 * 10.0;
  } else if(hit.moduleMSPS == 250) {
    // 250-MSPS modules use 14 CFD bits and one source bit.
    hit.cfdFailed = ((word2 >> 31) & 0x1) != 0;
    hit.cfdTriggerSource =
      static_cast<int>((word2 >> 30) & 0x1);
    hit.cfd = static_cast<int>((word2 >> 16) & 0x3fff);

    hit.cfdCorrection =
      (static_cast<double>(hit.cfd) / 16384.0 -
       static_cast<double>(hit.cfdTriggerSource)) * 4.0;
  } else if(hit.moduleMSPS == 500) {
    // 500-MSPS modules encode a three-bit source and 13-bit CFD.
    hit.cfdTriggerSource =
      static_cast<int>((word2 >> 29) & 0x7);
    hit.cfdFailed = hit.cfdTriggerSource == 7;
    hit.cfd = static_cast<int>((word2 >> 16) & 0x1fff);

    hit.cfdCorrection =
      (static_cast<double>(hit.cfd) / 8192.0 +
       static_cast<double>(hit.cfdTriggerSource) - 1.0) * 2.0;
  } else {
    return false;
  }

  hit.rawEnergy = static_cast<double>(word3 & 0xffff);
  hit.energy = hit.rawEnergy;

  hit.traceLength = static_cast<int>((word3 >> 16) & 0x7fff);
  hit.traceOutOfRange = ((word3 >> 31) & 0x1) != 0;

  // Preserve the decoded coarse timestamp for now. Spreadsheet timing
  // corrections will be introduced separately.
    // Convert the raw Pixie timestamp into nanoseconds before applying
  // detector-specific spreadsheet timing offsets.

  if(hit.moduleMSPS == 250) {
    hit.time = static_cast<double>(coarseTimestamp * 8);
  } else if(hit.moduleMSPS == 100 ||
            hit.moduleMSPS == 500) {
    hit.time = static_cast<double>(coarseTimestamp * 10);
  } else {
    return false;
  }

  hit.correctedTime = hit.time;
  hit.hasTimeCorrection = false;

  hit.energySums.clear();
  hit.qdc.clear();
  hit.hasExternalTimestamp = false;
  hit.externalTimestamp = 0;
  hit.trace.clear();

  const int extraWords = hit.headerLength - 4;
  std::size_t optionalWord = 4;

  const bool hasEnergySums =
    extraWords == 4  ||
    extraWords == 6  ||
    extraWords == 12 ||
    extraWords == 14;

  const bool hasQdcSums =
    extraWords == 8  ||
    extraWords == 10 ||
    extraWords == 12 ||
    extraWords == 14;

  const bool hasExternalTimestamp =
    extraWords == 2  ||
    extraWords == 6  ||
    extraWords == 10 ||
    extraWords == 14;

  if(hasEnergySums) {
    hit.energySums.reserve(4);

    for(std::size_t i = 0; i < 4; ++i) {
      hit.energySums.push_back(
        ReadLe32(data + optionalWord * sizeof(std::uint32_t))
      );
      optionalWord++;
    }
  }

  if(hasQdcSums) {
    hit.qdc.reserve(8);

    for(std::size_t i = 0; i < 8; ++i) {
      hit.qdc.push_back(
        static_cast<int>(
          ReadLe32(data + optionalWord * sizeof(std::uint32_t))
        )
      );
      optionalWord++;
    }
  }

  if(hasExternalTimestamp) {
    const std::uint32_t timestampLow =
      ReadLe32(data + optionalWord * sizeof(std::uint32_t));
    optionalWord++;

    const std::uint32_t timestampHigh =
      ReadLe32(data + optionalWord * sizeof(std::uint32_t)) &
      0xffff;
    optionalWord++;

    hit.externalTimestamp =
      (static_cast<std::uint64_t>(timestampHigh) << 32) |
      timestampLow;

    hit.hasExternalTimestamp = true;
  }

  if(optionalWord != static_cast<std::size_t>(hit.headerLength)) {
    return false;
  }

  const std::size_t traceWords =
    static_cast<std::size_t>(hit.traceLength) / 2;

  const std::size_t traceStartWord =
    static_cast<std::size_t>(hit.headerLength);

  if(traceStartWord + traceWords !=
     static_cast<std::size_t>(hit.eventLength)) {
    return false;
  }

  hit.trace.reserve(static_cast<std::size_t>(hit.traceLength));

  for(std::size_t i = 0; i < traceWords; ++i) {
    const std::uint32_t packedSamples =
      ReadLe32(
        data +
        (traceStartWord + i) * sizeof(std::uint32_t)
      );

    const unsigned short firstSample =
      static_cast<unsigned short>(packedSamples & 0xffff);

    const unsigned short secondSample =
      static_cast<unsigned short>((packedSamples >> 16) & 0xffff);

    hit.trace.push_back(firstSample);
    hit.trace.push_back(secondSample);
  }

  if(hit.trace.size() !=
     static_cast<std::size_t>(hit.traceLength)) {
    return false;
  }


   if(fDetectorMap) {
    const DetectorMapEntry* entry =
      fDetectorMap->FindByAddress(hit.address);

    if(entry) {
      hit.id = entry->number;
      hit.hasDetectorMapEntry = true;
      hit.detectorName = entry->name;

	hit.correctedTime =
	 hit.time + entry->time;
	hit.hasTimeCorrection = true;

      if(entry->gain != 0.0) {
        hit.calibratedEnergy =
          entry->offset + entry->gain * hit.rawEnergy;
        hit.hasEnergyCalibration = true;
      } else {
        // Preserve raw energy when no calibration is available.
        hit.calibratedEnergy = hit.rawEnergy;
        hit.hasEnergyCalibration = false;
      }
    } else {
      hit.id = -1;
      hit.hasDetectorMapEntry = false;
      hit.hasEnergyCalibration = false;
      hit.calibratedEnergy = hit.rawEnergy;

      fUnknownAddresses[hit.address]++;
    }
  } else {
    if(hit.slot >= 2) {
      hit.id =
        hit.crate * 256 +
        (hit.slot - 2) * 16 +
        hit.channel;
    } else {
      hit.id = -1;
    }

    hit.hasEnergyCalibration = false;
    hit.calibratedEnergy = hit.rawEnergy;
  }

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

  std::cout
    << "event,hit,id,address,crate,slot,channel,"
    << "energy,time,cfd,cfdCorrection,cfdFailed,cfdTriggerSource,"
    << "moduleMSPS,adcResolution,hardwareRevision,"
    << "headerLength,eventLength,traceLength,"
    << "energySumCount,qdcCount,"
    << "hasExternalTimestamp,externalTimestamp,"
    << "fragmentSource,nestedSource,"
    << "w0,w1,w2,w3,w4,w5\n";

  while(ReadNextPhysicsEvent(event)) {
    for(std::size_t i = 0; i < event.hits.size(); ++i) {
      const DdasHitRecord& hit = event.hits.at(i);

      std::cout
        << event.evID << ","
        << i << ","
        << hit.id << ","
        << hit.address << ","
        << hit.crate << ","
        << hit.slot << ","
        << hit.channel << ","
        << hit.rawEnergy << ","
        << hit.time << ","
        << hit.cfd << ","
        << hit.cfdCorrection << ","
        << hit.cfdFailed << ","
        << hit.cfdTriggerSource << ","
        << hit.moduleMSPS << ","
        << hit.adcResolution << ","
        << hit.hardwareRevision << ","
        << hit.headerLength << ","
        << hit.eventLength << ","
        << hit.traceLength << ","
        << hit.energySums.size() << ","
        << hit.qdc.size() << ","
        << hit.hasExternalTimestamp << ","
        << hit.externalTimestamp << ","
        << hit.fragmentSourceId << ","
        << hit.nestedSourceId << ","
        << hit.raw[0] << ","
        << hit.raw[1] << ","
        << hit.raw[2] << ","
        << hit.raw[3] << ","
        << hit.raw[4] << ","
        << hit.raw[5] << "\n";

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
