#ifndef ROOT_TREE_WRITER_H
#define ROOT_TREE_WRITER_H

#include "EvtReader.h"

#include <string>
#include <vector>

enum class EnergyMode {
  Raw,
  Calibrated
};

class TFile;
class TTree;

class RootTreeWriter {
public:
  RootTreeWriter(const std::string& outputPath,
		 EnergyMode energyMode = EnergyMode::Raw);
  ~RootTreeWriter();  

  void FillFakeEvent(unsigned long long eventId);
  void FillEvent(const DdasEventRecord& event);
  void Close();

private:
  TFile* fFile = nullptr;
  TTree* fTree = nullptr;
  EnergyMode fEnergyMode = EnergyMode::Raw;

  unsigned long long evID = 0;
  int multi = 0;

  std::vector<int> id;
  std::vector<double> e;
  std::vector<double> e_t;
  std::vector<double> correctedTime;
  std::vector<int> cfd;
  std::vector<int> pileup;
  std::vector<std::vector<int>> qdc;
  std::vector<int> traceLength;
  std::vector<std::vector<unsigned short>> trace;

  void ClearEvent();
};

#endif

