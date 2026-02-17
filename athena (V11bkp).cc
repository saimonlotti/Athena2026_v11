#include "GDMLDetectorConstruction.hh"
#include "PhysicsList.hh"
#include "PrimaryGeneratorAction.hh"
#include "RunAction.hh"
#include "EventAction.hh"
#include "SteppingAction.hh"
#include "ACDSD.hh"
#include "ACDHit.hh"

#ifdef G4MULTITHREADED
#include "G4MTRunManager.hh"  // Multi-threaded run manager for performance optimization
#else
#include "G4RunManager.hh"    // Standard run manager for single-threaded execution
#endif

#include "G4UImanager.hh"       // Interface for executing user commands
#include "G4UIExecutive.hh"     // User interface executive for interactive sessions
#include "G4GDMLParser.hh"      // Parser for reading GDML geometry files
#include "G4VisExecutive.hh"    // Visualization executive for managing visualization drivers

#include <vector>

int main(int argc, char** argv)
{
    // Define the GDML geometry file path
    G4String gdmlFile = "/home/simone/Desktop/simulazioninuovocluster/Athena2025_GDML_complete_SPLV10.4/RoughGeometry/Vgrooves_newcrio_fpa_gdml_meshed.gdml";
    G4cout << "Using GDML geometry file: " << gdmlFile << G4endl;

    // Parse the GDML file to build the geometry
    G4GDMLParser parser;
    parser.Read(gdmlFile);

    // Set up the random engine and seed for event generation
    CLHEP::HepRandom::setTheEngine(new CLHEP::RanecuEngine);
    CLHEP::HepRandom::setTheSeed(117);  // Ensure reproducibility of random processes

    // Create the Run Manager (central manager for the simulation)
    G4RunManager* runManager = new G4RunManager;

    // User Initialization: setup geometry, physics, and primary generator
    runManager->SetUserInitialization(new GDMLDetectorConstruction(parser));
    runManager->SetUserInitialization(new PhysicsList());

    // Register user action classes for event handling
    runManager->SetUserAction(new PrimaryGeneratorAction);
    RunAction* runAction = new RunAction();
    runManager->SetUserAction(runAction);
    runManager->SetUserAction(new EventAction(runAction));
    runManager->SetUserAction(new SteppingAction);

    // Initialize the visualization manager to enable visual output
    G4VisManager* visManager = new G4VisExecutive();
    visManager->Initialize();

    // Get the pointer to the UI manager for executing commands
    G4UImanager* UI = G4UImanager::GetUIpointer();

    // Check for interactive mode (no arguments) or batch mode (with macro file)
    G4UIExecutive* ui = nullptr;
    if (argc == 1) {  // Interactive mode
        ui = new G4UIExecutive(argc, argv);
        UI->ApplyCommand("/control/execute try.mac");  // Execute initial macro file
        ui->SessionStart();  // Start interactive session
        delete ui;
    } else {  // Batch mode
        G4String command = "/control/execute ";
        G4String fileName = argv[1];
        UI->ApplyCommand(command + fileName);
    }

    // Cleanup: release memory for visualization manager and run manager
    delete visManager;
    delete runManager;

    return 0;
}
