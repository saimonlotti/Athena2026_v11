#ifndef TESSD_h
#define TESSD_h 1

#include "G4VSensitiveDetector.hh"
#include "TESHit.hh"
#include "TESHitsCollection.hh"
#include "globals.hh"
#include "G4VProcess.hh"


class G4Step;
class G4HCofThisEvent;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

class TESSD : public G4VSensitiveDetector
{
  public:
      TESSD(G4String);
     ~TESSD();

      void Initialize(G4HCofThisEvent*);
      G4bool ProcessHits(G4Step*, G4TouchableHistory*);
      void EndOfEvent(G4HCofThisEvent*);

  private:
      TESHitsCollection* TESCollection;

};

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

#endif


