#ifndef BSCHit_h
#define BSCHit_h 1

#include "G4VHit.hh"
#include "G4THitsCollection.hh"
#include "G4Allocator.hh"
#include "G4ThreeVector.hh"

using std::cout;
using std::fstream;
using std::ios;
using std::endl;
using std::ofstream;


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

class BSCHit : public G4VHit
{
  public:

      using G4VHit::operator==;

      BSCHit();
     ~BSCHit();
      BSCHit(const BSCHit&);
      const BSCHit& operator=(const BSCHit&);
      G4int operator==(const BSCHit&) const;

      inline void* operator new(size_t);
      inline void  operator delete(void*);

      void Draw() override;
      void Print() override;

  public:
  
      void SetTrackID  (G4int track)      { trackID = track; };
    // void SetChamberNb(G4int chamb)      { chamberNb = chamb; };  
      void SetEdep     (G4double de)      { edep = de; };
      void SetPos      (G4ThreeVector xyz){ pos = xyz; };
      
      G4int GetTrackID()    { return trackID; };
    //G4int GetChamberNb()  { return chamberNb; };
      G4double GetEdep()    { return edep; };      
      G4ThreeVector GetPos(){ return pos; };
      
//functions that take info on the particle
inline void SetParticleName(G4String name) { ParticleName=name;}
inline void SetParticleID(G4int ID) {ParticleID=ID;}
inline void SetParentParticleID(G4int ParentID) {ParentParticleID=ParentID;}
inline G4String GetParticleName() {return ParticleName;}
inline G4int GetParticleID() {return ParticleID;}
inline G4int GetParentParticleID() {return ParentParticleID;}

inline void SetProcessName(G4String nome) { ProcessName=nome;}
inline G4String GetProcessName() {return ProcessName;}

inline void SetKineticEnergy(G4double KineticEnergy) { KinE=KineticEnergy;}
inline G4double GetKineticEnergy() {return KinE;}

inline void SetKineticEnergyPreStep(G4double KineticEnergyPreStep) { KinEPreStep=KineticEnergyPreStep;}
inline G4double GetKineticEnergyPreStep() {return KinEPreStep;}

inline void SetCreatorProcessName(G4String Cnome) { CProcessName=Cnome;}
inline G4String GetCreatorProcessName() {return CProcessName;}

inline void SetLogicalVolumeAtVertexName(G4String VertexVolume) { VerVol=VertexVolume;}
inline G4String GetLogicalVolumeAtVertexName() {return VerVol;}

inline void SetVertexKineticEnergy(G4double VertexKineticEnergy) { VertexKinE=VertexKineticEnergy;}
inline G4double GetVertexKineticEnergy() {return VertexKinE;}

inline void SetGlobalTime(G4double GlobalTime) { Gtime=GlobalTime;}
inline G4double GetGlobalTime() {return Gtime;}

//functions that take info on the pixel

inline void SetChamberNb (G4int ChamberNb) { num=ChamberNb;}
inline G4int GetChamberNb () { return num;}
inline void SetMotherChamberNb (G4int MotherChamberNb) { MotherNum=MotherChamberNb;}
inline G4int GetMotherChamberNb () { return MotherNum;}


  private:
  
      G4int         trackID;
    //G4int         chamberNb;
      G4double      edep;
      G4ThreeVector pos;

//info on the particle
G4String ParticleName;
G4int ParticleID;
G4int ParentParticleID;
G4String ProcessName;
G4String CProcessName;
G4double KinE;
G4double KinEPreStep;
G4String VerVol;
G4double VertexKinE;
G4double Gtime;

//info on the pxl
G4int num;
G4int MotherNum;

};

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

typedef G4THitsCollection<BSCHit> BSCHitsCollection;

extern G4Allocator<BSCHit> BSCHitAllocator;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

inline void* BSCHit::operator new(size_t)
{
  void *aHit;
  aHit = (void *) BSCHitAllocator.MallocSingle();
  return aHit;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

inline void BSCHit::operator delete(void *aHit)
{
  BSCHitAllocator.FreeSingle((BSCHit*) aHit);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

#endif
