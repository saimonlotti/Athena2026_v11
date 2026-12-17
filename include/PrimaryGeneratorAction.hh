#ifndef PrimaryGeneratorAction_h
#define PrimaryGeneratorAction_h 1

#include "G4VUserPrimaryGeneratorAction.hh"
#include "globals.hh"
#include <fstream>

class G4ParticleGun;
class G4Event;
class G4GenericMessenger;

class PrimaryGeneratorAction : public G4VUserPrimaryGeneratorAction
{
 public:
    PrimaryGeneratorAction();
    ~PrimaryGeneratorAction();


  public:
    void GeneratePrimaries(G4Event* anEvent);
    void SetRndmFlag(G4String val) { rndmFlag = val;}

  private:
    void SetParticle(G4String particleName);

    G4String      rndmFlag;  
    G4ParticleGun*  particleGun;
    G4GenericMessenger* fMessenger;

    std::ofstream fEnergies;  
};

#endif


