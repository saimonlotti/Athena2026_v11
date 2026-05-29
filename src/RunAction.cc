
#include "RunAction.hh"
#include "RunActionMessenger.hh"
#include "G4RunManager.hh"
#include "G4Run.hh"
#include "G4ios.hh"

#include <ios>      // std::ios::app
#include <string>

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

RunAction::RunAction()
  : G4UserRunAction(), fTotalEvents(0) {
    fMessenger = new RunActionMessenger(this);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

RunAction::~RunAction()
{
  delete fMessenger;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void RunAction::BeginOfRunAction(const G4Run* aRun)
{
  (void)aRun; // suppress unused-parameter warning
  //G4cout << "### Run " << aRun->GetRunID() << " start." << G4endl;

// Apri in append testo
  fOutTES.open("outputTES.dat", std::ios::out | std::ios::app);
  fOutACD.open("outputACD.dat", std::ios::out | std::ios::app);
  //fOutDummy.open("outputDummy.dat", std::ios::out | std::ios::app);

  if(!fOutTES)   G4cerr << "Cannot open outputTES.dat" << G4endl;
  if(!fOutACD)   G4cerr << "Cannot open outputACD.dat" << G4endl;
  //if(!fOutDummy) G4cerr << "Cannot open outputDummy.dat" << G4endl;
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void RunAction::EndOfRunAction(const G4Run*)
{   
  if (fOutTES.is_open())   fOutTES.close();
  if (fOutACD.is_open())   fOutACD.close();
  if (fOutDummy.is_open()) fOutDummy.close();
  
  }

void RunAction::SetTotalEvents(G4int totalEvents) {
    fTotalEvents = totalEvents;
}

G4int RunAction::GetTotalEvents() const {
    return fTotalEvents;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......


