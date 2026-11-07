#include "DummySD.hh"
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

DummySD::DummySD(G4String name)
:G4VSensitiveDetector(name)
{
  G4String HCname;
  collectionName.insert(HCname="DummyCollection");
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

DummySD::~DummySD(){ }

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void DummySD::Initialize(G4HCofThisEvent* HCE)
{
  DummyCollection = new DummyHitsCollection
                          (SensitiveDetectorName,collectionName[0]);
  static G4int HCID = -1;
  if(HCID<0)
  { HCID = G4SDManager::GetSDMpointer()->GetCollectionID(collectionName[0]); }
  HCE->AddHitsCollection( HCID, DummyCollection );
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

G4bool DummySD::ProcessHits(G4Step* aStep,G4TouchableHistory*)
{
  G4double edep = aStep->GetTotalEnergyDeposit();

G4TouchableHandle theTouchable =aStep->GetPreStepPoint()->GetTouchableHandle();
G4TouchableHandle thePostTouchable =aStep->GetPostStepPoint()->GetTouchableHandle();

//  if(edep==0.) return false; //Track only the passing for void dummy detectors

  DummyHit* newHit = new DummyHit();
  newHit->SetTrackID  (aStep->GetTrack()->GetTrackID());
  newHit->SetEdep     (edep);

//other infos on the particle
G4Track* track=aStep->GetTrack();
const G4DynamicParticle* dynParticle=track->GetDynamicParticle();
G4ParticleDefinition* particle=dynParticle->GetDefinition();

G4ThreeVector pos = track->GetPosition();
newHit->SetPos      (pos);

G4ThreeVector mom = track->GetMomentumDirection();
newHit->SetMomentumDirection(mom);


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

G4String Volume=theTouchable->GetVolume()->GetName();
newHit->SetVolumeName (Volume);

// If the volume is replicated/parameterized, record replica indices
G4int replica = theTouchable->GetReplicaNumber();
G4int parentReplica = theTouchable->GetReplicaNumber(1);
newHit->SetChamberNb(replica);
newHit->SetMotherChamberNb(parentReplica);

//Get Vertex Position and Momentum Direction

G4ThreeVector VertexPosition = track->GetVertexPosition();
newHit->SetVertexPosition(VertexPosition);

G4ThreeVector VertexMomentumDirection = track->GetVertexMomentumDirection();
newHit->SetVertexMomentumDirection(VertexMomentumDirection);

G4double GlobalTime= aStep->GetPostStepPoint()->GetGlobalTime()/nanosecond;
newHit->SetGlobalTime(GlobalTime);

  DummyCollection->insert( newHit );

  //newHit->Print();
  //newHit->Draw();

  return true;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void DummySD::EndOfEvent(G4HCofThisEvent*)
{
  if (verboseLevel>0) {
     G4int NbHits = DummyCollection->entries();
     G4cout << "\n-------->Hits Collection: in this event they are " << NbHits
            << " hits in the tracker chambers: " << G4endl;
     for (G4int i=0;i<NbHits;i++) (*DummyCollection)[i]->Print();
    }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
