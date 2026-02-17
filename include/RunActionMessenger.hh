#ifndef RunActionMessenger_h
#define RunActionMessenger_h 1

#include "G4UImessenger.hh"
#include "globals.hh"

class RunAction;
class G4UIdirectory;
class G4UIcmdWithAnInteger;

class RunActionMessenger : public G4UImessenger {
public:
    RunActionMessenger(RunAction* action);
    virtual ~RunActionMessenger();

    virtual void SetNewValue(G4UIcommand* command, G4String newValue);

private:
    RunAction* fRunAction;
    G4UIdirectory* fDirectory;
    G4UIcmdWithAnInteger* fTotalEventsCmd;
};

#endif