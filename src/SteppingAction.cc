
#include "SteppingAction.hh"
#include "G4SteppingManager.hh"
#include "G4RunManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4PhysicalConstants.hh"
#include "MyTrackInfo.hh"
#include "G4TransportationManager.hh"


using std::cout;
using std::fstream;
using std::ios;
using std::endl;
using std::ofstream;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

SteppingAction::SteppingAction()
{ }

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void SteppingAction::UserSteppingAction(const G4Step* aStep)
{ 
  G4StepPoint* endPoint = aStep->GetPostStepPoint();
  G4String procName = endPoint->GetProcessDefinedStep()->GetProcessName();
    // evaluate global time if needed; suppress unused-value warning
    (void)aStep->GetPostStepPoint()->GetGlobalTime();


  // Check if this step produced any secondaries
  const std::vector<const G4Track*>* secondaries = aStep->GetSecondaryInCurrentStep();
  if(!secondaries || secondaries->empty()) return;


  // Get the volume where the parent's step ended
  // (this is the volume where the secondaries were generated)
  G4VPhysicalVolume* postStepVolume = aStep->GetPostStepPoint()->GetPhysicalVolume();
  G4String productionVolumeName = "undefined";
  
  if (postStepVolume) {
      productionVolumeName = postStepVolume->GetLogicalVolume()->GetName();
      // Check if the post-step volume is the world volume
      if (postStepVolume == G4TransportationManager::GetTransportationManager()->GetNavigatorForTracking()->GetWorldVolume()) {
          // If it is the world volume, use the pre-step volume instead
          G4VPhysicalVolume* preStepVolume = aStep->GetPreStepPoint()->GetPhysicalVolume();
          if (preStepVolume) {
              productionVolumeName = preStepVolume->GetLogicalVolume()->GetName();
          }
      }
  }
  
  // Loop over all secondaries produced in this step
  for (size_t i = 0; i < secondaries->size(); ++i) {
      const G4Track* secTrack = (*secondaries)[i];
  
      // Create a new MyTrackInfo for the secondary
      MyTrackInfo* secTrackInfo = new MyTrackInfo();
      // Use the determined production volume as the creation volume
      secTrackInfo->SetVertexVolumeName(productionVolumeName);
  
      // Attach the user information to the secondary track
      // (casting away const; note: this is safe if you know no other thread is reading the track)
      const_cast<G4Track*>(secTrack)->SetUserInformation(secTrackInfo);
  }

}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
