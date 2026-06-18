#include "RootTreeWriter.h"

#include <stdexcept>

#include <TFile.h>
#include <TTree.h>

RootTreeWriter::RootTreeWriter(const std::string& outputPath,
				EnergyMode energyMode) 
  : fEnergyMode(energyMode) 
  {
  fFile = new TFile(outputPath.c_str(), "recreate");
  if(!fFile || !fFile->IsOpen()) {
    throw std::runtime_error("Could not create output ROOT file: " + outputPath);
  }

  fTree = new TTree("tree", "DDAS event tree");

  fTree->Branch("evID", &evID);
  fTree->Branch("multi", &multi);
  fTree->Branch("id", &id);
  fTree->Branch("e", &e);
  fTree->Branch("e_t", &e_t);
  fTree->Branch("correctedTime", &correctedTime);
  fTree->Branch("cfd", &cfd);
  fTree->Branch("pileup", &pileup);
  fTree->Branch("qdc", &qdc);
  fTree->Branch("traceLength", &traceLength);
  fTree->Branch("trace", &trace);
}

RootTreeWriter::~RootTreeWriter() {
  Close();
}

void RootTreeWriter::ClearEvent() {
  multi = 0;

  id.clear();
  e.clear();
  e_t.clear();
  correctedTime.clear();
  cfd.clear();
  pileup.clear();
  qdc.clear();
  traceLength.clear();
  trace.clear();
}

void RootTreeWriter::FillFakeEvent(unsigned long long eventId) {
  ClearEvent();

  evID = eventId;
  multi = 2;

  id.push_back(256);
  e.push_back(1332.0);
  e_t.push_back(1000000.0 + eventId * 100.0);
  correctedTime.push_back(1000000.0 + eventId * 100.0);
  cfd.push_back(0);
  pileup.push_back(0);
  qdc.push_back({10, 20, 30, 40});
  traceLength.push_back(4);
  trace.push_back({100, 105, 98, 96});

  id.push_back(257);
  e.push_back(1173.0);
  e_t.push_back(1000025.0 + eventId * 100.0);
  correctedTime.push_back(1000025.0 + eventId * 100.0);
  cfd.push_back(128);
  pileup.push_back(0);
  qdc.push_back({11, 21, 31, 41});
  traceLength.push_back(4);
  trace.push_back({99, 103, 97, 95});

  fTree->Fill();
}

void RootTreeWriter::FillEvent(const DdasEventRecord& event) {
  ClearEvent();

  evID = event.evID;
  multi = static_cast<int>(event.hits.size());

  for(const DdasHitRecord& hit : event.hits) {
    id.push_back(hit.id);
   
    if(fEnergyMode == EnergyMode::Calibrated) {
	e.push_back(hit.calibratedEnergy);
    } else {
	e.push_back(hit.rawEnergy);
    }

    e_t.push_back(hit.time);
    correctedTime.push_back(hit.correctedTime);
    cfd.push_back(hit.cfd);
    pileup.push_back(hit.pileup);
    qdc.push_back(hit.qdc);
    traceLength.push_back(static_cast<int>(hit.trace.size()));
    trace.push_back(hit.trace);
  }

  fTree->Fill();
}

void RootTreeWriter::Close() {
  if(!fFile) {
    return;
  }

  fFile->cd();
  fTree->Write();
  fFile->Close();

  delete fFile;
  fFile = nullptr;
  fTree = nullptr;
}
