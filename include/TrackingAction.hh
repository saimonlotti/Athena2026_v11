#ifndef TRACKINGACTION_HH
#define TRACKINGACTION_HH

#include "G4UserTrackingAction.hh"
#include "G4Track.hh"

// Forward declaration of RunAction if required
class RunAction;

class TrackingAction : public G4UserTrackingAction {
public:
    TrackingAction(RunAction* runAction);
    virtual ~TrackingAction() {}

    virtual void PreUserTrackingAction(const G4Track* aTrack);

private:
    RunAction* fRunAction;
};

#endif // TRACKINGACTION_HH
