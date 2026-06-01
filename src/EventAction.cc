#include "EventAction.hh"
#include "RunAction.hh"

#include "ACDSD.hh"
#include "DummySD.hh"
#include "ACDHit.hh"
#include "DummyHit.hh"
#include "ACDHitsCollection.hh"
#include "DummyHitsCollection.hh"
#include "TESSD.hh"
#include "TESHit.hh"
#include "TESHitsCollection.hh"
//#include "BSCSD.hh"
//#include "BSCHit.hh"
//#include "BSCHitsCollection.hh"

#include "G4Event.hh"
#include "G4EventManager.hh"
#include "G4RunManager.hh"
#include "G4TrajectoryContainer.hh"
#include "G4Trajectory.hh"
#include "G4ios.hh"
#include "G4SDManager.hh"
#include "G4UnitsTable.hh"
#include "G4SystemOfUnits.hh"
#include "G4PhysicalConstants.hh"

#include <chrono>
#include <iostream>
#include <fstream>
#include <iomanip>
#include <string>
#include <sstream>



// Helper function to write a string in binary format
// It writes first the length (as an int) and then the characters.
void WriteString(std::ofstream &out, const std::string &str) {
    int len = str.size();
    out.write(reinterpret_cast<const char*>(&len), sizeof(int));
    if(len > 0)
      out.write(str.c_str(), len);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

EventAction::EventAction(RunAction* runAction)
  : ACDhitsCollectionIndex(-1),
    DummyhitsCollectionIndex(-1),
    TEShitsCollectionIndex(-1),
    //BSChitsCollectionIndex(-1),
    cpuTime(0),
    fStartTime(std::chrono::system_clock::now()),
    fRunAction(runAction)
{}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

EventAction::~EventAction() {}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void EventAction::BeginOfEventAction(const G4Event*)
{}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void EventAction::EndOfEventAction(const G4Event* evt)
{
    // Retrieve event information
    G4int evt_id = evt->GetEventID();
    G4int TotalEvents = fRunAction->GetTotalEvents();

    // For progress printing later
    if (evt_id == 0) {
        fStartTime = std::chrono::system_clock::now();
    }

    // Get trajectory information (if needed)
    G4TrajectoryContainer* trajectoryContainer = evt->GetTrajectoryContainer();
    G4int n_trajectories = (trajectoryContainer) ? trajectoryContainer->entries() : 0;
    (void)n_trajectories; // suppress unused-variable warning when trajectories aren't used

    // Get hits collection IDs (only once per run)
    if(ACDhitsCollectionIndex < 0) {
        ACDhitsCollectionIndex = G4SDManager::GetSDMpointer()->GetCollectionID("ACDCollection");
    }
    if(DummyhitsCollectionIndex < 0) {
        DummyhitsCollectionIndex = G4SDManager::GetSDMpointer()->GetCollectionID("DummyCollection");
    }
    if(TEShitsCollectionIndex < 0) {
        TEShitsCollectionIndex = G4SDManager::GetSDMpointer()->GetCollectionID("TESCollection");
    }
    // if(BSChitsCollectionIndex < 0) {
    //    BSChitsCollectionIndex = G4SDManager::GetSDMpointer()->GetCollectionID("BSCCollection");
    // }

    // Retrieve the hit collections for this event
    G4HCofThisEvent* HCE = evt->GetHCofThisEvent();
    ACDHitsCollection* ACDCollection = nullptr;
    DummyHitsCollection* DummyCollection = nullptr;
    TESHitsCollection* TESCollection = nullptr;
    // BSCHitsCollection* BSCCollection = nullptr;

    if(HCE) {
        ACDCollection   = static_cast<ACDHitsCollection*>(HCE->GetHC(ACDhitsCollectionIndex));
        DummyCollection = static_cast<DummyHitsCollection*>(HCE->GetHC(DummyhitsCollectionIndex));
        TESCollection   = static_cast<TESHitsCollection*>(HCE->GetHC(TEShitsCollectionIndex));
        // BSCCollection  = static_cast<BSCHitsCollection*>(HCE->GetHC(BSChitsCollectionIndex));
    }

    G4double totalEdep = 0;

    // ----- Process TES Hits -----
    if(TESCollection) {
        int numberHits = TESCollection->entries();
        // Open  file for TES hits in append mode
        
        auto& outTES = fRunAction->TESStream();
       if(!outTES) {
            G4cerr << "Cannot open outputTES.dat" << G4endl;
        } else {
            for (int i = 0; i < numberHits; i++) {
                TESHit* hit = (*TESCollection)[i];
                // Get hit information
                G4ThreeVector Position = hit->GetPos();
                G4double Edep            = hit->GetEdep();
                totalEdep += Edep;
                G4String particlename    = hit->GetParticleName();
                G4int ParticleID         = hit->GetParticleID();
                G4int ParentParticleID   = hit->GetParentParticleID();
                G4double KinEPreStep     = hit->GetKineticEnergyPreStep();
                G4double KinE            = hit->GetKineticEnergy();
                G4String VertexVolume    = hit->GetLogicalVolumeAtVertexName();
                G4double VertexKinE      = hit->GetVertexKineticEnergy();
                G4String CProcessName    = hit->GetCreatorProcessName();
                G4double num             = hit->GetChamberNb();
                G4double Gtime           = hit->GetGlobalTime();


                // Only write hit if there is non-zero energy deposit
                if(Edep != 0) {
        
         
                      outTES
		      << evt_id << '\t'
		      << particlename << '\t'
		      << ParticleID << '\t'
		      << ParentParticleID << '\t'
		      << KinEPreStep << '\t'
		      << Edep       << '\t'
		      << KinE       << '\t'
		      << VertexVolume << '\t'
		      << VertexKinE << '\t'
		      << CProcessName << '\t'
		      << num << '\t'
		      //<< Position.getZ() << '\t' //temp to check surface position in absolute coordinates
		      << Gtime
		      << '\n';
                }
            }

        }
    }

    // ----- Process ACD Hits -----
    if(ACDCollection) {
        int numberHits = ACDCollection->entries();
	auto& outACD = fRunAction->ACDStream();
        if(!outACD) {
            G4cerr << "Cannot open outputACD.dat" << G4endl;
        } else {
            for (int i = 0; i < numberHits; i++) {
                ACDHit* hit = (*ACDCollection)[i];
                G4ThreeVector Position = hit->GetPos();
                G4double Edep            = hit->GetEdep();
                totalEdep += Edep;
                G4String particlename    = hit->GetParticleName();
                G4int ParticleID         = hit->GetParticleID();
                G4int ParentParticleID   = hit->GetParentParticleID();
                G4double KinEPreStep     = hit->GetKineticEnergyPreStep();
                G4double KinE            = hit->GetKineticEnergy();
                G4String VertexVolume    = hit->GetLogicalVolumeAtVertexName();
                G4String CProcessName    = hit->GetCreatorProcessName();
                G4String Volume          = hit->GetVolume();
                G4double Gtime           = hit->GetGlobalTime();

                  if(Edep != 0) {
                  outACD
		  << evt_id << '\t'
		  << particlename << '\t'
		  << ParticleID << '\t'
		  << ParentParticleID << '\t'
		  << KinEPreStep << '\t'
		  << Edep  << '\t'
		  << KinE  << '\t'
		  << VertexVolume << '\t'
		  << CProcessName << '\t'
		  << Volume << '\t'
          //<< Position.getZ() << '\t' //temp to check surface position in absolute coordinates
		  << Gtime
		  << '\n';
		  }
            }
        }
    } else {
        G4cout << "ACDCollection is null" << G4endl;
    }

    // ----- Process Dummy Hits -----
    if(DummyCollection) {
        int numberHits = DummyCollection->entries();
	auto& outDummy = fRunAction->DummyStream();
        if(!outDummy) {
            G4cerr << "Cannot open outputDummy.dat" << G4endl;
        } else {
            for (int i = 0; i < numberHits; i++) {
                DummyHit* hit = (*DummyCollection)[i];
                G4ThreeVector Position = hit->GetPos();
                G4ThreeVector Momentum = hit->GetMomentumDirection();
                G4int ParticleId       = hit->GetParticleID();
                G4String ParticleName  = hit->GetParticleName();
                G4double EPreStep      = hit->GetKineticEnergyPreStep();
                G4double Edep          = hit->GetEdep();
                G4String DetectorName  = hit->GetVolume();
                G4double GlobalTime    = hit->GetGlobalTime();

                // For Dummy hits we also record the momentum and position vectors.
                // Write information 
                
                outDummy
		  << evt_id << '\t'
		  << ParticleName << '\t'
		  << ParticleId << '\t'
		  << Position.getX()<< '\t'
		  << Position.getY()<< '\t'
		  << Position.getZ()<< '\t'
		  << EPreStep << '\t'
		  << Edep    << '\t'
		  << Momentum.getX() << '\t'
		  << Momentum.getY() << '\t'
		  << Momentum.getZ() << '\t'
		  << DetectorName << '\t'
		  << GlobalTime
		  << '\n';
                
                
            }
        }
    } else {
        G4cout << "DummyCollection is null" << G4endl;
    }

  

    // ----- Progress printing -----
    if (evt_id % 5000 == 0) {
        auto now = std::chrono::system_clock::now();
        std::chrono::duration<G4double> elapsedSeconds = now - fStartTime;
        G4double eventsPerSecond = evt_id / elapsedSeconds.count();
        G4double remainingEvents = TotalEvents - evt_id;
        G4double remainingTime = remainingEvents / eventsPerSecond;

        G4int hours = static_cast<G4int>(remainingTime) / 3600;
        G4int minutes = (static_cast<G4int>(remainingTime) % 3600) / 60;
        G4int seconds = static_cast<G4int>(remainingTime) % 60;

        G4int progress = static_cast<G4int>((G4double(evt_id) / TotalEvents) * 100);
        G4int barWidth = 50; // Width of the progress bar
        G4int pos = (progress * barWidth) / 100;

        G4cout << "\rSimulation Progress: " << progress << "% [";
        for (G4int i = 0; i < barWidth; ++i) {
            if (i < pos) G4cout << "#";
            else if (i == pos) G4cout << ">";
            else G4cout << "-";
        }
        G4cout << "] Estimated Time Left: "
               << std::setw(2) << std::setfill('0') << hours << ":"
               << std::setw(2) << std::setfill('0') << minutes << ":"
               << std::setw(2) << std::setfill('0') << seconds << " (hh:mm:ss)" << std::flush;
    }

    // ----- Write last event ID to text file -----
    if (evt_id == TotalEvents - 1)
    {
        std::ofstream out("last_event.txt");
        if(!out) {
            G4cerr << "Cannot open last_event.txt" << G4endl;
        } else {
            out << evt_id << std::endl;
            out.close();
        }
    }

}
