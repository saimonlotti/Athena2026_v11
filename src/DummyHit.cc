#include "DummyHit.hh"
#include "G4UnitsTable.hh"
#include "G4VVisManager.hh"
#include "G4Circle.hh"
#include "G4Colour.hh"
#include "G4VisAttributes.hh"
#include "DummySD.hh"

#include <iostream>
#include <fstream>

G4Allocator<DummyHit> DummyHitAllocator;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

DummyHit::DummyHit() {}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

DummyHit::~DummyHit() {}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

DummyHit::DummyHit(const DummyHit& right)
  : G4VHit()

{
  trackID   = right.trackID;
  //chamberNb = right.chamberNb;
  edep      = right.edep;
  pos       = right.pos;
  mom       = right.mom;

//G4int evt_id = evt->GetEventID();
ParticleName=right.ParticleName;
ParticleID=right.ParticleID;
ParentParticleID=right.ParentParticleID;
ProcessName=right.ProcessName;
VKinE=right.VKinE;
KinE=right.KinE;
KinEPreStep=right.KinEPreStep;
CProcessName=right.CProcessName;
VerVol=right.VerVol;
Vol=right.Vol;
Gtime=right.Gtime;

VPos=right.VPos;
VMom=right.VMom;


}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

const DummyHit& DummyHit::operator=(const DummyHit& right)
{
  trackID   = right.trackID;
  edep      = right.edep;
  pos       = right.pos;

ParticleName=right.ParticleName;
ParticleID=right.ParticleID;
ParentParticleID=right.ParentParticleID;
ProcessName=right.ProcessName;
VKinE=right.VKinE;
KinE=right.KinE;
KinEPreStep=right.KinEPreStep;
CProcessName=right.CProcessName;
VerVol=right.VerVol;
Vol=right.Vol;
Gtime=right.Gtime;

VPos=right.VPos;
VMom=right.VMom;

num=right.num;
MotherNum=right.MotherNum;

  return *this;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

G4int DummyHit::operator==(const DummyHit& right) const
{
  return (this==&right) ? 1 : 0;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void DummyHit::Draw()
{
  G4VVisManager* pVVisManager = G4VVisManager::GetConcreteInstance();
  if(pVVisManager)
  {
    G4Circle circle(pos);
    circle.SetScreenSize(2.);
    circle.SetFillStyle(G4Circle::filled);
    G4Colour colour(1.,0.,0.);
    G4VisAttributes attribs(colour);
    circle.SetVisAttributes(attribs);
    pVVisManager->Draw(circle);
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void DummyHit::Print()
{
  G4cout << "  trackID: " << trackID  << "  energy deposit: " << G4BestUnit(edep,"Energy")
	 << "  position: " << G4BestUnit(pos,"Length") << G4endl;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
