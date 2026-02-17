#include "BSCHit.hh"
#include "G4UnitsTable.hh"
#include "G4VVisManager.hh"
#include "G4Circle.hh"
#include "G4Colour.hh"
#include "G4VisAttributes.hh"

G4Allocator<BSCHit> BSCHitAllocator;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

BSCHit::BSCHit() {}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

BSCHit::~BSCHit() {}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

BSCHit::BSCHit(const BSCHit& right)
  : G4VHit()

{
  trackID   = right.trackID;
  //chamberNb = right.chamberNb;
  edep      = right.edep;
  pos       = right.pos;

ParticleName=right.ParticleName;
ParticleID=right.ParticleID;
ParentParticleID=right.ParentParticleID;
ProcessName=right.ProcessName;
KinE=right.KinE;
VertexKinE=right.VertexKinE;
KinEPreStep=right.KinEPreStep;
CProcessName=right.CProcessName;
VerVol=right.VerVol;
Gtime=right.Gtime;

num=right.num;
MotherNum=right.MotherNum;



}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

const BSCHit& BSCHit::operator=(const BSCHit& right)
{
  trackID   = right.trackID;
  // chamberNb = right.chamberNb;
  edep      = right.edep;
  pos       = right.pos;

ParticleName=right.ParticleName;
ParticleID=right.ParticleID;
ParentParticleID=right.ParentParticleID;
ProcessName=right.ProcessName;
KinE=right.KinE;
KinEPreStep=right.KinEPreStep;
CProcessName=right.CProcessName;
VerVol=right.VerVol;
Gtime=right.Gtime;
VertexKinE=right.VertexKinE;
num=right.num;
MotherNum=right.MotherNum;

  return *this;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

G4int BSCHit::operator==(const BSCHit& right) const
{
  return (this==&right) ? 1 : 0;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void BSCHit::Draw()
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

void BSCHit::Print()
{
  G4cout << "  trackID: " << trackID  << "  energy deposit: " << G4BestUnit(edep,"Energy")
	 << "  position: " << G4BestUnit(pos,"Length") << G4endl;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
