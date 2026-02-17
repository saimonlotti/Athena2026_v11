#ifndef DummySD_h
#define DummySD_h 1

#include "G4VSensitiveDetector.hh"
#include "DummyHit.hh"
#include "DummyHitsCollection.hh"
#include "globals.hh"
#include "G4VProcess.hh"


class G4Step;
class G4HCofThisEvent;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

class DummySD : public G4VSensitiveDetector
{
  public:
      DummySD(G4String);
     ~DummySD();

      void Initialize(G4HCofThisEvent*);
      G4bool ProcessHits(G4Step*, G4TouchableHistory*);
      void EndOfEvent(G4HCofThisEvent*);

  private:
      DummyHitsCollection* DummyCollection;

};

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

#endif