#include "GDMLDetectorConstruction.hh"
#include "XrayTESdetPhysicsList.hh"
#include "PrimaryGeneratorAction.hh"
#include "RunAction.hh"
#include "EventAction.hh"
#include "SteppingAction.hh"
//#include "SteppingVerbose.hh"
#include "ACDSD.hh"
#include "ACDHit.hh"
#include "TESSD.hh"
#include "TESHit.hh"
#include "SHIELDSD.hh"
#include "SHIELDHit.hh"
#include "BSCSD.hh"
#include "BSCHit.hh"
#include "TrackingAction.hh"
#include "MyTrackInfo.hh"

#ifdef G4MULTITHREADED
#include "G4MTRunManager.hh"
#else
#include "G4RunManager.hh"
#endif

#include "G4UImanager.hh"
#include "G4UIExecutive.hh"
#include "G4VisExecutive.hh"

#include "Randomize.hh"

#include <filesystem>
#include <vector>

int main(int argc, char** argv)
{
  // Motore e seed casuale CLHEP (puoi anche gestirli o sovrascriverli da macro con /random/setSeeds)
  CLHEP::HepRandom::setTheEngine(new CLHEP::RanecuEngine);
  CLHEP::HepRandom::setTheSeed(117);

  // Run manager
  G4RunManager* runManager = new G4RunManager;

  // User Initialization classes (obbligatorie)
  const std::filesystem::path executablePath = std::filesystem::absolute(argv[0]);
  const std::filesystem::path coordinatesFallbackDirectory =
      executablePath.parent_path().parent_path();

  GDMLDetectorConstruction* detector =
      new GDMLDetectorConstruction(coordinatesFallbackDirectory);
  runManager->SetUserInitialization(detector);

  runManager->SetUserInitialization(new XrayTESdetPhysicsList());

  // User Action classes
  G4VUserPrimaryGeneratorAction* gen_action = new PrimaryGeneratorAction;
  runManager->SetUserAction(gen_action);

  RunAction* runAction = new RunAction;
  runManager->SetUserAction(runAction);

  G4UserEventAction* event_action = new EventAction(runAction);
  runManager->SetUserAction(event_action);

  G4UserTrackingAction* tracking_action = new TrackingAction(runAction);
  runManager->SetUserAction(tracking_action);

  G4UserSteppingAction* stepping_action = new SteppingAction;
  runManager->SetUserAction(stepping_action);

  // Visualization Manager: inizializzato sempre (anche in batch) per supportare /vis/open VRML2FILE
  G4VisManager* visManager = new G4VisExecutive;
  visManager->Initialize();

  // Puntatore allo User Interface manager
  G4UImanager* UI = G4UImanager::GetUIpointer();

  if (argc != 1)   // Modalità batch: es. ./athena mia_macro.mac
    {
      G4String command = "/control/execute ";
      G4String fileName = argv[1];
      UI->ApplyCommand(command + fileName);
    }
  else             // Modalità interattiva: es. ./athena
    {
      G4UIExecutive* ui = new G4UIExecutive(argc, argv);
      UI->ApplyCommand("/control/execute try.mac");
      ui->SessionStart();
      delete ui;
    }

  // Cleanup: runManager elimina automaticamente detector, physics list e user actions
  delete visManager;
  delete runManager;

  return 0;
}