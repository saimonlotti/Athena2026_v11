#ifndef BSCSD_h
#define BSCSD_h 1

#include "G4VSensitiveDetector.hh"
#include "BSCHit.hh"
#include "BSCHitsCollection.hh"
#include "globals.hh"
#include "G4VProcess.hh"


class G4Step;
class G4HCofThisEvent;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

class BSCSD : public G4VSensitiveDetector
{
  public:
      BSCSD(G4String);
     ~BSCSD();

      void Initialize(G4HCofThisEvent*);
      G4bool ProcessHits(G4Step*, G4TouchableHistory*);
      void EndOfEvent(G4HCofThisEvent*);

  private:
      BSCHitsCollection* BSCCollection;

};

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

#endif
