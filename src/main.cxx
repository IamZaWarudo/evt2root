
#include "ChannelMap.h"
#include "EvtReader.h"
#include "RootTreeWriter.h"

#include <chrono>
#include <filesystem>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>

namespace {
  void PrintUsage(const char* programName) {
    std::cerr
      << "Usage:\n"
      << "  " << programName << " convert input.evt output.root channel_map.txt [--max-events N]\n"
      << "  " << programName << " inspect input.evt [--items N]\n"
      << "  " << programName << " rawscan input.evt [--max-events N]\n"
      << "  " << programName << " scan input.evt [--max-events N]\n"
      << "  " << programName << " makemap input.evt output_map.txt [--max-events N]\n"
      << "\n"
      << "Developer/debug:\n"
      << "  " << programName << " fake output.root [--events N]\n";
  }

  unsigned long long ParseCount(const char* text) {
    return std::strtoull(text, nullptr, 10);
  }

  unsigned long long OptionCount(int argc,
                                char** argv,
                                int start,
                                const std::string& optionName,
                                unsigned long long defaultValue) {
    for(int i = start; i + 1 < argc; ++i) {
      if(argv[i] == optionName) {
        return ParseCount(argv[i + 1]);
      }
    }

    return defaultValue;
  }

  bool WantsHelp(int argc, char** argv) {
    if(argc < 2) {
      return true;
    }

    const std::string arg = argv[1];
    return arg == "-h" || arg == "--help" || arg == "help";
  }

  int RunFakeMode(const std::string& outputPath, unsigned long long events) {
    RootTreeWriter writer(outputPath);

    for(unsigned long long eventId = 0; eventId < events; ++eventId) {
      writer.FillFakeEvent(eventId);
    }

    writer.Close();

    std::cout << "Wrote " << outputPath << "\n";
    return 0;
  }

  int RunInspectMode(const std::string& inputPath, std::size_t items) {
    EvtReader reader(inputPath);
    reader.PrintItems(items);
    return 0;
  }

  int RunScanMode(const std::string& inputPath, std::size_t maxEvents) {
    EvtReader reader(inputPath);
    reader.ScanPhysicsHits(maxEvents);
    return 0;
  }

  int RunRawScanMode(const std::string& inputPath, std::size_t maxEvents) {
    EvtReader reader(inputPath);
    reader.ScanRawHits(maxEvents);
    return 0;
  }

  int RunMakeMapMode(const std::string& inputPath,
                     const std::string& outputPath,
                     unsigned long long maxEvents) {
    EvtReader reader(inputPath);

    std::map<std::uint32_t, unsigned long long> counts;
    DdasEventRecord event;
    unsigned long long events = 0;

    while(reader.ReadNextPhysicsEvent(event)) {
      for(const DdasHitRecord& hit : event.hits) {
        counts[hit.raw[1]]++;
      }

      events++;
      if(maxEvents > 0 && events >= maxEvents) {
        break;
      }
    }

    std::ofstream output(outputPath);
    if(!output.is_open()) {
      throw std::runtime_error("Could not create channel map template: " + outputPath);
    }

    output << "# rawKey betasortId label count\n";

    for(const auto& entry : counts) {
      output << "0x"
             << std::hex << std::setw(8) << std::setfill('0') << entry.first
             << std::dec << std::setfill(' ')
             << " -1 TODO "
             << entry.second
             << "\n";
    }

    std::cout << "Scanned " << events << " events\n"
              << "Found " << counts.size() << " raw channel keys\n"
              << "Wrote " << outputPath << "\n";

    return 0;
  }

  std::string RootOutputPath(const std::string& outputPath) {
    namespace fs = std::filesystem;

    const fs::path outDir("rootOutput");
    fs::create_directories(outDir);

    fs::path requested(outputPath);

    if(requested.has_parent_path()) {
      return requested.string();
    }

    return (outDir / requested.filename()).string();
  }

  bool ShouldPrintProgress(std::chrono::steady_clock::time_point& lastPrint) {
    const auto now = std::chrono::steady_clock::now();

    if(now - lastPrint < std::chrono::milliseconds(250)) {
      return false;
    }

    lastPrint = now;
    return true;
  }


  int RunConvertMode(const std::string& inputPath,
                     const std::string& outputPath,
                     const std::string& channelMapPath,
                     unsigned long long maxEvents) {
    ChannelMap channelMap;
    channelMap.Load(channelMapPath);

    EvtReader reader(inputPath, &channelMap);

    const std::string finalOutputPath = RootOutputPath(outputPath);
    RootTreeWriter writer(finalOutputPath);

    DdasEventRecord event;
    unsigned long long written = 0;
    auto lastPrint = std::chrono::steady_clock::now();

    std::cout << "Converted events: 0" << std::flush;

    while(reader.ReadNextPhysicsEvent(event)) {
 	 writer.FillEvent(event);
 	 written++;

  	 if(ShouldPrintProgress(lastPrint)) {
    	   std::cout << "\rConverted events: " << written << std::flush;
         }

 	 if(maxEvents > 0 && written >= maxEvents) {
  	   break;
 	  }
	}	

std::cout << "\rConverted events: " << written << "\n";

writer.Close();

    std::cout << "Converted " << written << " events\n"
              << "Input:  " << inputPath << "\n"
              << "Output: " << finalOutputPath << "\n";

    return 0;
  }
}

int main(int argc, char** argv) {
  try {
    if(WantsHelp(argc, argv)) {
      PrintUsage(argv[0]);
      return argc < 2 ? 1 : 0;
    }

    const std::string mode = argv[1];

    if(mode == "convert") {
      if(argc < 5) {
        PrintUsage(argv[0]);
        return 1;
      }

      const unsigned long long maxEvents =
        OptionCount(argc, argv, 5, "--max-events", 0);

      return RunConvertMode(argv[2], argv[3], argv[4], maxEvents);
    }

    if(mode == "inspect") {
      if(argc < 3) {
        PrintUsage(argv[0]);
        return 1;
      }

      const std::size_t items =
        static_cast<std::size_t>(OptionCount(argc, argv, 3, "--items", 10));

      return RunInspectMode(argv[2], items);
    }

    if(mode == "rawscan") {
      if(argc < 3) {
        PrintUsage(argv[0]);
        return 1;
      }

      const std::size_t maxEvents =
        static_cast<std::size_t>(OptionCount(argc, argv, 3, "--max-events", 100));

      return RunRawScanMode(argv[2], maxEvents);
    }

    if(mode == "scan") {
      if(argc < 3) {
        PrintUsage(argv[0]);
        return 1;
      }

      const std::size_t maxEvents =
        static_cast<std::size_t>(OptionCount(argc, argv, 3, "--max-events", 100));

      return RunScanMode(argv[2], maxEvents);
    }

    if(mode == "makemap") {
      if(argc < 4) {
        PrintUsage(argv[0]);
        return 1;
      }

      const unsigned long long maxEvents =
        OptionCount(argc, argv, 4, "--max-events", 0);

      return RunMakeMapMode(argv[2], argv[3], maxEvents);
    }

    if(mode == "fake") {
      if(argc < 3) {
        PrintUsage(argv[0]);
        return 1;
      }

      const unsigned long long events =
        OptionCount(argc, argv, 3, "--events", 1000);

      return RunFakeMode(argv[2], events);
    }

    PrintUsage(argv[0]);
    return 1;
  } catch(const std::exception& err) {
    std::cerr << "ERROR: " << err.what() << "\n";
    return 1;
  }
}
