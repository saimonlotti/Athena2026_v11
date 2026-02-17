#ifndef SHIELDSD_h
#define SHIELDSD_h 1

#include "G4VSensitiveDetector.hh"
#include "SHIELDHit.hh"
#include "SHIELDHitsCollection.hh"
#include "globals.hh"
#include "G4VProcess.hh"


class G4Step;
class G4HCofThisEvent;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

class SHIELDSD : public G4VSensitiveDetector
{
  public:
      SHIELDSD(G4String);
     ~SHIELDSD();

      void Initialize(G4HCofThisEvent*);
      G4bool ProcessHits(G4Step*, G4TouchableHistory*);
      void EndOfEvent(G4HCofThisEvent*);

  private:
      SHIELDHitsCollection* SHIELDCollection;

};

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

#endif
