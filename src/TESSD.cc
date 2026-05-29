#include "TESSD.hh"
#include "G4HCofThisEvent.hh"
#include "G4Step.hh"
#include "G4ThreeVector.hh"
#include "G4SDManager.hh"
#include "G4ios.hh"
#include "G4StepPoint.hh"
#include "G4SystemOfUnits.hh"
#include "G4PhysicalConstants.hh"
#include "G4TransportationManager.hh"
#include "G4Navigator.hh"
#include "TrackingAction.hh"
#include "G4Track.hh"
#include "MyTrackInfo.hh"

using std::cout;
using std::fstream;
using std::ios;
using std::endl;
using std::ofstream;



//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

TESSD::TESSD(G4String name)
:G4VSensitiveDetector(name)
{
  G4String HCname;
  collectionName.insert(HCname="TESCollection");
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

TESSD::~TESSD(){ }

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void TESSD::Initialize(G4HCofThisEvent* HCE)
{
  TESCollection = new TESHitsCollection
                          (SensitiveDetectorName,collectionName[0]); 
  static G4int HCID = -1;
  if(HCID<0)
  { HCID = G4SDManager::GetSDMpointer()->GetCollectionID(collectionName[0]); }
  HCE->AddHitsCollection( HCID, TESCollection ); 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

G4bool TESSD::ProcessHits(G4Step* aStep,G4TouchableHistory*)
{


  // Get the world volume from the navigator
  G4VPhysicalVolume* worldPV = G4TransportationManager::GetTransportationManager()->GetNavigatorForTracking()->GetWorldVolume();
  G4String worldVolumeName = "";
  if (worldPV) {
      worldVolumeName = worldPV->GetLogicalVolume()->GetName();
  }

  G4double edep = aStep->GetTotalEnergyDeposit();
  G4ThreeVector pos = aStep->GetPostStepPoint()->GetPosition();

  G4TouchableHandle theTouchable =aStep->GetPreStepPoint()->GetTouchableHandle();
  G4TouchableHandle thePostTouchable =aStep->GetPostStepPoint()->GetTouchableHandle();   

  if(edep==0.) return false;
 // if(step==0) return false;

  TESHit* newHit = new TESHit();
  newHit->SetTrackID  (aStep->GetTrack()->GetTrackID());
  newHit->SetEdep     (edep);
  newHit->SetPos      (pos);

//info on the volume number
  // G4cout << theTouchable()->GetCopyNumber(1) <<endl;
  newHit->SetChamberNb(theTouchable()->GetCopyNumber(1));
  newHit->SetMotherChamberNb (theTouchable()->GetReplicaNumber(1));
  G4int chamberNb = theTouchable()->GetCopyNumber(1);
  (void)chamberNb; // suppress unused-variable warning (value kept for debugging)


//info on the momenta
 G4ThreeVector preDirection= aStep->GetPreStepPoint()->GetMomentumDirection();
 G4ThreeVector postDirection= aStep->GetPostStepPoint()->GetMomentumDirection();

newHit->SetMomentumDirection(preDirection);
newHit->AddMomentumDirection(postDirection);

//G4ThreeVector deltaMomentum= aStep->GetDeltaMomentum();
//newHit->SetDeltaMomentum(deltaMomentum);

//other infos on the particle
G4Track* track=aStep->GetTrack();
const G4DynamicParticle* dynParticle=track->GetDynamicParticle();
G4ParticleDefinition* particle=dynParticle->GetDefinition();

G4String ParticleName=particle->GetParticleName();
G4int ParticleID=track->GetTrackID();
G4int ParentParticleID=track->GetParentID();

newHit->SetParticleName(ParticleName);
newHit->SetParticleID(ParticleID);
newHit->SetParentParticleID(ParentParticleID);

const G4VProcess* aProcess = aStep->GetPostStepPoint()->GetProcessDefinedStep();
G4String ProcessName = aProcess->GetProcessName();
newHit->SetProcessName(ProcessName);


if (ParentParticleID==0) {
  newHit->SetCreatorProcessName("primary");
} 
else {
  const G4VProcess* anotherProcess = track->GetCreatorProcess ();
  G4String CreatorProcessName = anotherProcess->GetProcessName();  
  newHit->SetCreatorProcessName(CreatorProcessName);
}


G4double KineticEnergy=track->GetKineticEnergy();
newHit->SetKineticEnergy(KineticEnergy);

G4double KineticEnergyPreStep=aStep->GetPreStepPoint()->GetKineticEnergy();
newHit->SetKineticEnergyPreStep(KineticEnergyPreStep);

G4double VertexKineticEnergy=	track->GetVertexKineticEnergy ();
newHit->SetVertexKineticEnergy(VertexKineticEnergy);


// original
//G4String VertexVolume=track->GetLogicalVolumeAtVertex()->GetName();
//newHit->SetLogicalVolumeAtVertexName (VertexVolume);

/*MyTrackInfo* trackInfo = dynamic_cast<MyTrackInfo*>(aStep->GetTrack()->GetUserInformation());
if (trackInfo && trackInfo->GetVertexVolumeName() != worldVolumeName && ParentParticleID != 0)
{
    newHit->SetLogicalVolumeAtVertexName(trackInfo->GetVertexVolumeName());
}
else
{
    newHit->SetLogicalVolumeAtVertexName("undefined");
}*/ //fix7.1

//fix8
MyTrackInfo* info = dynamic_cast<MyTrackInfo*>( aStep->GetTrack()->GetUserInformation() );
G4String VertexVolume=track->GetLogicalVolumeAtVertex()->GetName();

if (ParentParticleID==0) {
  newHit->SetLogicalVolumeAtVertexName (VertexVolume);
} 
else if(info) {
  // Retrieve the production volume name (or other stored info)
  G4String prodVolume = info->GetVertexVolumeName();
  newHit->SetLogicalVolumeAtVertexName(info->GetVertexVolumeName());
}
else
{
  newHit->SetLogicalVolumeAtVertexName("undefined");
}



G4double GlobalTime= aStep->GetPostStepPoint()->GetGlobalTime()/nanosecond;
newHit->SetGlobalTime(GlobalTime);

  TESCollection->insert( newHit );
  
  //newHit->Print();
  //newHit->Draw();

  return true;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void TESSD::EndOfEvent(G4HCofThisEvent*)
{
  if (verboseLevel>0) { 
     G4int NbHits = TESCollection->entries();
     G4cout << "\n-------->Hits Collection: in this event they are " << NbHits 
            << " hits in the tracker chambers: " << G4endl;
     for (G4int i=0;i<NbHits;i++) (*TESCollection)[i]->Print();
    } 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
