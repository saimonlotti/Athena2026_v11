#include "TESHit.hh"
#include "G4UnitsTable.hh"
#include "G4VVisManager.hh"
#include "G4Circle.hh"
#include "G4Colour.hh"
#include "G4VisAttributes.hh"

G4Allocator<TESHit> TESHitAllocator;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

TESHit::TESHit() {}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

TESHit::~TESHit() {}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

TESHit::TESHit(const TESHit& right)
  : G4VHit()

{
  trackID   = right.trackID;
  chamberNb = right.chamberNb;
  edep      = right.edep;
  pos       = right.pos;

ParticleName=right.ParticleName;
ParticleID=right.ParticleID;
ParentParticleID=right.ParentParticleID;
ProcessName=right.ProcessName;
CProcessName=right.CProcessName;
KinE=right.KinE;

KinEPreStep=right.KinEPreStep;
VerVol=right.VerVol;
VertexKinE=right.VertexKinE;
Gtime=right.Gtime;

num=right.num;
MotherNum=right.MotherNum;

num=right.num;
MotherNum=right.MotherNum;

preDir=right.preDir;
postDir=right.postDir;

//deltaMom=right.deltaMom;

}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

const TESHit& TESHit::operator=(const TESHit& right)
{
  trackID   = right.trackID;
  chamberNb = right.chamberNb;
  edep      = right.edep;
  pos       = right.pos;

ParticleName=right.ParticleName;
ParticleID=right.ParticleID;
ParentParticleID=right.ParentParticleID;
ProcessName=right.ProcessName;
CProcessName=right.CProcessName;
KinE=right.KinE;
VertexKinE=right.VertexKinE;
Gtime=right.Gtime;
KinEPreStep=right.KinEPreStep;
VerVol=right.VerVol;

preDir=right.preDir;
postDir=right.postDir;

//deltaMom=right.deltaMom;

  return *this;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

G4int TESHit::operator==(const TESHit& right) const
{
  return (this==&right) ? 1 : 0;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void TESHit::Draw()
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

void TESHit::Print()
{
  G4cout << "  trackID: " << trackID  << "  energy deposit: " << G4BestUnit(edep,"Energy")
	 << "  position: " << G4BestUnit(pos,"Length") << G4endl;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
