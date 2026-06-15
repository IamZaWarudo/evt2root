#ifndef ROOT_TREE_WRITER_H
#define ROOT_TREE_WRITER_H

#include "EvtReader.h"

#include <string>
#include <vector>

class TFile;
class TTree;

class RootTreeWriter {
public:
  explicit RootTreeWriter(const std::string& outputPath);
  ~RootTreeWriter();

  void FillFakeEvent(unsigned long long eventId);
  void FillEvent(const DdasEventRecord& event);
  void Close();

private:
  TFile* fFile = nullptr;
  TTree* fTree = nullptr;

  unsigned long long evID = 0;
  int multi = 0;

  std::vector<int> id;
  std::vector<double> e;
  std::vector<double> e_t;
  std::vector<int> cfd;
  std::vector<int> pileup;
  std::vector<std::vector<int>> qdc;
  std::vector<int> traceLength;
  std::vector<std::vector<unsigned short>> trace;

  void ClearEvent();
};

#endif

