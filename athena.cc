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
#include "G4UIterminal.hh"
#include "G4UIExecutive.hh"
#include "G4UItcsh.hh"

#include "G4PhysicalVolumeStore.hh"
#include "G4LogicalVolumeStore.hh"

#include <filesystem>
#include <vector>

#ifdef G4VIS_USE
#include "G4VisExecutive.hh"
#endif





int main(int argc,char** argv)
{

      G4PhysicalVolumeStore* pvStore = G4PhysicalVolumeStore::GetInstance();
      for (auto pv : *pvStore) {
          G4cout << "Physical volume: " << pv->GetName() << G4endl;
      }
      
      G4LogicalVolumeStore* lvStore = G4LogicalVolumeStore::GetInstance();
      for (auto lv : *lvStore) {
          G4cout << "Logical volume: " << lv->GetName() << G4endl;
      }

 CLHEP::HepRandom::setTheEngine(new CLHEP::RanecuEngine);
 CLHEP::HepRandom::setTheSeed(117);


  // Run manager
  //
  G4RunManager * runManager = new G4RunManager;

  // User Initialization classes (mandatory)
  //
  const std::filesystem::path executablePath = std::filesystem::absolute(argv[0]);
  const std::filesystem::path coordinatesFallbackDirectory =
      executablePath.parent_path().parent_path();
  GDMLDetectorConstruction* detector =
      new GDMLDetectorConstruction(coordinatesFallbackDirectory);
  runManager->SetUserInitialization(detector);
  //
  
  runManager->SetUserInitialization(new XrayTESdetPhysicsList());


   // User Action classes
  //
  G4VUserPrimaryGeneratorAction* gen_action = new PrimaryGeneratorAction;
  runManager->SetUserAction(gen_action);
  //
  RunAction* runAction = new RunAction;
  runManager->SetUserAction(runAction);
  //
  G4UserEventAction* event_action = new EventAction(runAction);
  runManager->SetUserAction(event_action);
  //
  G4UserTrackingAction* tracking_action = new TrackingAction(runAction);
  runManager->SetUserAction(tracking_action);
  //
  G4UserSteppingAction* stepping_action = new SteppingAction;
  runManager->SetUserAction(stepping_action);



  // Initialize G4 kernel
  //
  //runManager->Initialize();
      
  // Get the pointer to the User Interface manager
  //
  G4UImanager * UI = G4UImanager::GetUIpointer();  

  if (argc!=1)   // batch mode  
    {
     G4String command = "/control/execute ";
     G4String fileName = argv[1];
     UI->ApplyCommand(command+fileName);
    }
    
  else           // interactive mode : define visualization and UI terminal
    { 
#ifdef G4VIS_USE
      G4VisManager* visManager = new G4VisExecutive;
      visManager->Initialize();
#endif    
     
      G4UIsession * session = 0;
#ifdef G4UI_USE_TCSH
      session = new G4UIterminal(new G4UItcsh);      
#else
      session = new G4UIterminal();
#endif
      UI->ApplyCommand("/control/execute try.mac");     
      session->SessionStart();
      delete session;
     
#ifdef G4VIS_USE
      delete visManager;
#endif     
    }

  // Free the store: user actions, physics_list and detector_description are
  //                 owned and deleted by the run manager, so they should not
  //                 be deleted in the main() program !

  delete runManager;
//  delete verbosity;

  return 0;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......