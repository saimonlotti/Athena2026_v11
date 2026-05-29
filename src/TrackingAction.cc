#include "TrackingAction.hh"
#include "MyTrackInfo.hh"
#include "G4LogicalVolume.hh"
#include "G4TransportationManager.hh"
#include "G4Navigator.hh"
#include "G4Track.hh"
#include "G4ThreeVector.hh"
#include <iostream>

TrackingAction::TrackingAction(RunAction* runAction) 
    : fRunAction(runAction)
{
}

void TrackingAction::PreUserTrackingAction(const G4Track* aTrack)
{
    (void)aTrack; // suppress unused-parameter warning while function is intentionally empty
    // Process only the first step of each track
    /*if(aTrack->GetCurrentStepNumber() == 0)
    {
        // Get the logical volume at vertex from the track as a const pointer
        const G4LogicalVolume* lv = aTrack->GetLogicalVolumeAtVertex();
        G4String vertexVolume = lv->GetName();

        // Convert vertexVolume to lowercase for case-insensitive check
        std::string volLower(vertexVolume);
        std::transform(volLower.begin(), volLower.end(), volLower.begin(), ::tolower);

        // If the vertex volume name contains "world" and the track is a secondary particle, re-locate the volume.
        if(volLower.find("world") != std::string::npos && aTrack->GetParentID() != 0)
        {
            G4ThreeVector vertexPos = aTrack->GetVertexPosition();
            G4Navigator* navigator = G4TransportationManager::GetTransportationManager()->GetNavigatorForTracking();
            G4VPhysicalVolume* physVol = navigator->LocateGlobalPointAndSetup(vertexPos, 0, false);
            if(physVol) {
                vertexVolume = physVol->GetLogicalVolume()->GetName();
            }
        }

        // Create a new instance of MyTrackInfo and store the vertex volume name
        MyTrackInfo* trackInfo = new MyTrackInfo();
        trackInfo->SetVertexVolumeName(vertexVolume);

        // Attach the user information to the track (cast away const if needed)
        const_cast<G4Track*>(aTrack)->SetUserInformation(trackInfo);
    }*/
}
