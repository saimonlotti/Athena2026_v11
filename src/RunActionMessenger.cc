#include "RunActionMessenger.hh"
#include "RunAction.hh"
#include "G4UIdirectory.hh"
#include "G4UIcmdWithAnInteger.hh"

RunActionMessenger::RunActionMessenger(RunAction* action)
    : G4UImessenger(), fRunAction(action) {
    fDirectory = new G4UIdirectory("/runAction/");
    fDirectory->SetGuidance("Run action control");

    fTotalEventsCmd = new G4UIcmdWithAnInteger("/runAction/setTotalEvents", this);
    fTotalEventsCmd->SetGuidance("Set the total number of events");
    fTotalEventsCmd->SetParameterName("TotalEvents", false);
    fTotalEventsCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
}

RunActionMessenger::~RunActionMessenger() {
    delete fTotalEventsCmd;
    delete fDirectory;
}

void RunActionMessenger::SetNewValue(G4UIcommand* command, G4String newValue) {
    if (command == fTotalEventsCmd) {
        fRunAction->SetTotalEvents(fTotalEventsCmd->GetNewIntValue(newValue));
    }
}