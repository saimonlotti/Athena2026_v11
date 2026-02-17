#include "ACDSD.hh"
#include "G4HCofThisEvent.hh"
#include "G4Step.hh"
#include "G4ThreeVector.hh"
#include "G4SDManager.hh"
#include "G4ios.hh"
#include "G4SystemOfUnits.hh"
#include "G4PhysicalConstants.hh"


using std::cout;
using std::fstream;
using std::ios;
using std::endl;
using std::ofstream;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

ACDSD::ACDSD(G4String name)
:G4VSensitiveDetector(name)
{
  G4String HCname;
  collectionName.insert(HCname="ACDCollection");
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

ACDSD::~ACDSD(){ }

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void ACDSD::Initialize(G4HCofThisEvent* HCE)
{
  ACDCollection = new ACDHitsCollection
                          (SensitiveDetectorName,collectionName[0]);
  static G4int HCID = -1;
  if(HCID<0)
  { HCID = G4SDManager::GetSDMpointer()->GetCollectionID(collectionName[0]); }
  HCE->AddHitsCollection( HCID, ACDCollection );
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

G4bool ACDSD::ProcessHits(G4Step* aStep,G4TouchableHistory*)
{
  G4double edep = aStep->GetTotalEnergyDeposit();
 // G4ThreeVector pos = aStep->GetPostStepPoint()->GetPosition();

G4TouchableHandle theTouchable =aStep->GetPreStepPoint()->GetTouchableHandle();
G4TouchableHandle thePostTouchable =aStep->GetPostStepPoint()->GetTouchableHandle();

  if(edep==0.) return false;
//  if(step==0) return false;

  ACDHit* newHit = new ACDHit();
  newHit->SetTrackID  (aStep->GetTrack()->GetTrackID());
  //newHit->SetChamberNb(aStep->GetPreStepPoint()->GetTouchableHandle()
  //    ->GetCopyNumber());
  newHit->SetEdep     (edep);
  //newHit->SetPos      (pos);

//info on volume number
 // newHit->SetChamberNb(theTouchable()->GetReplicaNumber());
//  newHit->SetMotherChamberNb (theTouchable()->GetReplicaNumber(1));

//other infos on the particle
G4Track* track=aStep->GetTrack();
const G4DynamicParticle* dynParticle=track->GetDynamicParticle();
G4ParticleDefinition* particle=dynParticle->GetDefinition();

G4ThreeVector pos = track->GetPosition();
newHit->SetPos      (pos);

G4String ParticleName=particle->GetParticleName();
G4int ParticleID=track->GetTrackID();
G4int ParentParticleID=track->GetParentID();

newHit->SetParticleName(ParticleName);
newHit->SetParticleID(ParticleID);
newHit->SetParentParticleID(ParentParticleID);

const G4VProcess* aProcess = aStep->GetPostStepPoint()->GetProcessDefinedStep();
G4String ProcessName =
 aProcess
->GetProcessName();
newHit->SetProcessName(ProcessName);

if (ParentParticleID==0) {
newHit->SetCreatorProcessName("Primary");
} else {const G4VProcess* anotherProcess = track->GetCreatorProcess ();
G4String CreatorProcessName = anotherProcess->GetProcessName();
newHit->SetCreatorProcessName(CreatorProcessName);}

G4double KineticEnergy=track->GetKineticEnergy();
newHit->SetKineticEnergy(KineticEnergy);

G4double VertexKineticEnergy=track->GetVertexKineticEnergy();
newHit->SetVertexKineticEnergy(VertexKineticEnergy);

G4double KineticEnergyPreStep=aStep->GetPreStepPoint()->GetKineticEnergy();
newHit->SetKineticEnergyPreStep(KineticEnergyPreStep);

G4String VertexVolume=track->GetLogicalVolumeAtVertex()->GetName();
newHit->SetLogicalVolumeAtVertexName (VertexVolume);

G4String Volume=track->GetVolume()->GetName();
newHit->SetVolumeName (Volume);

//Get Vertex Position and Momentum Direction

G4ThreeVector VertexPosition = track->GetVertexPosition();
newHit->SetVertexPosition(VertexPosition);

G4ThreeVector VertexMomentumDirection = track->GetVertexMomentumDirection();
newHit->SetVertexMomentumDirection(VertexMomentumDirection);

G4double GlobalTime= aStep->GetPostStepPoint()->GetGlobalTime()/nanosecond;
newHit->SetGlobalTime(GlobalTime);

  ACDCollection->insert( newHit );

  //newHit->Print();
  //newHit->Draw();

  return true;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void ACDSD::EndOfEvent(G4HCofThisEvent*)
{
  if (verboseLevel>0) {
     G4int NbHits = ACDCollection->entries();
     G4cout << "\n-------->Hits Collection: in this event they are " << NbHits
            << " hits in the tracker chambers: " << G4endl;
     for (G4int i=0;i<NbHits;i++) (*ACDCollection)[i]->Print();
    }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
