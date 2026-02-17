#ifndef ACDSD_h
#define ACDSD_h 1

#include "G4VSensitiveDetector.hh"
#include "ACDHit.hh"
#include "ACDHitsCollection.hh"
#include "globals.hh"
#include "G4VProcess.hh"


class G4Step;
class G4HCofThisEvent;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

class ACDSD : public G4VSensitiveDetector
{
  public:
      ACDSD(G4String);
     ~ACDSD();

      void Initialize(G4HCofThisEvent*);
      G4bool ProcessHits(G4Step*, G4TouchableHistory*);
      void EndOfEvent(G4HCofThisEvent*);

  private:
      ACDHitsCollection* ACDCollection;

};

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

#endif
