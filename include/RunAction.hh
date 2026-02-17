

#ifndef RunAction_h
#define RunAction_h 1

#include "G4UserRunAction.hh"
#include "globals.hh"
#include <fstream>

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

class G4Run;
class RunActionMessenger;

class RunAction : public G4UserRunAction
{
  public:
    RunAction();
   ~RunAction();

  public:
    void BeginOfRunAction(const G4Run*);
    void EndOfRunAction(const G4Run*);

    void SetTotalEvents(G4int totalEvents);
    G4int GetTotalEvents() const;

  // getter degli stream (EventAction userà questi)
  std::ofstream& TESStream()   { return fOutTES; }
  std::ofstream& ACDStream()   { return fOutACD; }
  std::ofstream& DummyStream() { return fOutDummy; }
  
  private:
    RunActionMessenger* fMessenger;
    G4int fTotalEvents;
      	std::ofstream fOutTES;
  	std::ofstream fOutACD;
  	std::ofstream fOutDummy;
  	
};

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

#endif




