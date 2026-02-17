#include "G4LogicalVolumeStore.hh"
#include "G4RegionStore.hh"
#include "GDMLDetectorConstruction.hh"
#include "ACDSD.hh" //Sensitive Detector Class
#include "DummySD.hh" //DummySensitiveDetector
#include "TESSD.hh"
#include "BSCSD.hh"
#include "SHIELDSD.hh"
#include "G4SDManager.hh"
#include "G4GDMLParser.hh"
#include "XifuParameterisation.hh"
#include "CloserMeshParameterisation.hh"
#include "MeshParameterisation.hh"
#include "Mesh2Parameterisation.hh"
#include "Mesh3Parameterisation.hh"
#include "Mesh4Parameterisation.hh"
#include "Mesh5Parameterisation.hh"


#include "G4Material.hh"
#include "G4NistManager.hh"
#include "G4GeometryManager.hh"
#include "G4UserLimits.hh"
#include "G4SystemOfUnits.hh"
#include "G4PhysicalConstants.hh"

#include "G4LogicalVolume.hh"

#include "G4Sphere.hh"
#include "G4Box.hh"
#include "G4Tubs.hh"
#include "G4Cons.hh"
#include "G4Polyhedra.hh"
#include "G4Trap.hh"
#include "G4Trd.hh"
#include "G4Hype.hh"
#include "G4EllipticalTube.hh"

#include "G4ThreeVector.hh"
#include "G4Transform3D.hh"
#include "G4SubtractionSolid.hh"
#include "G4RotationMatrix.hh"
#include "G4PVReplica.hh"
#include "G4ExtrudedSolid.hh"

#include "G4PVPlacement.hh"
#include "G4PVParameterised.hh"
#include "G4GeometryTolerance.hh"
#include "G4VisAttributes.hh"
#include "G4Colour.hh"
#include "G4ios.hh"

#include "globals.hh"

#include <stdio.h>
#include <math.h>
#include <iostream>
#include <fstream>
#include <iomanip>   // format manipulation
#include <string>
#include <vector>
#include <algorithm>
#include <sstream>

GDMLDetectorConstruction::GDMLDetectorConstruction()
:  WorldLogVol(0)
{;}

GDMLDetectorConstruction::~GDMLDetectorConstruction() {
}


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void PrintLogicalVolumesAndRegions() {
    std::ofstream outFile("LogicalVolumesAndRegions.txt");

    if (!outFile.is_open()) {
        G4cerr << "Error opening file for writing logical volumes and regions!" << G4endl;
        return;
    }

    outFile << "List of Logical Volumes grouped by Regions (excluding vacuum):\n\n";

    // Get the store of logical volumes.
    auto logicalVolumes = G4LogicalVolumeStore::GetInstance();

    // Use a map to group volumes by region name.
    // Each key is a region name, and the vector holds pairs of (volume name, material name).
    std::map<G4String, std::vector<std::pair<G4String, G4String>>> regionMap;

    // Loop over all logical volumes.
    for (auto* logicalVolume : *logicalVolumes) {
        G4Material* material = logicalVolume->GetMaterial();

        // Skip logical volumes made of vacuum.
        if (material && material->GetName() == "G4_Galactic") {
            continue;
        }

        G4String volumeName = logicalVolume->GetName();
        G4Region* region = logicalVolume->GetRegion();

        // Check if there is no region assigned or if the region is "DefaultRegionForTheWorld"
        G4String regionName;
        if (!region || region->GetName() == "DefaultRegionForTheWorld") {
            regionName = "No Region Assigned";
        } else {
            regionName = region->GetName();
        }

        G4String materialName = material ? material->GetName() : "Unknown Material";

        regionMap[regionName].push_back({volumeName, materialName});
    }

    // Iterate over the map to print volumes grouped by region.
    for (const auto& regionPair : regionMap) {
        outFile << "Region: " << regionPair.first << "\n";
        for (const auto& volumeInfo : regionPair.second) {
            outFile << "    Logical Volume: " << volumeInfo.first
                    << ", Material: " << volumeInfo.second << "\n";
        }
        outFile << "\n";
    }

    outFile.close();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......


G4VPhysicalVolume* GDMLDetectorConstruction::Construct()
{

// -------------------------------------------------------------------------------------------
// --------------- Material Definitions --------------------------------------
// -------------------------------------------------------------------------------------------
/*
   In this section, basic materials are first retrieved from the NIST database.
   Then, custom composite materials (or materials with adjusted densities) are defined
   for various detector components.
*/

// ----- Retrieve Basic Materials from the NIST Manager -----
G4Material* H   = G4NistManager::Instance()->FindOrBuildMaterial("G4_H");
G4Material* O   = G4NistManager::Instance()->FindOrBuildMaterial("G4_O");
G4Material* Si  = G4NistManager::Instance()->FindOrBuildMaterial("G4_Si");
G4Material* Cu  = G4NistManager::Instance()->FindOrBuildMaterial("G4_Cu");
G4Material* Bi  = G4NistManager::Instance()->FindOrBuildMaterial("G4_Bi");
G4Material* Al  = G4NistManager::Instance()->FindOrBuildMaterial("G4_Al");
G4Material* Ni  = G4NistManager::Instance()->FindOrBuildMaterial("G4_Ni");
G4Material* Au  = G4NistManager::Instance()->FindOrBuildMaterial("G4_Au");
G4Material* N   = G4NistManager::Instance()->FindOrBuildMaterial("G4_N");
G4Material* Fe  = G4NistManager::Instance()->FindOrBuildMaterial("G4_Fe");
G4Material* C   = G4NistManager::Instance()->FindOrBuildMaterial("G4_C");
G4Material* Mn  = G4NistManager::Instance()->FindOrBuildMaterial("G4_Mn");
G4Material* P   = G4NistManager::Instance()->FindOrBuildMaterial("G4_P");
G4Material* S   = G4NistManager::Instance()->FindOrBuildMaterial("G4_S");
G4Material* Cr  = G4NistManager::Instance()->FindOrBuildMaterial("G4_Cr");
G4Material* air = G4NistManager::Instance()->FindOrBuildMaterial("G4_AIR");
G4Material* Mo  = G4NistManager::Instance()->FindOrBuildMaterial("G4_Mo");
G4Material* Nb  = G4NistManager::Instance()->FindOrBuildMaterial("G4_Nb");
G4Material* Ti  = G4NistManager::Instance()->FindOrBuildMaterial("G4_Ti");
G4Material* BC  = G4NistManager::Instance()->FindOrBuildMaterial("G4_BORON_CARBIDE");
G4Material* Mg  = G4NistManager::Instance()->FindOrBuildMaterial("G4_Mg");
G4Material* Zn  = G4NistManager::Instance()->FindOrBuildMaterial("G4_Zn");
G4Material* W   = G4NistManager::Instance()->FindOrBuildMaterial("G4_W");
G4Material* Pa  = G4NistManager::Instance()->FindOrBuildMaterial("G4_Pa");

// ----- Custom Material Definitions -----
// Materials for detector components are defined by creating a new G4Material
// with a specified density and number of components, then adding base materials
// with their respective mass fractions.

// Sub-K cooler material (Aluminum based)
G4Material* subKAl = new G4Material("subKAl", 0.596*g/cm3, 1);
subKAl->AddMaterial(Al, 1.0);

// Cryochain assembly materials (all Aluminum based)
G4Material* c1Al = new G4Material("c1Al", 0.8347*g/cm3, 1);
c1Al->AddMaterial(Al, 1.0);

G4Material* c2Al = new G4Material("c2Al", 1.64926*g/cm3, 1);
c2Al->AddMaterial(Al, 1.0);

G4Material* c3Al = new G4Material("c3Al", 1.7*g/cm3, 1);
c3Al->AddMaterial(Al, 1.0);

G4Material* c4Al = new G4Material("c4Al", 0.814*g/cm3, 1);
c4Al->AddMaterial(Al, 1.0);

// Ring material (Aluminum based)
G4Material* RingAl = new G4Material("RingAl", 0.736*g/cm3, 1);
RingAl->AddMaterial(Al, 1.0);

// Cryoperm: Magnetic shielding material (Ni, Cu, Mo, Fe)
G4Material* Cryoperm = new G4Material("Cryoperm", 8.7*g/cm3, 4);
Cryoperm->AddMaterial(Ni, 0.775);
Cryoperm->AddMaterial(Cu, 0.045);
Cryoperm->AddMaterial(Mo, 0.025);
Cryoperm->AddMaterial(Fe, 0.155);

// MLI (Multi-Layer Insulation)
// First, define Mylar (a common polyimide film)
G4Material* Mylar = new G4Material("Mylar", 1.4*g/cm3, 3);
Mylar->AddMaterial(G4Material::GetMaterial("G4_H"), 4.1959*perCent);
Mylar->AddMaterial(G4Material::GetMaterial("G4_C"), 62.5016*perCent);
Mylar->AddMaterial(G4Material::GetMaterial("G4_O"), 33.3025*perCent);

// Now, define MLI as a combination of Mylar and a small amount of Aluminum.
G4Material* MLI = new G4Material("MLI", 0.0125*g/cm3, 2);
MLI->AddMaterial(Mylar, 98.863*perCent);
MLI->AddMaterial(Al, 1.137*perCent);


// Stainless Steel: composite of 8 elements.
G4double SS_density = 8.03*g/cm3;
G4Material* SS = new G4Material("Stainless Steel", SS_density, 8);
SS->AddMaterial(N, 0.01);
SS->AddMaterial(Ni, 0.1);
SS->AddMaterial(Cr, 0.185);
SS->AddMaterial(S, 0.03);
SS->AddMaterial(P, 0.045);  // Phosphorus (originally "Ph")
SS->AddMaterial(Mn, 0.02);
SS->AddMaterial(C, 0.08);
SS->AddMaterial(Fe, 0.53);

// Carbon Fiber Reinforced Polymer (CFRP)
G4double CFRP_density = 1.8*g/cm3;
G4Material* CFRP = new G4Material("CFRP", 6., 12.01*g/mole, CFRP_density);

// Composite material for cables/piping: mixture of Stainless Steel and CFRP.
G4double SS_fraction    = 0.857;
G4double CFRP_fraction  = 0.143;
G4double SSCFRP_density = SS_density * SS_fraction + CFRP_density * CFRP_fraction;
G4Material* SSCFRP = new G4Material("SSCFRP", SSCFRP_density, 2);
SSCFRP->AddMaterial(SS, SS_fraction);
SSCFRP->AddMaterial(CFRP, CFRP_fraction);

// Kapton: polyimide film used for insulation.
G4Material* kapton = G4NistManager::Instance()->FindOrBuildMaterial("G4_KAPTON");

// Define PEEK Material
G4Material* PEEK = new G4Material("PEEK", 1.3 * g/cm3, 3);
PEEK->AddElement(G4Element::GetElement("C"), 19);
PEEK->AddElement(G4Element::GetElement("H"), 12);
PEEK->AddElement(G4Element::GetElement("O"), 3);


// Galactic vacuum.
G4Material* G4_Galactic = G4NistManager::Instance()->FindOrBuildMaterial("G4_Galactic");

// Reduced density Magnesium (fake material for simulation purposes).
G4Material* fakeMg = new G4Material("fakeMg", 0.723*g/cm3, 1);
fakeMg->AddMaterial(Mg, 1.0);

// Al6061-T6: Aluminum alloy with multiple components.
G4Material* Al6061T6 = new G4Material("Al6061T6", 2.7*g/cm3, 9);
Al6061T6->AddMaterial(Al, 0.9655);
Al6061T6->AddMaterial(Mg, 0.011);
Al6061T6->AddMaterial(Si, 0.007);
Al6061T6->AddMaterial(Fe, 0.006);
Al6061T6->AddMaterial(Cu, 0.0035);
Al6061T6->AddMaterial(Cr, 0.003);
Al6061T6->AddMaterial(Zn, 0.002);
Al6061T6->AddMaterial(Mn, 0.001);
Al6061T6->AddMaterial(Ti, 0.001);

// ----- Compound Ceramics and Carbides -----
// Define elements needed for ceramics.
G4Element* elSi = new G4Element("Silicon", "Si", 14., 28.0855*g/mole);
G4Element* elN  = new G4Element("Nitrogen", "N", 7., 14.00674*g/mole);

// Silicon Nitride (Si3N4): common ceramic material.
G4Material* Si3N4 = new G4Material("Si3N4", 3.44*g/cm3, 2);
Si3N4->AddElement(elSi, 3);
Si3N4->AddElement(elN, 4);

// Silicon Carbide (SiC)
// Note: The numbers 0.7 and 0.3 may represent stoichiometric ratios or mass fractions;
// verify these values to ensure they reflect your intended composition.
G4Element* elC = new G4Element("Carbon", "C", 6., 12.0107*g/mole);
G4Material* SiC = new G4Material("SiC", 3.22*g/cm3, 2);
SiC->AddElement(elSi, 0.7);
SiC->AddElement(elC, 0.3);

 
  //------------------ Get WORLD Logical Volume ----------------------------------------

  //G4LogicalVolume* WorldLogVol = fParser.GetVolume("worldVOL");


  G4double expHall_x = 30*m;
  G4double expHall_y = 30*m;
  G4double expHall_z = 30*m;


    G4Box* WorldVol_box = new G4Box("WorldVol",expHall_x,expHall_y,expHall_z);
    WorldLogVol = new G4LogicalVolume(WorldVol_box, G4_Galactic,"WorldVol",0,0,0);
    WorldVol_phys = new G4PVPlacement(0,G4ThreeVector(),WorldLogVol,"WorldVol",0,false,0);




//missing declarations
G4double wafer_thickness=0.3*mm;
G4double rOutersupp[2]={40*mm,40*mm};


  //------------------ Detector parameterisation ----------------------------------------

  
  G4double Au1_thickness = 0.02 * um;
  G4double Bi_thickness = 5.51 * um;
  G4double Au2_thickness = 1.07 * um;
  G4double SiMembrane_thickness = 0.5 * um;
  G4double Si2_thickness = 300 * um;
  G4double Si2_hole_size = 209 * um;
  G4double AuCoating_thickness = 3.5 * um;

  // Dimensions
  G4double arrayelement_size = 317 * um;
  //G4double arrayelement_thickness = 310.6 * um;
  G4double arrayelement_thickness = Au1_thickness + Bi_thickness + Au2_thickness + Si2_thickness + AuCoating_thickness;
  G4double absorber_size = 310.6 * um;


    G4double array_HalfThickness = arrayelement_thickness * 0.5;

    G4double phiStart=0;
    G4double phiTotal=0;
    G4int numSide=6;
    G4int numZPlanes=2;
    G4String pName="XifuAu";
    G4double zPlane[2]={-array_HalfThickness,array_HalfThickness};
    G4double rInner[2]={0,0};

    G4double rOuter[2]={ 6.8*mm, 6.8*mm};//apotema


   G4Polyhedra* Xifu_hex = new G4Polyhedra(pName,
	phiStart,
	phiTotal,
	numSide,
	numZPlanes,
	zPlane,
	rInner,
	rOuter );


   Xifu_log =new G4LogicalVolume(Xifu_hex,G4_Galactic,"Xifu");

   G4double XifuPos_x = 0.0*mm;
   G4double XifuPos_y = 0.0*mm;
   G4double XifuPos_z = -array_HalfThickness;

   Xifu_phys=new G4PVPlacement(0, G4ThreeVector(XifuPos_x,XifuPos_y,XifuPos_z+0.0001*um),Xifu_log,"Xifu",WorldLogVol, false, 0);

 
 
  // Create the main array element box
  G4Box* arrayelement_box = new G4Box("arrayelement_box", arrayelement_size * 0.5, arrayelement_size * 0.5, arrayelement_thickness * 0.5);
  G4LogicalVolume* arrayelement_log = new G4LogicalVolume(arrayelement_box, G4_Galactic, "arrayelement");

  // Initial position for stacking
  G4double z_position = arrayelement_thickness * 0.5;

  // Create and place the Au layer (top)
  G4Box* Au1_box = new G4Box("Au1_box", absorber_size * 0.5, absorber_size * 0.5, Au1_thickness * 0.5);
  G4LogicalVolume* Au1_log = new G4LogicalVolume(Au1_box, Au, "Au1_log");
  z_position += -Au1_thickness * 0.5;
  new G4PVPlacement(nullptr, G4ThreeVector(0, 0, z_position), Au1_log, "Au1_phys", arrayelement_log, false, 0);
  z_position += -Au1_thickness * 0.5;

  // Create and place the Bi layer
  G4Box* Bi_box = new G4Box("Bi_box", absorber_size * 0.5, absorber_size * 0.5, Bi_thickness * 0.5);
  G4LogicalVolume* Bi_log = new G4LogicalVolume(Bi_box, Bi, "Bi_log");
  z_position += -Bi_thickness * 0.5;
  new G4PVPlacement(nullptr, G4ThreeVector(0, 0, z_position), Bi_log, "Bi_phys", arrayelement_log, false, 0);
  z_position += -Bi_thickness * 0.5;

  // Create and place the second Au layer
  G4Box* Au2_box = new G4Box("Au2_box", absorber_size * 0.5, absorber_size * 0.5, Au2_thickness * 0.5);
  G4LogicalVolume* Au2_log = new G4LogicalVolume(Au2_box, Au, "Au2_log");
  z_position += -Au2_thickness * 0.5;
 
  new G4PVPlacement(nullptr, G4ThreeVector(0, 0, z_position), Au2_log, "Au2_phys", arrayelement_log, false, 0);
  z_position += -Au2_thickness * 0.5;
  G4double TES_z=z_position;

//G4cout << "\n\n\n\n\nFondo dell'assorbitore: Z = " << TES_z <<endl<<endl<<endl;

  G4double bottom_z_absorbers_position = Au1_thickness+Au2_thickness+Bi_thickness;

  
  // Create and place the Si3N4 membrane
  G4Box* SiMembrane_box = new G4Box("SiMembrane_box", arrayelement_size * 0.5, arrayelement_size * 0.5, SiMembrane_thickness * 0.5);
  G4LogicalVolume* SiMembrane_log = new G4LogicalVolume(SiMembrane_box, Si3N4, "SiMembrane_log");
  z_position += -SiMembrane_thickness * 0.5;
  new G4PVPlacement(nullptr, G4ThreeVector(0, 0, z_position), SiMembrane_log, "SiMembrane_phys", arrayelement_log, false, 0);
  z_position += -SiMembrane_thickness * 0.5;

  // Create and place the Si grid
  G4Box* Si2_outer = new G4Box("Si2_outer", arrayelement_size * 0.5, arrayelement_size * 0.5, Si2_thickness * 0.5);
  G4Box* Si2_hole = new G4Box("Si2_hole", Si2_hole_size * 0.5, Si2_hole_size * 0.5, Si2_thickness * 0.5);
  G4SubtractionSolid* Si2_box = new G4SubtractionSolid("Si2_box", Si2_outer, Si2_hole);
  G4LogicalVolume* Si2_log = new G4LogicalVolume(Si2_box, Si, "Si2_log");
  z_position += -Si2_thickness * 0.5;
  new G4PVPlacement(nullptr, G4ThreeVector(0, 0, z_position), Si2_log, "Si2_phys", arrayelement_log, false, 0);
  
    // Create and place the Si grid internal coating
  G4Box* Si2_outer_coating = new G4Box("Si2_outer", Si2_hole_size * 0.5, Si2_hole_size * 0.5, Si2_thickness *0.8 * 0.5);
  G4Box* Si2_hole_coating = new G4Box("Si2_hole", (Si2_hole_size - AuCoating_thickness*2) * 0.5, (Si2_hole_size - AuCoating_thickness*2) * 0.5, Si2_thickness *0.8 * 0.5);
  G4SubtractionSolid* Si2_box_coating = new G4SubtractionSolid("Si2_box", Si2_outer_coating, Si2_hole_coating);
  G4LogicalVolume* Si2_coating_log = new G4LogicalVolume(Si2_box_coating, Au, "Si2_coating_log");
  new G4PVPlacement(nullptr, G4ThreeVector(0, 0, z_position - Si2_thickness * 0.1), Si2_coating_log, "Si2_grid_coating", arrayelement_log, false, 0);
  
  z_position += -Si2_thickness * 0.5;
  
  // Create and place the Au coating below
  G4Box* Au_outer = new G4Box("Au_outer", arrayelement_size * 0.5, arrayelement_size * 0.5, AuCoating_thickness * 0.5);
  G4Box* Au_hole = new G4Box("Au_hole", Si2_hole_size * 0.5, Si2_hole_size * 0.5, AuCoating_thickness * 0.5);
  G4SubtractionSolid* Au_box = new G4SubtractionSolid("Au_box", Au_outer, Au_hole);
  G4LogicalVolume* Au_log = new G4LogicalVolume(Au_box, Au, "Au_log");
  z_position += -AuCoating_thickness * 0.5;
  new G4PVPlacement(nullptr, G4ThreeVector(0, 0, z_position), Au_log, "Au_Coating", arrayelement_log, false, 0);

  G4String coordinatesFile = "/home/simone_lotti/simulazioni/Athena2025_SPLV10.4/Center_coordinates.txt";
  //G4String coordinatesFile = "../Center_coordinates.txt";

  XifuParameterisation* param = new XifuParameterisation(coordinatesFile);

  new G4PVParameterised(
      "arrayelement_phys",   // Name of the physical volume
      arrayelement_log,      // Logical volume
      Xifu_log,              // Mother logical volume
      kUndefined,            // Axis alignment (not used here)
      param->GetNumberOfCopies(), // Number of copies based on input file
      param                 // Parameterization instance
  );


// ----------------------------------------------------------------------------------
// ------------------------- Define  ACD inner array --------------------------------
// ----------------------------------------------------------------------------------

  G4double ACDthickness = 500*um;
  G4double ACD_distance=1*mm; //è la distanza dalla superficie inferiore del TES array
  G4double ACDarrayPos_z = -1*(ACD_distance+bottom_z_absorbers_position+ACDthickness/2);
  G4double ACDpxlGAP=20*um;


  //G4cout << "\n\n\n\n\n Top della CryoAC: Z = " << ACDarrayPos_z+ACDthickness/2 <<endl<<endl<<endl;


  // rOuter[2]={ 6.8*mm, 6.8*mm};//apotema la cryoac deve sbordare di 3.25 mm --> apotema 10.05 mm

  //G4double pxlheight = 11.91 * (9.617/11.91) * mm;
  //G4double pxlwideside = 13.75 * (9.617/11.91) * mm;//essendo rimpicciolito il tes array, il nuovo raggio minimo è xxx mm --> Amin=xxx cm2 (invece di 4.91 cm2)
  G4double pxlheight = 10.05 * mm; // apotema dell'esagono cryoac
  G4double pxlwideside = pxlheight * 2 * pow(3,-0.5) * mm; // lato esagono cryoac = raggio

  G4double pxlshortside = pxlwideside*0.5;


  G4double inACDthickness = 450*um;

  G4double inpxlheight = pxlheight-50*um;
  G4double inpxlwideside = pxlwideside-50*um;
  G4double inpxlshortside = inpxlwideside*0.5;

  G4Trap* inACDpxl = new G4Trap("inACDpxl", 
			  inACDthickness, 
			  inpxlheight,
			  inpxlwideside, 
			  inpxlshortside);

  inACDpxl_log =new G4LogicalVolume(inACDpxl,Si,"inACDpxl");

  G4RotationMatrix rotm  = G4RotationMatrix();


//pxl1

   G4double ACDarrayPos1_x = (pxlshortside+ACDpxlGAP+pxlheight/(2*sqrt(3)))*0.5;
   G4double ACDarrayPos1_y = (pxlheight+ACDpxlGAP)*0.5;

   inACDpxl_phys=new G4PVPlacement(0, G4ThreeVector(ACDarrayPos1_x,ACDarrayPos1_y,ACDarrayPos_z),inACDpxl_log,"1",WorldLogVol, false, 0);

//pxl2

    rotm.rotateZ(180*deg); 
   G4double ACDarrayPos2_x = -ACDarrayPos1_x;
   G4double ACDarrayPos2_y = -ACDarrayPos1_y;

    G4ThreeVector position2 = G4ThreeVector(ACDarrayPos2_x,ACDarrayPos2_y,ACDarrayPos_z);
    G4Transform3D transform2 = G4Transform3D(rotm,position2);
 

   inACDpxl_phys=new G4PVPlacement(transform2,inACDpxl_log,"2",WorldLogVol, false, 0);

//pxl3
    rotm.rotateY(180*deg); 
   G4double ACDarrayPos3_x = ACDarrayPos1_x;
   G4double ACDarrayPos3_y = -ACDarrayPos1_y;

    G4ThreeVector position3 = G4ThreeVector(ACDarrayPos3_x,ACDarrayPos3_y,ACDarrayPos_z);
    G4Transform3D transform3 = G4Transform3D(rotm,position3);

   inACDpxl_phys=new G4PVPlacement(transform3,inACDpxl_log,"3",WorldLogVol, false, 0);

//pxl4
    rotm.rotateZ(180*deg); 
   G4double ACDarrayPos4_x = -ACDarrayPos1_x;
   G4double ACDarrayPos4_y = ACDarrayPos1_y;

    G4ThreeVector position4 = G4ThreeVector(ACDarrayPos4_x,ACDarrayPos4_y,ACDarrayPos_z);
    G4Transform3D transform4 = G4Transform3D(rotm,position4);

   inACDpxl_phys=new G4PVPlacement(transform4,inACDpxl_log,"4",WorldLogVol, false, 0);



// ----------------------------------------------------------------------------------
// -------------------- Define  ACD outer array ------------------------------------------
// ----------------------------------------------------------------------------------


G4Trap* ACDpxl = new G4Trap("ACDpxl", 
			ACDthickness, 
			pxlheight,
			pxlwideside, 
			pxlshortside);


   G4SubtractionSolid* ACDsub=new G4SubtractionSolid("ACDsubtraction",ACDpxl, inACDpxl);

  ACDpxl_log =new G4LogicalVolume(ACDsub,Si,"ACDpxl");

//pxl1

   ACDpxl_phys=new G4PVPlacement(0, G4ThreeVector(ACDarrayPos1_x,ACDarrayPos1_y,ACDarrayPos_z),ACDpxl_log,"1",WorldLogVol, false, 0);

//pxl2

   ACDpxl_phys=new G4PVPlacement(transform2,ACDpxl_log,"2",WorldLogVol, false, 0);

//pxl3

   ACDpxl_phys=new G4PVPlacement(transform3,ACDpxl_log,"3",WorldLogVol, false, 0);

//pxl4

   ACDpxl_phys=new G4PVPlacement(transform4,ACDpxl_log,"4",WorldLogVol, false, 0);


//------------------------------------------------------------------------------------------------------
//------------------------------ internal FPA (old model) ----------------------------------------------
//------------------------------------------------------------------------------------------------------

G4double grid_thickness=0.3*mm;
G4double grid_thickness2=3*um;  //  grid thickness
//G4double wafer_z = XifuPos_z-TES_z-SiMembrane_thickness;
G4double wafer_z = XifuPos_z;
G4double grid2Pos_z = XifuPos_z-TES_z-SiMembrane_thickness-grid_thickness2*0.5;

// ------------ Define  support wafer ----------------------------------------------

G4double zwaferPlane[2]={-0.5*wafer_thickness,0.5*wafer_thickness};
G4double rInnerwafer[2]={6.9*mm,6.9*mm};

   G4Polyhedra* wafer_hex = new G4Polyhedra("wafer",
	phiStart,
	phiTotal,
	numSide,
	numZPlanes,
	zwaferPlane,
	rInnerwafer,
	rOutersupp );

  wafer_log =new G4LogicalVolume(wafer_hex,Si,"wafer");

   wafer_phys=new G4PVPlacement(0, G4ThreeVector(XifuPos_x,XifuPos_y,wafer_z), wafer_log,"wafer",WorldLogVol, false, 0);

///wafer gold layer

G4double zwaferPlane2[2]={-0.5*0.25*um,0.5*0.25*um};

  G4Polyhedra* wafer2_hex = new G4Polyhedra("waferAu",
	phiStart,
	phiTotal,
	numSide,
	numZPlanes,
	zwaferPlane2,
	rInnerwafer,
	rOutersupp );

  wafer2_log =new G4LogicalVolume(wafer2_hex,Au,"waferAu");
  //  G4double wafer2_z=grid2Pos_z;
  G4double wafer2_z=wafer_z-0.5*wafer_thickness-12*um;

   wafer2_phys=new G4PVPlacement(0, G4ThreeVector(XifuPos_x,XifuPos_y,wafer2_z), wafer2_log,"waferAu",WorldLogVol, false, 0);


// -------------------------------------------------------------------------------------------
// ----------------- ACD Support and CryoAC Plate ------------------------------------------
// -------------------------------------------------------------------------------------------

// --- ACD Support ---
// Define a support structure with a thickness of 7 mm.
// The support is built as a polyhedra with specified inner and outer radii.
G4double ACDsupport_thickness = 7 * mm;
G4String ACDsuppName = "ACDsupp";
G4double ACDzsuppPlane[2] = { -0.5 * ACDsupport_thickness, 0.5 * ACDsupport_thickness };
G4double ACDrInnersupp[2] = { 12.9165 * (9.617/11.91) * mm, 12.9165 * (9.617/11.91) * mm };
G4double ACDrOutersupp[2] = { 16.4545 * mm, 16.4545 * mm };

G4Polyhedra* ACDsupp_hex = new G4Polyhedra(ACDsuppName,
    phiStart,
    phiTotal,
    numSide,
    numZPlanes,
    ACDzsuppPlane,
    ACDrInnersupp,
    ACDrOutersupp);

ACDsupp_log = new G4LogicalVolume(ACDsupp_hex, Cu, "ACDsupp");
G4double ACDsuppPos_z = -4.503 * mm;  // Z-position for the support
ACDsupp_phys = new G4PVPlacement(0,
    G4ThreeVector(XifuPos_x, XifuPos_y, ACDsuppPos_z),
    ACDsupp_log, "ACDsupp", WorldLogVol, false, 0);

// --- CryoAC Plate ---
// Define the CryoAC plate with a thickness of 3.5 mm.
// Its inner (apothem) and outer radii define the plate shape.
G4double ACplate_thickness = 3.5 * mm;
G4String ACplateName = "CryoACplate";
G4double ACplatezPlane[2] = { -0.5 * ACplate_thickness, 0.5 * ACplate_thickness };
G4double ACplaterInner[2] = { 16.4545 * mm, 16.4545 * mm };  // Apothem
G4double ACplaterOuter[2] = { 42.95 * mm, 42.95 * mm };

G4Polyhedra* ACplate_hex = new G4Polyhedra(ACplateName,
    phiStart,
    phiTotal,
    numSide,
    numZPlanes,
    ACplatezPlane,
    ACplaterInner,
    ACplaterOuter);

ACplate_log = new G4LogicalVolume(ACplate_hex, Cu, "CryoACplate");
G4double ACplatePos_z = -2.25 * mm;  // Plate z-position
ACplate_phys = new G4PVPlacement(0,
    G4ThreeVector(XifuPos_x, XifuPos_y, ACplatePos_z),
    ACplate_log, "CryoACplate", WorldLogVol, false, 0);



//------------------------------------------------------------------------------------------------------
//------------------------------ Radiation filters (old model adapted) ----------------------------------------------
//------------------------------------------------------------------------------------------------------



// -------------------------------------------------------------------------------------------
// ----------------- First Radiation Filter (Two-Layer) --------------------------------------
// -------------------------------------------------------------------------------------------

/*
 old numbers

  The first radiation filter consists of two layers:
    - An aluminum layer (Alfilter)
    - A polymer (kapton) layer (Polyfilter)
  
  The dimensions:
    - outerRadiusOfFilter is set to the inner radius of the holder.
    G4Tubs* solidFilterHolder = new G4Tubs("FilterHolder", 13.11 * mm, 15.9 * mm, (2 * mm) / 2.0, 0.0 * deg, 360.0 * deg);

    - The layer thicknesses (halfhightOfAlFilter and halfhightOfPolyFilter) are given (in nm).
    - The filter is placed at ZposFilter = 110 mm.
*/

G4double ZposNbShield = 67.225 * mm;


//G4double outerRadiusOfFilter = 14.75 * mm;
G4double outerRadiusOfFilter = 13.11 * mm;
G4double halfhightOfAlFilter = 30 * 0.5 * nm;
G4double halfhightOfPolyFilter = 45 * 0.5 * nm;
G4double ZposFilter = ZposNbShield -51.4 * mm;

// --- Aluminum Filter Layer ---
G4Tubs* Alfilter = new G4Tubs("Filter", 0, outerRadiusOfFilter, halfhightOfAlFilter, 0. * deg, 360. * deg);
G4LogicalVolume* Alfilter_log = new G4LogicalVolume(Alfilter, Al, "Alfilter");
Alfilter_phys = new G4PVPlacement(0,
    G4ThreeVector(0., 0., ZposFilter),
    Alfilter_log, "Alfilter", WorldLogVol, false, 0);

// --- Polymer Filter Layer ---
G4Tubs* Polyfilter = new G4Tubs("Filter", 0, outerRadiusOfFilter, halfhightOfPolyFilter, 0. * deg, 360. * deg);
G4LogicalVolume* Polyfilter_log = new G4LogicalVolume(Polyfilter, kapton, "Polyfilter");
Polyfilter_phys = new G4PVPlacement(0,
    G4ThreeVector(0., 0., ZposFilter - halfhightOfAlFilter - halfhightOfPolyFilter),
    Polyfilter_log, "Polyfilter", WorldLogVol, false, 0);

// --- Step Limiters for the Filter Layers ---
G4double maxStepAlfilta = 0.2 * halfhightOfAlFilter;
fStepLimitAlfilta = new G4UserLimits(maxStepAlfilta);
Alfilter_log->SetUserLimits(fStepLimitAlfilta);

G4double maxStepPolyfilta = 0.2 * halfhightOfPolyFilter;
fStepLimitPolyfilta = new G4UserLimits(maxStepPolyfilta);
Polyfilter_log->SetUserLimits(fStepLimitPolyfilta);



// -------------------------------------------------------------------------------------------
// ----------------- Mesh for First Filter (Stainless Steel and Gold Coating) --------------
// -------------------------------------------------------------------------------------------

/*
  A stainless steel mesh is defined around the filter:
    - mesh_thickness: 65 um (includes a 5 um gold coating on top of 60 um steel)
    - mesh_pitch: 2 mm (defines the grid spacing)
  
  The mesh is built as a cylindrical volume (G4Tubs) and then subdivided into small "pixels"
  using a subtraction solid (to create holes) and a parameterisation.
*/


G4double mesh_thickness = 65 * um;
G4double mesh_pitch = 2 * mm;

// Define the overall mesh cage as a cylindrical tube
G4Tubs* mesh = new G4Tubs("meshcage", 0, outerRadiusOfFilter, 0.5 * mesh_thickness, 0. * deg, 360. * deg);
mesh_log = new G4LogicalVolume(mesh, G4_Galactic, "meshlog");

G4double meshPos_z = ZposFilter - halfhightOfAlFilter - (2 * halfhightOfPolyFilter) - 0.5 * mesh_thickness;

mesh_phys = new G4PVPlacement(0,
    G4ThreeVector(XifuPos_x, XifuPos_y, meshPos_z),
    mesh_log, "meshphys", WorldLogVol, false, 0);

// --- Define Mesh "Pixels" ---
// Create a box representing one mesh beam element
G4Box* meshbox = new G4Box("mesh_box", 0.5 * mesh_pitch, 0.5 * mesh_pitch, 0.5 * mesh_thickness);
G4double meshbeam_size = 40 * um;  // Beam size: 30 um steel + 10 um gold coating
G4double meshhole_size = mesh_pitch - meshbeam_size;
G4double meshhole_thickness = mesh_thickness + 1 * mm;
G4Box* meshhole_box = new G4Box("meshhole_box", 0.5 * meshhole_size, 0.5 * meshhole_size, 0.5 * meshhole_thickness);
// Subtract the hole from the beam box to form one mesh element
G4SubtractionSolid* meshsubtraction = new G4SubtractionSolid("meshsubtraction", meshbox, meshhole_box);
meshpiece_log = new G4LogicalVolume(meshsubtraction, SS, "meshpiece");

// Parameterisation for placing mesh pixels along the X-axis
CloserMeshParameterisation* meshParam = new CloserMeshParameterisation(
    148,              // Number of chambers (elements)
    -mesh_pitch * 7.5, // fStartX
    mesh_pitch, // fSpacingX
    0.5 * mesh_pitch, // fStartY
    mesh_pitch); // fSpacingY

G4PVParameterised* physimesh = new G4PVParameterised(
    "meshreplica",
    meshpiece_log,
    mesh_log,
    kXAxis,
    148,
    meshParam);

// --- Lower Gold Coating on Mesh ---
// Define a thin gold layer over the mesh (Au coating thickness = 5 um)

G4double Aumesh_thickness = 5 * um;
G4Tubs* Aumesh = new G4Tubs("Aumeshcage", 0, outerRadiusOfFilter, 0.5 * Aumesh_thickness, 0. * deg, 360. * deg);
Aumesh_log = new G4LogicalVolume(Aumesh, G4_Galactic, "Aumeshlog");
G4double AumeshPos_z = ZposFilter - halfhightOfAlFilter - (2 * halfhightOfPolyFilter) - mesh_thickness - 0.5 * Aumesh_thickness;
Aumesh_phys = new G4PVPlacement(0,
    G4ThreeVector(XifuPos_x, XifuPos_y, AumeshPos_z),
    Aumesh_log, "Aumeshphys", WorldLogVol, false, 0);

// Define gold pixels for the coating
G4Box* Aumeshbox = new G4Box("Aumesh_box", 0.5 * mesh_pitch, 0.5 * mesh_pitch, 0.5 * Aumesh_thickness);
G4double Aumeshhole_thickness = Aumesh_thickness + 1 * mm;
G4Box* Aumeshhole_box = new G4Box("Aumeshhole_box", 0.5 * meshhole_size, 0.5 * meshhole_size, 0.5 * Aumeshhole_thickness);
G4SubtractionSolid* Aumeshsubtraction = new G4SubtractionSolid("Aumeshsubtraction", Aumeshbox, Aumeshhole_box);
Aumeshpiece_log = new G4LogicalVolume(Aumeshsubtraction, Au, "Aumeshpiece");

// Use the same parameterisation as the mesh pixels for the Au coating
CloserMeshParameterisation* AumeshParam = new CloserMeshParameterisation(
    148,
    -mesh_pitch * 7.5,
    mesh_pitch,
    0.5 * mesh_pitch,
    mesh_pitch);

G4PVParameterised* physiAumesh = new G4PVParameterised(
    "Aumeshreplica",
    Aumeshpiece_log,
    Aumesh_log,
    kXAxis,
    148,
    AumeshParam);


// -------------------------------------------------------------------------------------------
// ----------------- Filter Carrier for First Filter ----------------------------------------
// -------------------------------------------------------------------------------------------
/*
G4Tubs* filtercarrier = new G4Tubs("filtercarrier", outerRadiusOfFilter, outerRadiusOfFilter + 3.85 * mm, 0.5 * 6.3 * mm, 0. * deg, 360. * deg);
G4LogicalVolume* filtercarrier_log = new G4LogicalVolume(filtercarrier, SS, "filtercarrier");
filtercarrier_phys = new G4PVPlacement(0,
    G4ThreeVector(0., 0., 113.16 * mm),
    filtercarrier_log, "filtercarrier", WorldLogVol, false, 0);

// Coating on the carrier: gold layer with 5 um thickness placed both above and below.
G4Tubs* filtercarrierCoating = new G4Tubs("filtercarrierCoating", outerRadiusOfFilter, outerRadiusOfFilter + 3.85 * mm, 0.5 * 5 * um, 0. * deg, 360. * deg);
G4LogicalVolume* filtercarrierCoating_log = new G4LogicalVolume(filtercarrierCoating, Au, "filtercarrierCoating");
filtercarrierCoatingDown_phys = new G4PVPlacement(0,
    G4ThreeVector(0., 0., 113.16 * mm - 0.5 * 6.3 * mm - 0.5 * 5 * um),
    filtercarrierCoating_log, "filtercarrierCoating", WorldLogVol, false, 0);
filtercarrierCoatingUp_phys = new G4PVPlacement(0,
    G4ThreeVector(0., 0., 113.16 * mm + 0.5 * 6.3 * mm + 0.5 * 5 * um),
    filtercarrierCoating_log, "filtercarrierCoating", WorldLogVol, false, 0);


*/
// -------------------------------------------------------------------------------------------
// ----------------- Second Radiation Filter (Two-Layer) -------------------------------------
// -------------------------------------------------------------------------------------------

/*
  For the second radiation filter:
    - Outer radius: half of 64 mm.
    - Positioned at Zposfilter2 = 130 mm.
    - Two layers are defined (Al filter and Poly filter).
*/

/*
G4double outerRadiusOffilter2 = 64. * 0.5 * mm;
G4double Zposfilter2 = 130 * mm;

// --- Aluminum Filter Layer (Second Filter) ---
G4Tubs* Alfilter2 = new G4Tubs("filter2", 0, outerRadiusOffilter2, halfhightOfAlFilter, 0. * deg, 360. * deg);
G4LogicalVolume* Alfilter2_log = new G4LogicalVolume(Alfilter2, Al, "Alfilter2");
Alfilter2_phys = new G4PVPlacement(0,
    G4ThreeVector(0., 0., Zposfilter2),
    Alfilter2_log, "Alfilter2", WorldLogVol, false, 0);

// --- Polymer Filter Layer (Second Filter) ---
G4Tubs* Polyfilter2 = new G4Tubs("filter2", 0, outerRadiusOffilter2, halfhightOfPolyFilter, 0. * deg, 360. * deg);
G4LogicalVolume* Polyfilter2_log = new G4LogicalVolume(Polyfilter2, kapton, "Polyfilter2");
Polyfilter2_phys = new G4PVPlacement(0,
    G4ThreeVector(0., 0., Zposfilter2 - halfhightOfAlFilter - halfhightOfPolyFilter),
    Polyfilter2_log, "Polyfilter2", WorldLogVol, false, 0);

// --- Apply the same step limits as for the first filter ---
Alfilter2_log->SetUserLimits(fStepLimitAlfilta);
Polyfilter2_log->SetUserLimits(fStepLimitPolyfilta);


// --- Mesh for Second Filter ---
// Mesh2 parameters: thicker mesh (135 um) with a larger pitch (5 mm)
G4double mesh2_thickness = 135 * um;
G4double mesh2_pitch = 5 * mm;

G4Tubs* mesh2 = new G4Tubs("mesh2cage", 0, outerRadiusOffilter2 + 6 * mm, 0.5 * mesh2_thickness, 0. * deg, 360. * deg);
mesh2_log = new G4LogicalVolume(mesh2, G4_Galactic, "mesh2log");
G4double mesh2Pos_z = Zposfilter2 - halfhightOfAlFilter - (2 * halfhightOfPolyFilter) - 0.5 * mesh2_thickness;
mesh2_phys = new G4PVPlacement(0,
    G4ThreeVector(XifuPos_x, XifuPos_y, mesh2Pos_z),
    mesh2_log, "mesh2phys", WorldLogVol, false, 0);

// --- Mesh2 Pixels ---
// Define a box for one mesh element
G4Box* mesh2box = new G4Box("mesh2_box", 0.5 * mesh2_pitch, 0.5 * mesh2_pitch, 0.5 * mesh2_thickness);
G4double mesh2beam_size = 75 * um;
G4double mesh2hole_size = mesh2_pitch - mesh2beam_size;
G4double mesh2hole_thickness = mesh2_thickness + 1 * mm;
G4Box* mesh2hole_box = new G4Box("mesh2hole_box", 0.5 * mesh2hole_size, 0.5 * mesh2hole_size, 0.5 * mesh2hole_thickness);
G4SubtractionSolid* mesh2subtraction = new G4SubtractionSolid("mesh2subtraction", mesh2box, mesh2hole_box);
mesh2piece_log = new G4LogicalVolume(mesh2subtraction, SS, "mesh2piece");

// Parameterisation for mesh2 pixels
mesh2Parameterisation* mesh2Param = new mesh2Parameterisation(
    142,
    -mesh2_pitch * 7,
    mesh2_pitch,
    0.5 * mesh2_pitch,
    mesh2_pitch);

G4PVParameterised* physimesh2 = new G4PVParameterised(
    "mesh2replica",
    mesh2piece_log,
    mesh2_log,
    kXAxis,
    142,
    mesh2Param);

// --- Lower Gold Coating on Mesh2 ---
// Create a thin Au layer over mesh2 using the same Aumesh_thickness as before.
G4Tubs* Aumesh2 = new G4Tubs("Aumesh2cage", 0, outerRadiusOffilter2 + 6 * mm, 0.5 * Aumesh_thickness, 0. * deg, 360. * deg);
Aumesh2_log = new G4LogicalVolume(Aumesh2, G4_Galactic, "Aumesh2log");
G4double Aumesh2Pos_z = Zposfilter2 - halfhightOfAlFilter - (2 * halfhightOfPolyFilter) - mesh2_thickness - 0.5 * Aumesh_thickness;
Aumesh2_phys = new G4PVPlacement(0,
    G4ThreeVector(XifuPos_x, XifuPos_y, Aumesh2Pos_z),
    Aumesh2_log, "Aumesh2phys", WorldLogVol, false, 0);

// Define Au pixels for mesh2 coating
G4Box* Aumesh2box = new G4Box("Aumesh2_box", 0.5 * mesh2_pitch, 0.5 * mesh2_pitch, 0.5 * Aumesh_thickness);
G4double Aumesh2hole_thickness = Aumesh_thickness + 1 * mm;
G4Box* Aumesh2hole_box = new G4Box("Aumesh2hole_box", 0.5 * mesh2hole_size, 0.5 * mesh2hole_size, 0.5 * Aumesh2hole_thickness);
G4SubtractionSolid* Aumesh2subtraction = new G4SubtractionSolid("Aumesh2subtraction", Aumesh2box, Aumesh2hole_box);
Aumesh2piece_log = new G4LogicalVolume(Aumesh2subtraction, Au, "Aumesh2piece");

// Use the same parameterisation for the gold coating on mesh2
mesh2Parameterisation* Aumesh2Param = new mesh2Parameterisation(
    142,
    -mesh2_pitch * 7,
    mesh2_pitch,
    0.5 * mesh2_pitch,
    mesh2_pitch);

G4PVParameterised* physiAumesh2 = new G4PVParameterised(
    "Aumesh2replica",
    Aumesh2piece_log,
    Aumesh2_log,
    kXAxis,
    142,
    Aumesh2Param);

// --- Filter Carrier for Second Filter ---
G4Tubs* filter2carrier = new G4Tubs("filter2carrier", outerRadiusOffilter2, 45 * mm, 0.5 * 6.3 * mm, 0. * deg, 360. * deg);
G4LogicalVolume* filter2carrier_log = new G4LogicalVolume(filter2carrier, SS, "filter2carrier");
filter2carrier_phys = new G4PVPlacement(0,
    G4ThreeVector(0., 0., 133.155 * mm),
    filter2carrier_log, "filter2carrier", WorldLogVol, false, 0);

G4Tubs* filter2carrierCoating = new G4Tubs("filter2carrierCoating", outerRadiusOffilter2, 45 * mm, 0.5 * 5 * um, 0. * deg, 360. * deg);
G4LogicalVolume* filter2carrierCoating_log = new G4LogicalVolume(filter2carrierCoating, Au, "filter2carrierCoating");
filter2carrierCoatingUp_phys = new G4PVPlacement(0,
    G4ThreeVector(0., 0., 133.155 * mm + 0.5 * 6.3 * mm + 0.5 * 5 * um),
    filter2carrierCoating_log, "filter2carrierCoating", WorldLogVol, false, 0);
filter2carrierCoatingDown_phys = new G4PVPlacement(0,
    G4ThreeVector(0., 0., 133.155 * mm - 0.5 * 6.3 * mm - 0.5 * 5 * um),
    filter2carrierCoating_log, "filter2carrierCoating", WorldLogVol, false, 0);

*/

// -------------------------------------------------------------------------------------------
// ----------------- Third Radiation Filter (Two-Layer) --------------------------------------
// -------------------------------------------------------------------------------------------

/*
  The third radiation filter is defined similarly to the previous filters.
  - Outer radius: half of 76 mm.
  - Positioned at Zposfilter3 = 180 mm.
*/

/*
G4double outerRadiusOffilter3 = 76. * 0.5 * mm;
G4double Zposfilter3 = 180 * mm;

// --- Aluminum Filter Layer (Third Filter) ---
G4Tubs* Alfilter3 = new G4Tubs("filter3", 0, outerRadiusOffilter3, halfhightOfAlFilter, 0. * deg, 360. * deg);
G4LogicalVolume* Alfilter3_log = new G4LogicalVolume(Alfilter3, Al, "Alfilter3");
Alfilter3_phys = new G4PVPlacement(0,
    G4ThreeVector(0., 0., Zposfilter3),
    Alfilter3_log, "Alfilter3", WorldLogVol, false, 0);

// --- Polymer Filter Layer (Third Filter) ---
G4Tubs* Polyfilter3 = new G4Tubs("filter3", 0, outerRadiusOffilter3, halfhightOfPolyFilter, 0. * deg, 360. * deg);
G4LogicalVolume* Polyfilter3_log = new G4LogicalVolume(Polyfilter3, kapton, "Polyfilter3");
Polyfilter3_phys = new G4PVPlacement(0,
    G4ThreeVector(0., 0., Zposfilter3 - halfhightOfAlFilter - halfhightOfPolyFilter),
    Polyfilter3_log, "Polyfilter3", WorldLogVol, false, 0);

// --- Apply Step Limits ---
Alfilter3_log->SetUserLimits(fStepLimitAlfilta);
Polyfilter3_log->SetUserLimits(fStepLimitPolyfilta);

// --- Mesh for Third Filter ---
// Mesh3 parameters reuse mesh2_thickness and mesh2_pitch for consistency.
G4Tubs* mesh3 = new G4Tubs("mesh3cage", 0, outerRadiusOffilter3 + 5 * mm, 0.5 * mesh2_thickness, 0. * deg, 360. * deg);
mesh3_log = new G4LogicalVolume(mesh3, G4_Galactic, "mesh3log");
G4double mesh3Pos_z = Zposfilter3 - halfhightOfAlFilter - (2 * halfhightOfPolyFilter) - 0.5 * mesh2_thickness;
mesh3_phys = new G4PVPlacement(0,
    G4ThreeVector(XifuPos_x, XifuPos_y, mesh3Pos_z),
    mesh3_log, "mesh3phys", WorldLogVol, false, 0);

// --- Mesh3 Pixels ---
// Use a dedicated parameterisation for mesh3 elements.
mesh3Parameterisation* mesh3Param = new mesh3Parameterisation(
    196,
    -mesh2_pitch * 8,
    mesh2_pitch,
    0.5 * mesh2_pitch,
    mesh2_pitch);

G4PVParameterised* physimesh3 = new G4PVParameterised(
    "mesh3replica",
    mesh2piece_log,    // Reusing mesh2piece_log (verify if this is intended)
    mesh3_log,
    kXAxis,
    196,
    mesh3Param);

// --- Lower Gold Coating on Mesh3 ---
G4Tubs* Aumesh3 = new G4Tubs("Aumesh3cage", 0, outerRadiusOffilter3 + 5 * mm, 0.5 * Aumesh_thickness, 0. * deg, 360. * deg);
Aumesh3_log = new G4LogicalVolume(Aumesh3, G4_Galactic, "Aumesh3log");
G4double Aumesh3Pos_z = Zposfilter3 - halfhightOfAlFilter - (2 * halfhightOfPolyFilter) - mesh2_thickness - 0.5 * Aumesh_thickness;
Aumesh3_phys = new G4PVPlacement(0,
    G4ThreeVector(XifuPos_x, XifuPos_y, Aumesh3Pos_z),
    Aumesh3_log, "Aumesh3phys", WorldLogVol, false, 0);

// --- Mesh3 Gold Coating Pixels ---
// Use the same parameterisation as for the third mesh's pixels.
mesh3Parameterisation* Aumesh3Param = new mesh3Parameterisation(
    196,
    -mesh2_pitch * 8,
    mesh2_pitch,
    0.5 * mesh2_pitch,
    mesh2_pitch);

G4PVParameterised* physiAumesh3 = new G4PVParameterised(
    "Aumesh3replica",
    Aumesh2piece_log,    // Reusing Aumesh2piece_log (verify if intended)
    Aumesh3_log,
    kXAxis,
    196,
    Aumesh3Param);
*/

 //------------------------------------------------------------------------------------------------------
//---------------------  Fourth Radiation Filter  ---------------------------------------
//------------------------------------------------------------------------------------------------------
/*
  The fourth radiation filter is built in two layers:
    - An aluminum (Al) filter layer.
    - A polymer (kapton) filter layer.
  It is defined as a cylindrical volume (G4Tubs) and then further subdivided into a stainless 
  steel mesh with a thin gold (Au) coating.
*/
/*
//--------------------- Filter Layers ---------------------
// Outer radius is defined as half of 88 mm.
G4double outerRadiusOffilter4 = 88.0 * 0.5 * mm;
// Z-position for the fourth filter.
G4double Zposfilter4 = 210 * mm;

// ----- Layer 1: Aluminum Filter -----
G4Tubs* Alfilter4 = new G4Tubs("filter4", 0, outerRadiusOffilter4, halfhightOfAlFilter, 0.0 * deg, 360.0 * deg);
G4LogicalVolume* Alfilter4_log = new G4LogicalVolume(Alfilter4, Al, "Alfilter4");
Alfilter4_phys = new G4PVPlacement(0,
    G4ThreeVector(0., 0., Zposfilter4),
    Alfilter4_log, "Alfilter4", WorldLogVol, false, 0);

// ----- Layer 2: Polymer (Kapton) Filter -----
G4Tubs* Polyfilter4 = new G4Tubs("filter4", 0, outerRadiusOffilter4, halfhightOfPolyFilter, 0.0 * deg, 360.0 * deg);
G4LogicalVolume* Polyfilter4_log = new G4LogicalVolume(Polyfilter4, kapton, "Polyfilter4");
Polyfilter4_phys = new G4PVPlacement(0,
    G4ThreeVector(0., 0., Zposfilter4 - halfhightOfAlFilter - halfhightOfPolyFilter),
    Polyfilter4_log, "Polyfilter4", WorldLogVol, false, 0);

// ----- Apply Step Limits to Filter Layers -----
Alfilter4_log->SetUserLimits(fStepLimitAlfilta);
Polyfilter4_log->SetUserLimits(fStepLimitPolyfilta);

*/

//--------------------- Mesh for Fourth Filter ---------------------
/*
  The mesh encloses the filter and is defined as a cylindrical volume.
  - It uses a thickness (mesh2_thickness) that is already defined (e.g. 130 µm).
  - The mesh outer radius is extended by 5 mm.
  - The mesh is filled with G4_Galactic (used as a mother volume) and later subdivided.
*/

/*
G4Tubs* mesh4 = new G4Tubs("mesh4cage", 0, outerRadiusOffilter4 + 5 * mm, 0.5 * mesh2_thickness, 0.0 * deg, 360.0 * deg);
mesh4_log = new G4LogicalVolume(mesh4, G4_Galactic, "mesh4log");
G4double mesh4Pos_z = Zposfilter4 - halfhightOfAlFilter - (2 * halfhightOfPolyFilter) - 0.5 * mesh2_thickness;
mesh4_phys = new G4PVPlacement(0,
    G4ThreeVector(XifuPos_x, XifuPos_y, mesh4Pos_z),
    mesh4_log, "mesh4phys", WorldLogVol, false, 0);

// ----- Mesh4 Pixels -----
// Create a parameterisation to divide mesh4 into 256 small replicates along the X-axis.
// The parameterisation positions each "mesh pixel" (mesh2piece_log) within mesh4.
mesh4Parameterisation* mesh4Param = new mesh4Parameterisation(
    256,                          // Number of replicas (chambers)
    -mesh2_pitch * 9.5,           // Starting offset along X
    mesh2_pitch,                  // Replication pitch
    0.5 * mesh2_pitch,            // Half-pitch (for centering)
    mesh2_pitch);                 // Pitch value
G4PVParameterised* physimesh4 = new G4PVParameterised(
    "mesh4replica",               // Replica name
    mesh2piece_log,               // Logical volume of one mesh piece (predefined)
    mesh4_log,                    // Mother logical volume (mesh4)
    kXAxis,                      // Replicas placed along the X-axis
    256,                         // Number of replicas
    mesh4Param);                 // Parameterisation object

// ----- Lower Gold Coating on Mesh4 -----
// Define a thin gold coating over mesh4 using Aumesh_thickness.
G4Tubs* Aumesh4 = new G4Tubs("Aumesh4cage", 0, outerRadiusOffilter4 + 5 * mm, 0.5 * Aumesh_thickness, 0.0 * deg, 360.0 * deg);
Aumesh4_log = new G4LogicalVolume(Aumesh4, G4_Galactic, "Aumesh4log");
G4double Aumesh4Pos_z = Zposfilter4 - halfhightOfAlFilter - (2 * halfhightOfPolyFilter) - mesh2_thickness - 0.5 * Aumesh_thickness;
Aumesh4_phys = new G4PVPlacement(0,
    G4ThreeVector(XifuPos_x, XifuPos_y, Aumesh4Pos_z),
    Aumesh4_log, "Aumesh4phys", WorldLogVol, false, 0);

// ----- Gold Coating Pixels on Mesh4 -----
// Use a similar parameterisation as mesh4 to subdivide the Au coating.
mesh4Parameterisation* Aumesh4Param = new mesh4Parameterisation(
    256,
    -mesh2_pitch * 9.5,
    mesh2_pitch,
    0.5 * mesh2_pitch,
    mesh2_pitch);
G4PVParameterised* physiAumesh4 = new G4PVParameterised(
    "Aumesh4replica",             // Replica name
    Aumesh2piece_log,             // Logical volume for one Au pixel (predefined)
    Aumesh4_log,                  // Mother logical volume (Au coating)
    kXAxis,                     // Placement axis
    256,                        // Number of replicas
    Aumesh4Param);              // Parameterisation object


*/

    //------------------------------------------------------------------------------------------------------
//---------------------  Fifth Radiation Filter  ---------------------------------------
//------------------------------------------------------------------------------------------------------
/*
  The fifth radiation filter consists of two layers (an Aluminum layer and a Polymer (kapton) layer),
  followed by a stainless steel mesh with a lower gold coating. The filter is placed at Zposfilter5.
*/
/*
//----- Define global parameters for this filter:
G4double outerRadiusOffilter5 = 100.0 * 0.5 * mm;  // Outer radius of the filter (half of 100 mm)
G4double Zposfilter5 = 240 * mm;                   // Z-position of the filter

//----- Layer 1: Aluminum Filter Layer -----
// Create an Aluminum filter volume.
G4Tubs* Alfilter5 = new G4Tubs("filter5", 0, outerRadiusOffilter5, halfhightOfAlFilter, 0.0 * deg, 360.0 * deg);
G4LogicalVolume* Alfilter5_log = new G4LogicalVolume(Alfilter5, Al, "Alfilter5");
Alfilter5_phys = new G4PVPlacement(
    0,
    G4ThreeVector(0., 0., Zposfilter5),
    Alfilter5_log, "Alfilter5", WorldLogVol, false, 0);

//----- Layer 2: Polymer (Kapton) Filter Layer -----
// Create a Kapton filter volume.
G4Tubs* Polyfilter5 = new G4Tubs("filter5", 0, outerRadiusOffilter5, halfhightOfPolyFilter, 0.0 * deg, 360.0 * deg);
G4LogicalVolume* Polyfilter5_log = new G4LogicalVolume(Polyfilter5, kapton, "Polyfilter5");
Polyfilter5_phys = new G4PVPlacement(
    0,
    G4ThreeVector(0., 0., Zposfilter5 - halfhightOfAlFilter - halfhightOfPolyFilter),
    Polyfilter5_log, "Polyfilter5", WorldLogVol, false, 0);

//----- Apply Step Limits for Fifth Filter -----
Alfilter5_log->SetUserLimits(fStepLimitAlfilta);
Polyfilter5_log->SetUserLimits(fStepLimitPolyfilta);

//----- Mesh Surrounding the Filter -----
// The mesh is defined as a cylindrical tube surrounding the filter.
// It uses mesh2_thickness (e.g., 130 um) and is extended by 5 mm on the outer radius.
G4Tubs* mesh5 = new G4Tubs("mesh5cage", 0, outerRadiusOffilter5 + 5 * mm, 0.5 * mesh2_thickness, 0.0 * deg, 360.0 * deg);
mesh5_log = new G4LogicalVolume(mesh5, G4_Galactic, "mesh5log");
G4double mesh5Pos_z = Zposfilter5 - halfhightOfAlFilter - (2 * halfhightOfPolyFilter) - 0.5 * mesh2_thickness;
mesh5_phys = new G4PVPlacement(
    0,
    G4ThreeVector(XifuPos_x, XifuPos_y, mesh5Pos_z),
    mesh5_log, "mesh5phys", WorldLogVol, false, 0);

//----- Mesh5 Pixels -----
// The mesh is subdivided into 332 identical pieces using a parameterisation.
mesh5Parameterisation* mesh5Param = new mesh5Parameterisation(
    332,                           // number of replicas
    -mesh2_pitch * 10.5,           // starting offset along the X-axis
    mesh2_pitch,                   // replication pitch
    0.5 * mesh2_pitch,             // half pitch (for centering)
    mesh2_pitch);                  // pitch value

G4PVParameterised* physimesh5 = new G4PVParameterised(
    "mesh5replica",                // replica name
    mesh2piece_log,                // logical volume for one mesh piece (pre-defined)
    mesh5_log,                     // mother logical volume (mesh5)
    kXAxis,                        // replicas placed along the X-axis
    332,                           // number of replicas
    mesh5Param);                   // parameterisation object

//----- Lower Gold Coating on Mesh5 -----
// Create a thin gold layer (using Aumesh_thickness) that coats the mesh.
G4Tubs* Aumesh5 = new G4Tubs("Aumesh5cage", 0, outerRadiusOffilter5 + 5 * mm, 0.5 * Aumesh_thickness, 0.0 * deg, 360.0 * deg);
Aumesh5_log = new G4LogicalVolume(Aumesh5, G4_Galactic, "Aumesh5log");
G4double Aumesh5Pos_z = Zposfilter5 - halfhightOfAlFilter - (2 * halfhightOfPolyFilter) - mesh2_thickness - 0.5 * Aumesh_thickness;
Aumesh5_phys = new G4PVPlacement(
    0,
    G4ThreeVector(XifuPos_x, XifuPos_y, Aumesh5Pos_z),
    Aumesh5_log, "Aumesh5phys", WorldLogVol, false, 0);

//----- Gold Coating Pixels on Mesh5 -----
// Subdivide the gold layer using the same replication parameters.
mesh5Parameterisation* Aumesh5Param = new mesh5Parameterisation(
    332,
    -mesh2_pitch * 10.5,
    mesh2_pitch,
    0.5 * mesh2_pitch,
    mesh2_pitch);

G4PVParameterised* physiAumesh5 = new G4PVParameterised(
    "Aumesh5replica",              // replica name
    Aumesh2piece_log,              // logical volume for one Au pixel (pre-defined)
    Aumesh5_log,                   // mother logical volume (gold coating)
    kXAxis,                        // placement axis
    332,                           // number of replicas
    Aumesh5Param);                 // parameterisation object

*/
//------------------------------------------------------------------------------------------------------
//------------------------------ external FPA (old model) ----------------------------------------------
//------------------------------------------------------------------------------------------------------

//-------------------------------------------------------------------------------------------------
//----------------------------------------   Ring   ---------------------------------------------
//-------------------------------------------------------------------------------------------------
/*
  The Ring is defined as a cylindrical (G4Tubs) volume that is then modified by
  successive subtractions of a box ("cuts_box") at specified positions and rotations.
*/

/*
G4double hightOfRing = 85 * mm;
G4Tubs* Ring = new G4Tubs("Ring", 57.9 * mm, 75 * mm, 0.5 * hightOfRing, 0 * deg, 360 * deg);

// Define the dimensions of the subtraction box.
G4double cuts_x = 28.068 * mm;
G4double cuts_y = 84.4038 * mm;
G4double cuts_z = 85.1 * mm;
G4Box* cuts_box = new G4Box("cuts_box", 0.5 * cuts_x, 0.5 * cuts_y, 0.5 * cuts_z);

// First subtraction: shift the box by (-76.0340221 mm, 0, 0).
G4ThreeVector cutspos(-76.0340221 * mm, 0, 0);
G4SubtractionSolid* Ringsub = new G4SubtractionSolid("Ringsub", Ring, cuts_box, 0, cutspos);

// Second subtraction: rotate the box by 60° about Z and subtract at (38.0170111 mm, -65.8473947 mm, 0).
G4RotationMatrix* cutsrotm = new G4RotationMatrix();
cutsrotm->rotateZ(60 * deg);
G4ThreeVector cutspos2(38.0170111 * mm, -65.8473947 * mm, 0);
G4SubtractionSolid* Ringsub2 = new G4SubtractionSolid("Ringsub2", Ringsub, cuts_box, cutsrotm, cutspos2);

// Third subtraction: apply an additional 60° rotation (cumulative) and subtract at (38.0170111 mm, 65.8473947 mm, 0).
cutsrotm->rotateZ(60 * deg);
G4ThreeVector cutspos3(38.0170111 * mm, 65.8473947 * mm, 0);
G4SubtractionSolid* Ringsub3 = new G4SubtractionSolid("Ringsub3", Ringsub2, cuts_box, cutsrotm, cutspos3);

// Create the final logical volume for the Ring using the modified solid.
G4LogicalVolume* Ring_log = new G4LogicalVolume(Ringsub3, RingAl, "Ring");
Ring_phys = new G4PVPlacement(
    0,  // no rotation
    G4ThreeVector(0., 0., -22 * mm), // position
    Ring_log, "Ring", WorldLogVol, false, 0);

*/


//-------------------------------------------------------------------------------------------------
//-------------------------------------  Old Niobium shield  --------------------------------------
//-------------------------------------------------------------------------------------------------

G4Tubs*   BottomCyl = new G4Tubs("BottomCyl", 9*mm, 9.5*mm, 22*0.5, 0*deg, 360*deg);
BottomCyl_log =new G4LogicalVolume(BottomCyl,Nb,"BottomCyl");
G4double BottomCyl_x=XifuPos_x;
G4double BottomCyl_y=XifuPos_y;
G4double BottomCyl_z=-98.503*mm;

 BottomCyl_phys=new G4PVPlacement(0, G4ThreeVector(BottomCyl_x,BottomCyl_y,BottomCyl_z),BottomCyl_log,"BottomCyl",WorldLogVol, false, 0);

//------------

G4Tubs*   BottomPlate = new G4Tubs("BottomPlate", 9*mm, 54*mm, 0.5*0.5*mm, 0*deg, 360*deg);
BottomPlate_log =new G4LogicalVolume(BottomPlate,Nb,"BottomPlate");
G4double BottomPlate_x=XifuPos_x;
G4double BottomPlate_y=XifuPos_y;
G4double BottomPlate_z=-87.253*mm;

 BottomPlate_phys=new G4PVPlacement(0, G4ThreeVector(BottomPlate_x,BottomPlate_y,BottomPlate_z),BottomPlate_log,"BottomPlate",WorldLogVol, false, 0);


//------------

G4Tubs*   Bottom = new G4Tubs("Bottom",51*mm, 54*mm, 12.6*0.5*mm, 0*deg, 360*deg);
Bottom_log =new G4LogicalVolume(Bottom,Nb,"Bottom");
G4double Bottom_x=XifuPos_x;
G4double Bottom_y=XifuPos_y;
G4double Bottom_z=-80.703*mm;

 Bottom_phys=new G4PVPlacement(0, G4ThreeVector(Bottom_x,Bottom_y,Bottom_z),Bottom_log,"Bottom",WorldLogVol, false, 0);


//------------

//G4Tubs*   Side = new G4Tubs("Side",56*mm, 56.5*mm, 103*0.5*mm, 0*deg, 360*deg);
G4Tubs*   Side = new G4Tubs("Side",51*mm, 51.5*mm, 14.4*0.5*mm, 0*deg, 360*deg);

Side_log =new G4LogicalVolume(Side,Nb,"Side");
G4double Side_x=XifuPos_x;
G4double Side_y=XifuPos_y;
G4double Side_z=-22.903-103*0.5+14.4*0.5*mm;

 Side_phys=new G4PVPlacement(0, G4ThreeVector(Side_x,Side_y,Side_z),Side_log,"Side",WorldLogVol, false, 0);



//-------------------------------------------------------------------------------------------------
//-------------------------------------  Approximated gold shield  --------------------------------------
//-------------------------------------------------------------------------------------------------

G4double GshieldinnerUPradius = 13.5*mm;
G4double GshieldHthickness = 0.04*mm; // the projected thickness to have 10 um of gold
G4double GshieldinnerDOWNradius = 50.5*mm;
G4double GshieldHeight = 8.79*mm;

// Gold coating for Nb shield.
G4Cons* Gshield = new G4Cons("Gshield", GshieldinnerDOWNradius, GshieldinnerDOWNradius + GshieldHthickness,GshieldinnerUPradius, GshieldinnerUPradius + GshieldHthickness, 0.5 * GshieldHeight,  0 * deg, 360 * deg);
G4LogicalVolume* Gshield_log = new G4LogicalVolume(Gshield, Au, "Gshield");
Gshield_phys = new G4PVPlacement(0, G4ThreeVector(0., 0., 10.15 * mm - 0.047*mm), Gshield_log, "Gshield", WorldLogVol, false, 0);


G4Tubs*   Gshield2 = new G4Tubs("Gshield2",GshieldinnerDOWNradius+0.1*mm, GshieldinnerDOWNradius+0.1*mm+10*um, 6*0.5*mm, 0*deg, 360*deg);
Gshield2_log =new G4LogicalVolume(Gshield2,Au,"Gshield2");
G4double Gshield2_x=XifuPos_x;
G4double Gshield2_y=XifuPos_y;
G4double Gshield2_z=10.15 - GshieldHeight*0.5 - 6*0.5 * mm -0.047*mm ;

Gshield2_phys=new G4PVPlacement(0, G4ThreeVector(Gshield2_x,Gshield2_y,Gshield2_z),Gshield2_log,"Gshield2",WorldLogVol, false, 0);


//-------------------------------------------------------------------------------------------------
//-------------------------------------  Approximated gold shield upper cone --------------------------------------
//-------------------------------------------------------------------------------------------------

// Define dimensions for the AuShield (gold)
G4double AuShieldlowerDiameter = 25.31 * mm;  // External lower diameter
G4double AuShieldupperDiameter = 48.54 * mm;  // External upper diameter
G4double AuShieldthickness     = 10 * um;      // 10 µm thickness (toward the inside)
G4double AuShieldheight        = 93.44 * mm;   // Total height of the cone

// Compute radii for the lower face (no extra margin)
G4double AuShieldlowerOuterRadius = AuShieldlowerDiameter / 2.0;         
G4double AuShieldlowerInnerRadius = AuShieldlowerOuterRadius - AuShieldthickness;  

// Compute radii for the upper face (no extra margin)
G4double AuShieldupperOuterRadius = AuShieldupperDiameter / 2.0;        
G4double AuShieldupperInnerRadius = AuShieldupperOuterRadius - AuShieldthickness;  

// Create the AuShield as a truncated cone
G4Cons* AuShield = new G4Cons("AuShield",
    AuShieldlowerInnerRadius,  // lower face inner radius
    AuShieldlowerOuterRadius,  // lower face outer radius
    AuShieldupperInnerRadius,  // upper face inner radius
    AuShieldupperOuterRadius,  // upper face outer radius
    0.5 * AuShieldheight,      // half-height
    0 * deg, 360 * deg);       // full 360° sweep

G4LogicalVolume* AuShield_log = new G4LogicalVolume(AuShield, Au, "AuShield");

AuShield_phys = new G4PVPlacement(
    0,
    G4ThreeVector(0, 0, 67.225 * mm), 
    AuShield_log, 
    "AuShieldUpperCone", 
    WorldLogVol, 
    false, 
    0);

//-------------------------------------------------------------------------------------------------
//-------------------------------------  Approximated PEEK shield upper cone --------------------------------------
//-------------------------------------------------------------------------------------------------

// Define PEEK shield thickness (250 µm)
G4double PEEKThickness = 250 * um; // 0.25 mm

// For the lower face of the PEEK shield:
// Outer radius matches the inner radius of the AuShield's lower face.
G4double PEEKLowerOuterRadius = AuShieldlowerInnerRadius;
G4double PEEKLowerInnerRadius = PEEKLowerOuterRadius - PEEKThickness;

// For the upper face of the PEEK shield:
// Outer radius matches the inner radius of the AuShield's upper face.
G4double PEEKUpperOuterRadius = AuShieldupperInnerRadius;
G4double PEEKUpperInnerRadius = PEEKUpperOuterRadius - PEEKThickness;

G4Cons* PEEKShield = new G4Cons("PEEKShield",
    PEEKLowerInnerRadius,  // lower face inner radius
    PEEKLowerOuterRadius,  // lower face outer radius
    PEEKUpperInnerRadius,  // upper face inner radius
    PEEKUpperOuterRadius,  // upper face outer radius
    0.5 * AuShieldheight,    // half-height
    0 * deg, 360 * deg);     // full 360° sweep

G4LogicalVolume* PEEKShield_log = new G4LogicalVolume(PEEKShield, PEEK, "PEEKShieldUpperCone");

new G4PVPlacement(
    0,
    G4ThreeVector(0, 0, 67.225 * mm),
    PEEKShield_log,
    "PEEKShieldUpperCone",
    WorldLogVol,
    false,
    0);

//-------------------------------------------------------------------------------------------------
//-------------------------------------  Approximated niobium shield upper cone --------------------------------------
//-------------------------------------------------------------------------------------------------

// Define Nb shield thickness (500 µm)
G4double NbShieldThickness = 500 * um; // 0.5 mm

// For the lower face of the Nb shield:
// The inner radius matches the outer radius of the AuShield's lower face.
G4double NbShieldLowerInnerRadius = AuShieldlowerDiameter / 2.0; // 25.31/2 = 12.655 mm
G4double NbShieldLowerOuterRadius = NbShieldLowerInnerRadius + NbShieldThickness; // 12.655 + 0.5 = 13.155 mm

// For the upper face of the Nb shield:
// The inner radius matches the outer radius of the AuShield's upper face.
G4double NbShieldUpperInnerRadius = AuShieldupperDiameter / 2.0; // 48.54/2 = 24.27 mm
G4double NbShieldUpperOuterRadius = NbShieldUpperInnerRadius + NbShieldThickness; // 24.27 + 0.5 = 24.77 mm

G4Cons* NbShield = new G4Cons("NbShield",
    NbShieldLowerInnerRadius,  // lower face inner radius
    NbShieldLowerOuterRadius,  // lower face outer radius
    NbShieldUpperInnerRadius,  // upper face inner radius
    NbShieldUpperOuterRadius,  // upper face outer radius
    0.5 * AuShieldheight,      // half-height (same as AuShield)
    0 * deg, 360 * deg);       // full 360° sweep

G4LogicalVolume* NbShield_log = new G4LogicalVolume(NbShield, Nb, "NbShieldUpperCone");

new G4PVPlacement(
    0,
    G4ThreeVector(0, 0, ZposNbShield),
    NbShield_log,
    "NbShieldUpperCone",
    WorldLogVol,
    false,
    0);


    
//-------------------------------------------------------------------------------------------------
//-----------------------------------   50 mK FPA Shield   ----------------------------------------
//-------------------------------------------------------------------------------------------------
/*
  The 50 mK FPA shield is built from several cylindrical parts (bot cylinder, bottom plate,
  side, top plate, and top cylinder) using G4Tubs. The material used is Cryoperm.
*/

// Bottom Cylinder of the shield.
G4Tubs* cinquantamKshield_botcyl = new G4Tubs("cinquantamKshield", 15 * mm, 16 * mm, 0.5 * 29 * mm, 0 * deg, 360 * deg);
G4LogicalVolume* cinquantamKshield_botcyl_log = new G4LogicalVolume(cinquantamKshield_botcyl, Cryoperm, "cinquantamKshield_botcyl");
cinquantamKshield_botcyl_phys = new G4PVPlacement(
    0,
    G4ThreeVector(0, 0, -116 * mm),
    cinquantamKshield_botcyl_log, "cinquantamKshield_botcyl", WorldLogVol, false, 0);

// Bottom Plate.
G4Tubs* cinquantamKshield_botplate = new G4Tubs("cinquantamKshield", 15 * mm, 80 * mm, 0.5 * 1 * mm, 0 * deg, 360 * deg);
G4LogicalVolume* cinquantamKshield_botplate_log = new G4LogicalVolume(cinquantamKshield_botplate, Cryoperm, "cinquantamKshield_botplate");
cinquantamKshield_botplate_phys = new G4PVPlacement(
    0,
    G4ThreeVector(0, 0, -101 * mm),
    cinquantamKshield_botplate_log, "cinquantamKshield_botplate", WorldLogVol, false, 0);

// Side Section.
G4Tubs* cinquantamKshield_side = new G4Tubs("cinquantamKshield", 79 * mm, 80 * mm, 0.5 * 145 * mm, 0 * deg, 360 * deg);
G4LogicalVolume* cinquantamKshield_side_log = new G4LogicalVolume(cinquantamKshield_side, Cryoperm, "cinquantamKshield_side");
cinquantamKshield_side_phys = new G4PVPlacement(
    0,
    G4ThreeVector(0, 0, -28 * mm),
    cinquantamKshield_side_log, "cinquantamKshield_side", WorldLogVol, false, 0);

// Top Plate.
G4Tubs* cinquantamKshield_topplate = new G4Tubs("cinquantamKshield", 31.85 * mm, 80 * mm, 0.5 * 1 * mm, 0 * deg, 360 * deg);
G4LogicalVolume* cinquantamKshield_topplate_log = new G4LogicalVolume(cinquantamKshield_topplate, Cryoperm, "cinquantamKshield_topplate");
cinquantamKshield_topplate_phys = new G4PVPlacement(
    0,
    G4ThreeVector(0, 0, 45 * mm),
    cinquantamKshield_topplate_log, "cinquantamKshield_topplate", WorldLogVol, false, 0);
/*
// Top Cylinder.
G4Tubs* cinquantamKshield_topcyl = new G4Tubs("cinquantamKshield", 31.85 * mm, 32.85 * mm, 0.5 * 74 * mm, 0 * deg, 360 * deg);
G4LogicalVolume* cinquantamKshield_topcyl_log = new G4LogicalVolume(cinquantamKshield_topcyl, Cryoperm, "cinquantamKshield_topcyl");
cinquantamKshield_topcyl_phys = new G4PVPlacement(
    0,
    G4ThreeVector(0, 0, 82.5 * mm),
    cinquantamKshield_topcyl_log, "cinquantamKshield_topcyl", WorldLogVol, false, 0);
*/

// Top Cylinder testing. ora il cilindro termina a filo con il niobio, e ce ne è un secondo pezzo separato per identificare la provenienza della riga a 7.4 keV
G4Tubs* cinquantamKshield_topcyl = new G4Tubs("cinquantamKshield", 31.85 * mm, 32.85 * mm, 0.5 * 68.5 * mm, 0 * deg, 360 * deg);
G4LogicalVolume* cinquantamKshield_topcyl_log = new G4LogicalVolume(cinquantamKshield_topcyl, Cryoperm, "cinquantamKshield_topcyl");
cinquantamKshield_topcyl_phys = new G4PVPlacement(0, G4ThreeVector(0, 0, 79.75 * mm), cinquantamKshield_topcyl_log, "cinquantamKshield_topcyl", WorldLogVol, false, 0);

G4Tubs* cinquantamKshield_topcyl2 = new G4Tubs("cinquantamKshield", 31.85 * mm, 32.85 * mm, 0.5 * (74-68.5) * mm, 0 * deg, 360 * deg);
G4LogicalVolume* cinquantamKshield_topcyl2_log = new G4LogicalVolume(cinquantamKshield_topcyl2, Cryoperm, "cinquantamKshield_topcyl2");
cinquantamKshield_topcyl2_phys = new G4PVPlacement(0,G4ThreeVector(0, 0, 116.75 * mm), cinquantamKshield_topcyl2_log, "cinquantamKshield_topcyl2", WorldLogVol, false, 0);



//-------------------------------------------------------------------------------------------------
//-------------------------------------   300 mK Shield   -----------------------------------------
//-------------------------------------------------------------------------------------------------
/*
  The 300 mK shield is composed of several extruded solids that define the bottom plate,
  side, and top plate. Subtraction operations are used to form holes in the extruded shapes.
*/

// --- 300 mK Shield: Bottom Plate ---
std::vector<G4TwoVector> shapeVertices(6);
shapeVertices[0] = G4TwoVector(58.936 * mm, 154.115 * mm);
shapeVertices[1] = G4TwoVector(104 * mm, 128.098 * mm);
shapeVertices[2] = G4TwoVector(104 * mm, -128.098 * mm);
shapeVertices[3] = G4TwoVector(58.936 * mm, -154.115 * mm);
shapeVertices[4] = G4TwoVector(-162.936 * mm, -26.018 * mm);
shapeVertices[5] = G4TwoVector(-162.936 * mm, 26.018 * mm);

// Create an extruded solid (MyShape) with a thickness of 2.65 mm.
G4ExtrudedSolid* MyShape = new G4ExtrudedSolid("MyShape", shapeVertices, 0.5 * 2.65 * mm, G4TwoVector(0, 0), 1.0, G4TwoVector(0, 0), 1.0);
// Define a cylindrical hole.
G4Tubs* MyHole = new G4Tubs("MyHole", 0, 19 * mm, 0.5 * 3 * mm, 0 * deg, 360 * deg);
G4ThreeVector holepos(0, 0, 0);
// Subtract the hole from the extruded solid.
G4SubtractionSolid* trecentomKbotPlate = new G4SubtractionSolid("trecentomKbotPlate", MyShape, MyHole, 0, holepos);
G4LogicalVolume* trecentomKbotPlate_log = new G4LogicalVolume(trecentomKbotPlate, Al, "trecentomKbotPlate");
trecentomKbotPlate_phys = new G4PVPlacement(
    0,
    G4ThreeVector(0, 0, -110.178 * mm),
    trecentomKbotPlate_log, "trecentomKbotPlate", WorldLogVol, false, 0);

// --- 300 mK Shield: Side Section ---
G4ExtrudedSolid* MyShape2 = new G4ExtrudedSolid("MyShape2", shapeVertices, 0.5 * 215.35 * mm, G4TwoVector(0, 0), 1.0, G4TwoVector(0, 0), 1.0);
std::vector<G4TwoVector> innerHole(6);
innerHole[0] = G4TwoVector(58.936 * mm, 149.762 * mm);
innerHole[1] = G4TwoVector(100.23 * mm, 125.921 * mm);
innerHole[2] = G4TwoVector(100.23 * mm, -125.921 * mm);
innerHole[3] = G4TwoVector(58.936 * mm, -149.762 * mm);
innerHole[4] = G4TwoVector(-159.166 * mm, -23.841 * mm);
innerHole[5] = G4TwoVector(-159.166 * mm, 23.841 * mm);
G4ExtrudedSolid* MyInnerShape = new G4ExtrudedSolid("MyInnerShape", innerHole, 0.5 * 216 * mm, G4TwoVector(0, 0), 1.0, G4TwoVector(0, 0), 1.0);
G4SubtractionSolid* trecentomKside = new G4SubtractionSolid("trecentomKside", MyShape2, MyInnerShape, 0, holepos);
G4LogicalVolume* trecentomKside_log = new G4LogicalVolume(trecentomKside, Al, "trecentomKside");
trecentomKside_phys = new G4PVPlacement(
    0,
    G4ThreeVector(0, 0, -1.178 * mm),
    trecentomKside_log, "trecentomKside", WorldLogVol, false, 0);

// --- 300 mK Shield: Top Plate ---
G4ExtrudedSolid* MyShape3 = new G4ExtrudedSolid("MyShape3", shapeVertices, 0.5 * 10.87 * mm, G4TwoVector(0, 0), 1.0, G4TwoVector(0, 0), 1.0);
G4Tubs* MyHole2 = new G4Tubs("MyHole2", 0, 36.85 * mm, 0.5 * 11 * mm, 0 * deg, 360 * deg);
G4SubtractionSolid* trecentomKtopPlate = new G4SubtractionSolid("trecentomKtopPlate", MyShape3, MyHole2, 0, holepos);
G4LogicalVolume* trecentomKtopPlate_log = new G4LogicalVolume(trecentomKtopPlate, Al, "trecentomKtopPlate");
trecentomKtopPlate_phys = new G4PVPlacement(
    0,
    G4ThreeVector(0, 0, 111.932 * mm),
    trecentomKtopPlate_log, "trecentomKtopPlate", WorldLogVol, false, 0);

// --- 300 mK Shield: Top Cylinder ---
G4Tubs* trecentomKshield_topcyl = new G4Tubs("trecentomKshield", 36.85 * mm, 39 * mm, 0.5 * 12 * mm, 0 * deg, 360 * deg);
G4LogicalVolume* trecentomKshield_topcyl_log = new G4LogicalVolume(trecentomKshield_topcyl, Al, "trecentomKshield_topcyl");
trecentomKshield_topcyl_phys = new G4PVPlacement(
    0,
    G4ThreeVector(0, 0, 123.367 * mm),
    trecentomKshield_topcyl_log, "trecentomKshield_topcyl", WorldLogVol, false, 0);


//-------------------------------------------------------------------------------------------------
//----------------------------------------   Cage   ---------------------------------------------
//-------------------------------------------------------------------------------------------------
/*
  The Cage is built from several components:
    - Supporting columns (full and empty)
    - Walls and mini-walls
    - External walls and boards
    - A funnel defined in multiple pieces
*/

// --- Supporting Columns (Full) ---
G4double hightOfcagecolumn = 64.99 * mm;
G4Tubs* cagecolumn = new G4Tubs("cagecolumn", 0, 3.99 * mm, 0.5 * hightOfcagecolumn, 0 * deg, 360 * deg);
G4LogicalVolume* cagecolumn_log = new G4LogicalVolume(cagecolumn, Cu, "cagecolumn");

// Place full columns at specified positions.
cagecolumn_phys = new G4PVPlacement(0, G4ThreeVector(45.75 * mm, 0, -36.5027 * mm),
    cagecolumn_log, "cagecolumn", WorldLogVol, false, 0);
cagecolumn2_phys = new G4PVPlacement(0, G4ThreeVector(-45.75 * mm, 0, -36.5027 * mm),
    cagecolumn_log, "cagecolumn", WorldLogVol, false, 0);
cagecolumn3_phys = new G4PVPlacement(0, G4ThreeVector(22.875 * mm, 39.621 * mm, -36.5027 * mm),
    cagecolumn_log, "cagecolumn", WorldLogVol, false, 0);
cagecolumn4_phys = new G4PVPlacement(0, G4ThreeVector(22.875 * mm, -39.621 * mm, -36.5027 * mm),
    cagecolumn_log, "cagecolumn", WorldLogVol, false, 0);
cagecolumn5_phys = new G4PVPlacement(0, G4ThreeVector(-22.875 * mm, -39.621 * mm, -36.5027 * mm),
    cagecolumn_log, "cagecolumn", WorldLogVol, false, 0);
cagecolumn6_phys = new G4PVPlacement(0, G4ThreeVector(-22.875 * mm, 39.621 * mm, -36.5027 * mm),
    cagecolumn_log, "cagecolumn", WorldLogVol, false, 0);

// --- Supporting Columns (Empty) ---
G4Tubs* emptycagecolumn = new G4Tubs("cagecolumn", 1.25 * mm, 3 * mm, 0.5 * hightOfcagecolumn, 0 * deg, 360 * deg);
G4LogicalVolume* emptycagecolumn_log = new G4LogicalVolume(emptycagecolumn, Cu, "emptycagecolumn");
emptycagecolumn_phys = new G4PVPlacement(0, G4ThreeVector(22.875 * mm, 0, -36.5027 * mm),
    emptycagecolumn_log, "emptycagecolumn", WorldLogVol, false, 0);
emptycagecolumn2_phys = new G4PVPlacement(0, G4ThreeVector(-11.4375 * mm, -19.8103311 * mm, -36.5027 * mm),
    emptycagecolumn_log, "emptycagecolumn", WorldLogVol, false, 0);
emptycagecolumn3_phys = new G4PVPlacement(0, G4ThreeVector(-11.4375 * mm, 19.810331 * mm, -36.5027 * mm),
    emptycagecolumn_log, "emptycagecolumn", WorldLogVol, false, 0);

// --- Cage Walls ---
// Define the wall thicknesses.
G4double cagewall_x = 1 * mm;
G4double cagewall_y = 32.62 * mm;
G4double cagewall_z = 65 * mm;
G4Box* cagewall_box = new G4Box("cagewall_box", 0.5 * cagewall_x, 0.5 * cagewall_y, 0.5 * cagewall_z);
cagewall_log = new G4LogicalVolume(cagewall_box, Cu, "cagewall");
cagewall_phys = new G4PVPlacement(
    0,
    G4ThreeVector(22.875 * mm, 19.3103311 * mm, -36.5027 * mm),
    cagewall_log, "cagewall", WorldLogVol, false, 0);
cagewall2_phys = new G4PVPlacement(
    0,
    G4ThreeVector(22.875 * mm, -19.3103311 * mm, -36.5027 * mm),
    cagewall_log, "cagewall", WorldLogVol, false, 0);

// Additional walls with rotations.
G4RotationMatrix wallrotm;
wallrotm.rotateZ(-60 * deg);
G4ThreeVector wallposition3(5.2857373 * mm, 29.4654967 * mm, -36.5027 * mm);
cagewall3_phys = new G4PVPlacement(G4Transform3D(wallrotm, wallposition3), cagewall_log, "cagewall", WorldLogVol, true, 0);
G4ThreeVector wallposition4(-28.1607373 * mm, 10.1551656 * mm, -36.5027 * mm);
cagewall4_phys = new G4PVPlacement(G4Transform3D(wallrotm, wallposition4), cagewall_log, "cagewall", WorldLogVol, true, 0);
wallrotm.rotateZ(120 * deg);
G4ThreeVector wallposition5(-28.1607373 * mm, -10.1551656 * mm, -36.5027 * mm);
cagewall5_phys = new G4PVPlacement(G4Transform3D(wallrotm, wallposition5), cagewall_log, "cagewall", WorldLogVol, true, 0);
G4ThreeVector wallposition6(5.2857373 * mm, -29.4654967 * mm, -36.5027 * mm);
cagewall6_phys = new G4PVPlacement(G4Transform3D(wallrotm, wallposition6), cagewall_log, "cagewall", WorldLogVol, true, 0);

// --- Mini Walls ---
// Mini cage walls.
G4double minicagewall_x = 15.875 * mm;
G4double minicagewall_y = 1 * mm;
G4Box* minicagewall_box = new G4Box("minicagewall_box", 0.5 * minicagewall_x, 0.5 * minicagewall_y, 0.5 * cagewall_z);
minicagewall_log = new G4LogicalVolume(minicagewall_box, Cu, "minicagewall");
minicagewall_phys = new G4PVPlacement(
    0,
    G4ThreeVector(33.8125 * mm, 0, -36.5027 * mm),
    minicagewall_log, "minicagewall", WorldLogVol, false, 0);
G4RotationMatrix wallrotm2;
wallrotm2.rotateZ(-60 * deg);
G4ThreeVector miniwallposition2(-16.90625 * mm, 29.282484 * mm, -36.5027 * mm);
minicagewall2_phys = new G4PVPlacement(G4Transform3D(wallrotm2, miniwallposition2), minicagewall_log, "minicagewall", WorldLogVol, true, 0);
wallrotm2.rotateZ(-60 * deg);
G4ThreeVector miniwallposition3(-16.90625 * mm, -29.282484 * mm, -36.5027 * mm);
minicagewall3_phys = new G4PVPlacement(G4Transform3D(wallrotm2, miniwallposition3), minicagewall_log, "minicagewall", WorldLogVol, true, 0);

// --- External Walls ---
// Define external cage walls.
G4double extcagewall_x = 1.85 * mm;
G4double extcagewall_y = 37.75 * mm;
G4double extcagewall_z = 75 * mm;
G4Box* extcagewall_box = new G4Box("extcagewall_box", 0.5 * extcagewall_x, 0.5 * extcagewall_y, 0.5 * extcagewall_z);
extcagewall_log = new G4LogicalVolume(extcagewall_box, Cu, "extcagewall");
G4RotationMatrix wallrotm3;
wallrotm3.rotateZ(-30 * deg);
G4ThreeVector extwallposition(-35.0724512 * mm, 20.2490891 * mm, -41.5027 * mm);
extcagewall_phys = new G4PVPlacement(G4Transform3D(wallrotm3, extwallposition), extcagewall_log, "extcagewall", WorldLogVol, true, 0);
G4ThreeVector extwallposition2(35.0724512 * mm, -20.2490891 * mm, -41.5027 * mm);
extcagewall2_phys = new G4PVPlacement(G4Transform3D(wallrotm3, extwallposition2), extcagewall_log, "extcagewall", WorldLogVol, true, 0);

// --- External Boards ---
// Define external boards.
G4double extboard_x = 0.5 * mm;
G4double extboard_y = 36.5 * mm;
G4double extboard_z = 64.5 * mm;
G4Box* extboard_box = new G4Box("extboard_box", 0.5 * extboard_x, 0.5 * extboard_y, 0.5 * extboard_z);
extboard_log = new G4LogicalVolume(extboard_box, Si, "board");
G4ThreeVector extboardposition(37.932 * mm, -21.9 * mm, -36.253 * mm);
extboard_phys = new G4PVPlacement(G4Transform3D(wallrotm3, extboardposition), extboard_log, "extboard", WorldLogVol, true, 0);
G4ThreeVector extboardposition2(-37.932 * mm, 21.9 * mm, -36.253 * mm);
extboard2_phys = new G4PVPlacement(G4Transform3D(wallrotm3, extboardposition2), extboard_log, "extboard", WorldLogVol, true, 0);


//-------------------------------------------------------------------------------------------------
//---------------------------------------   Cage Funnel   -----------------------------------------
//-------------------------------------------------------------------------------------------------
/*
  The cage funnel is built from three pieces.
  - Piece ONE: a conical section.
  - Piece TWO: an extruded polyhedra with a subtracted cylindrical hole.
  - Piece THREE: a simple cylindrical tube.
*/
// ---- PIECE ONE ----
G4double ONEinnerUPradius = 5.5 * mm;
G4double ONEinnerDOWNradius = 20.3418 * mm;
G4double ONEthick = 2.5332 * mm;
G4double ONEheight = 18.5505 * mm;
G4Cons* ONE = new G4Cons("ONE", ONEinnerUPradius, ONEinnerUPradius + ONEthick,
                         ONEinnerDOWNradius, ONEinnerDOWNradius + ONEthick,
                         0.5 * ONEheight, 0 * deg, 360 * deg);
G4LogicalVolume* ONE_log = new G4LogicalVolume(ONE, Cu, "ONE");
ONE_phys = new G4PVPlacement(
    0,
    G4ThreeVector(0., 0., -78.3 * mm),
    ONE_log, "ONE", WorldLogVol, false, 0);

// ---- PIECE TWO ----
G4double TWO_thickness = 21.45 * mm;  // thickness
G4String TWOName = "TWO";
G4double TWOzPlane[2] = { -0.5 * TWO_thickness, 0.5 * TWO_thickness };
G4double TWOrInner[2] = { 0 * mm, 0 * mm };  // inner radii (apothem)
G4double TWOrOuter[2] = { 6.4952 * mm, 6.4952 * mm };

G4Polyhedra* TWO_hex = new G4Polyhedra(TWOName,
    phiStart,
    phiTotal,
    numSide,
    numZPlanes,
    TWOzPlane,
    TWOrInner,
    TWOrOuter);
// Define a hole for PIECE TWO.
G4Tubs* TWOhole = new G4Tubs("TWOhole", 0 * mm, 5 * mm, 0.5 * 16.45001 * mm, 0 * deg, 360 * deg);
G4SubtractionSolid* TWOsubtraction = new G4SubtractionSolid("TWO", TWO_hex, TWOhole, 0, G4ThreeVector(0, 0, 2.5 * mm));
TWO_log = new G4LogicalVolume(TWOsubtraction, Cu, "grid2piece");
G4double TWOPos_x = XifuPos_x;
G4double TWOPos_y = XifuPos_y;
G4double TWOPos_z = -98.4 * mm;
TWO_phys = new G4PVPlacement(0, G4ThreeVector(TWOPos_x, TWOPos_y, TWOPos_z), TWO_log, "TWO", WorldLogVol, false, 0);

// ---- PIECE THREE ----
G4Tubs* THREE = new G4Tubs("THREE", 0 * mm, 2 * mm, 0.5 * 46.5 * mm, 0 * deg, 360 * deg);
THREE_log = new G4LogicalVolume(THREE, Cu, "THREE");
G4double THREE_x = XifuPos_x;
G4double THREE_y = XifuPos_y;
G4double THREE_z = -132.4 * mm;
THREE_phys = new G4PVPlacement(0, G4ThreeVector(THREE_x, THREE_y, THREE_z), THREE_log, "THREE", WorldLogVol, false, 0);



//----------------------------------------------------------------------------------------------------
//-----------------------------  GDML geometry reconverted in CGS  -----------------------------------
//----------------------------------------------------------------------------------------------------

// ----------------------------
// 50K Tube (Original)
// ----------------------------

// Define tube dimensions
G4double rMinTube    = 470 * mm;
G4double rMaxTube    = 473 * mm;
G4double halfHeightTube = (804.68 * mm) / 2.0;
G4double startAngleTube  = 0.0 * deg;
G4double spanningAngleTube = 360.0 * deg;

// Create tube solid
G4Tubs* solidTube = new G4Tubs("50K_Tube", rMinTube, rMaxTube, halfHeightTube, startAngleTube, spanningAngleTube);

// Create logical volume
G4LogicalVolume* Tube50K_log = new G4LogicalVolume(solidTube, Al, "50K_Tube_LV");

// Define placement position
G4ThreeVector positionTube(0, 0, -140 * mm);

// Place the tube in the world volume
new G4PVPlacement(0, positionTube, Tube50K_log, "50K_Tube_PV", WorldLogVol, false, 0, true);


// ----------------------------
// Shared variables for Tube Cover & Base
// ----------------------------

G4double rMaxCoverBase       = rMinTube;
G4double halfHeightCoverBase = (5.83 * mm) / 2.0;
G4double startAngleCoverBase = startAngleTube;
G4double spanningAngleCoverBase = spanningAngleTube;


// ----------------------------
// 50K Tube Cover
// ----------------------------

G4double rMinCover = 86 * mm;
G4Tubs* solidTubeCover = new G4Tubs("50K_Tube_Cover",
                                    rMinCover,
                                    rMaxCoverBase,
                                    halfHeightCoverBase,
                                    startAngleCoverBase,
                                    spanningAngleCoverBase);
G4LogicalVolume* Tube50KCover_log = new G4LogicalVolume(solidTubeCover, Al, "50K_Tube_Cover_LV");
G4ThreeVector positionCover(0, 0, 267.51 * mm);
new G4PVPlacement(0, positionCover, Tube50KCover_log, "50K_Tube_Cover_PV", WorldLogVol, false, 0, true);


// ----------------------------
// 50K Tube Base
// ----------------------------

G4double rMinBase = 0 * mm;
G4Tubs* solidTubeBase = new G4Tubs("50K_Tube_Base",
                                   rMinBase,
                                   rMaxCoverBase,
                                   halfHeightCoverBase,
                                   startAngleCoverBase,
                                   spanningAngleCoverBase);
G4LogicalVolume* Tube50KBase_log = new G4LogicalVolume(solidTubeBase, Al, "50K_Tube_Base_LV");
G4ThreeVector positionBase(0, 0, -540 * mm);
new G4PVPlacement(0, positionBase, Tube50KBase_log, "50K_Tube_Base_PV", WorldLogVol, false, 0, true);


// ----------------------------
// 20K Tube
// ----------------------------

// Define tube dimensions
G4double rMinTube20K    = 348 * mm;
G4double rMaxTube20K    = 349 * mm;
G4double halfHeightTube20K = (758.1 * mm) / 2.0;
G4double startAngleTube20K  = 0.0 * deg;
G4double spanningAngleTube20K = 360.0 * deg;

// Create tube solid
G4Tubs* solidTube20K = new G4Tubs("20K_Tube", rMinTube20K, rMaxTube20K, halfHeightTube20K, startAngleTube20K, spanningAngleTube20K);

// Create logical volume
G4LogicalVolume* Tube20K_log = new G4LogicalVolume(solidTube20K, Al, "20K_Tube_LV");

// Define placement position
G4ThreeVector positionTube20K(0, 0, -140.95 * mm);

// Place the tube in the world volume
new G4PVPlacement(0, positionTube20K, Tube20K_log, "20K_Tube_PV", WorldLogVol, false, 0, true);


// ----------------------------
// Shared variables for Tube Cover & Base
// ----------------------------

G4double rMaxCoverBase20K       = rMinTube20K;
G4double halfHeightCoverBase20K = (1.0 * mm) / 2.0;
G4double startAngleCoverBase20K = startAngleTube20K;
G4double spanningAngleCoverBase20K = spanningAngleTube20K;


// ----------------------------
// 20K Tube Cover
// ----------------------------

G4double rMinCover20K = 80 * mm;
G4Tubs* solidTubeCover20K = new G4Tubs("20K_Tube_Cover",
                                      rMinCover20K,
                                      rMaxCoverBase20K,
                                      halfHeightCoverBase20K,
                                      startAngleCoverBase20K,
                                      spanningAngleCoverBase20K);
G4LogicalVolume* Tube20KCover_log = new G4LogicalVolume(solidTubeCover20K, Al, "20K_Tube_Cover_LV");
G4ThreeVector positionCover20K(0, 0, 237.6 * mm);
new G4PVPlacement(0, positionCover20K, Tube20KCover_log, "20K_Tube_Cover_PV", WorldLogVol, false, 0, true);


// ----------------------------
// 20K Tube Base
// ----------------------------

G4double rMinBase20K = 0 * mm;
G4Tubs* solidTubeBase20K = new G4Tubs("20K_Tube_Base",
                                     rMinBase20K,
                                     rMaxCoverBase20K,
                                     halfHeightCoverBase20K,
                                     startAngleCoverBase20K,
                                     spanningAngleCoverBase20K);
G4LogicalVolume* Tube20KBase_log = new G4LogicalVolume(solidTubeBase20K, Al, "20K_Tube_Base_LV");
G4ThreeVector positionBase20K(0, 0, -519.5 * mm);
new G4PVPlacement(0, positionBase20K, Tube20KBase_log, "20K_Tube_Base_PV", WorldLogVol, false, 0, true);


// ----------------------------
// 4K Backside Tube
// ----------------------------

// Define tube dimensions
G4double rMinTube4K    = 190 * mm;
G4double rMaxTube4K    = 191 * mm;
G4double halfHeightTube4K = (224 * mm) / 2.0;
G4double startAngleTube4K  = 0.0 * deg;
G4double spanningAngleTube4K = 360.0 * deg;

// Create tube solid
G4Tubs* solidTube4K = new G4Tubs("4K_Backside_Tube", rMinTube4K, rMaxTube4K, halfHeightTube4K, startAngleTube4K, spanningAngleTube4K);

// Create logical volume
G4LogicalVolume* Tube4K_log = new G4LogicalVolume(solidTube4K, Al, "4K_Backside_Tube_LV");

// Define placement position
G4ThreeVector positionTube4K(0, 0, -370.5 * mm);

// Place the tube in the world volume
new G4PVPlacement(0, positionTube4K, Tube4K_log, "4K_Backside_Tube_PV", WorldLogVol, false, 0, true);


// ----------------------------
// 4K Tube Frontside Cover Piece 1
// ----------------------------
G4Tubs* solidCoverPiece1 = new G4Tubs("4K_Tube_Frontside_Cover1", 236.5 * mm, 237.5 * mm, (30 * mm) / 2.0, 0.0 * deg, 360.0 * deg);
G4LogicalVolume* CoverPiece1_log = new G4LogicalVolume(solidCoverPiece1, Al, "4K_Tube_Frontside_Cover1_LV");
new G4PVPlacement(0, G4ThreeVector(0, 0, -181.5 * mm), CoverPiece1_log, "4K_Tube_Frontside_Cover1_PV", WorldLogVol, false, 0, true);

// ----------------------------
// 4K Cone Frontside Cover Piece 2
// ----------------------------
G4Cons* solidCoverPiece2 = new G4Cons("4K_Cone_Frontside_Cover2", 236.5 * mm, 237.5 * mm, 171.45 * mm, 172.45 * mm, (369 * mm) / 2.0, 0.0 * deg, 360.0 * deg);
G4LogicalVolume* CoverPiece2_log = new G4LogicalVolume(solidCoverPiece2, Al, "4K_Cone_Frontside_Cover2_LV");
new G4PVPlacement(0, G4ThreeVector(0, 0, 18 * mm), CoverPiece2_log, "4K_Cone_Frontside_Cover2_PV", WorldLogVol, false, 0, true);

// ----------------------------
// 4K Tube Frontside Cover Piece 3
// ----------------------------
G4Tubs* solidCoverPiece3 = new G4Tubs("4K_Tube_Frontside_Cover3", 30 * mm, 171.45 * mm, (1 * mm) / 2.0, 0.0 * deg, 360.0 * deg);
G4LogicalVolume* CoverPiece3_log = new G4LogicalVolume(solidCoverPiece3, Al, "4K_Tube_Frontside_Cover3_LV");
new G4PVPlacement(0, G4ThreeVector(0, 0, 202 * mm), CoverPiece3_log, "4K_Tube_Frontside_Cover3_PV", WorldLogVol, false, 0, true);



// ----------------------------
// 4K Tube Baseplate Piece 1
// ----------------------------
G4Tubs* solidBaseplate1 = new G4Tubs("4K_Tube_Baseplate1", 109.5 * mm, 250 * mm, (8 * mm) / 2.0, 0.0 * deg, 360.0 * deg);
G4LogicalVolume* Baseplate1_log = new G4LogicalVolume(solidBaseplate1, Al, "4K_Tube_Baseplate1_LV");
new G4PVPlacement(0, G4ThreeVector(0, 0, -227.5 * mm), Baseplate1_log, "4K_Tube_Baseplate1_PV", WorldLogVol, false, 0, true);

// ----------------------------
// 4K Tube Baseplate Piece 2
// ----------------------------
G4Tubs* solidBaseplate2 = new G4Tubs("4K_Tube_Baseplate2", 236.5 * mm, 250 * mm, (27 * mm) / 2.0, 0.0 * deg, 360.0 * deg);
G4LogicalVolume* Baseplate2_log = new G4LogicalVolume(solidBaseplate2, Al, "4K_Tube_Baseplate2_LV");
new G4PVPlacement(0, G4ThreeVector(0, 0, -210 * mm), Baseplate2_log, "4K_Tube_Baseplate2_PV", WorldLogVol, false, 0, true);

// ----------------------------
// 4K Tube Baseplate Piece 3
// ----------------------------
G4Tubs* solidBaseplate3 = new G4Tubs("4K_Tube_Baseplate3", 191 * mm, 203.5 * mm, (27 * mm) / 2.0, 0.0 * deg, 360.0 * deg);
G4LogicalVolume* Baseplate3_log = new G4LogicalVolume(solidBaseplate3, Al, "4K_Tube_Baseplate3_LV");
new G4PVPlacement(0, G4ThreeVector(0, 0, -245 * mm), Baseplate3_log, "4K_Tube_Baseplate3_PV", WorldLogVol, false, 0, true);


// ----------------------------
// Rev02 Baseplate Piece 1
// ----------------------------
G4Tubs* solidRev02Baseplate1 = new G4Tubs("Rev02_Baseplate1", 82 * mm, 86 * mm, (109 * mm) / 2.0, 0.0 * deg, 360.0 * deg);
G4LogicalVolume* Rev02Baseplate1_log = new G4LogicalVolume(solidRev02Baseplate1, Al, "Rev02_Baseplate1_LV");
new G4PVPlacement(0, G4ThreeVector(0, 0, 315.04 * mm), Rev02Baseplate1_log, "Rev02_Baseplate1_PV", WorldLogVol, false, 0, true);

// ----------------------------
// Rev02 Baseplate Piece 2
// ----------------------------
G4Tubs* solidRev02Baseplate2 = new G4Tubs("Rev02_Baseplate2", 86 * mm, 159 * mm, (5 * mm) / 2.0, 0.0 * deg, 360.0 * deg);
G4LogicalVolume* Rev02Baseplate2_log = new G4LogicalVolume(solidRev02Baseplate2, Al, "Rev02_Baseplate2_LV");
new G4PVPlacement(0, G4ThreeVector(0, 0, 367.04 * mm), Rev02Baseplate2_log, "Rev02_Baseplate2_PV", WorldLogVol, false, 0, true);

// ----------------------------
// Baffle50K Piece 1
// ----------------------------
G4Tubs* solidBaffle50K1 = new G4Tubs("Baffle50K_Piece1", 159 * mm, 160 * mm, (213 * mm) / 2.0, 0.0 * deg, 360.0 * deg);
G4LogicalVolume* Baffle50K1_log = new G4LogicalVolume(solidBaffle50K1, Al, "Baffle50K_Piece1_LV");
new G4PVPlacement(0, G4ThreeVector(0, 0, 461.54 * mm), Baffle50K1_log, "Baffle50K_Piece1_PV", WorldLogVol, false, 0, true);

// ----------------------------
// Baffle50K Piece 2 (shared with Pieces 3, 4, 5)
// ----------------------------
G4Tubs* solidBaffle50K2 = new G4Tubs("Baffle50K_Piece2", 90 * mm, 159 * mm, (1 * mm) / 2.0, 0.0 * deg, 360.0 * deg);
G4LogicalVolume* Baffle50K2_log = new G4LogicalVolume(solidBaffle50K2, Al, "Baffle50K_Piece2_LV");
new G4PVPlacement(0, G4ThreeVector(0, 0, 567.54 * mm), Baffle50K2_log, "Baffle50K_Piece2_PV", WorldLogVol, false, 0, true);
new G4PVPlacement(0, G4ThreeVector(0, 0, 522.54 * mm), Baffle50K2_log, "Baffle50K_Piece3_PV", WorldLogVol, false, 0, true);
new G4PVPlacement(0, G4ThreeVector(0, 0, 472.54 * mm), Baffle50K2_log, "Baffle50K_Piece4_PV", WorldLogVol, false, 0, true);
new G4PVPlacement(0, G4ThreeVector(0, 0, 422.54 * mm), Baffle50K2_log, "Baffle50K_Piece5_PV", WorldLogVol, false, 0, true);

// ----------------------------
// NbShield Piece 1
// ----------------------------
G4Cons* solidNbShield1 = new G4Cons("NbShield_Piece1", 51.5 * mm, 51 * mm, 16.28 * mm, 16.35 * mm, (34.41 * mm) / 2.0, 0.0 * deg, 360.0 * deg);
G4LogicalVolume* NbShield1_log = new G4LogicalVolume(solidNbShield1, Nb, "NbShield_Piece1_LV");
new G4PVPlacement(0, G4ThreeVector(0, 0, 85.89-34.34-25.5571 * mm), NbShield1_log, "NbShield_Piece1_PV", WorldLogVol, false, 0, true);


// ----------------------------
// NbShield Piece 2 (Tube with 3 holes)
// ----------------------------
/*
// Create the base cylindrical tube for NbShield Piece 2
G4Tubs* solidNbShield2 = new G4Tubs("NbShield_Piece2", 51 * mm, 51.5 * mm, (68.69 * mm) / 2.0, 0.0 * deg, 360.0 * deg);
G4VSolid* solidNbShield2WithHoles = solidNbShield2;

// Compute the radius of the circular holes equivalent in area to the elliptical holes
G4double a = 25 * mm;
G4double b = 39.46 * mm;
G4double holeRadius = std::sqrt((a * b) / CLHEP::pi);

// Define the circular holes to be subtracted from the tube
G4Tubs* hole = new G4Tubs("NbShield_Hole", 0, holeRadius, 1*cm, 0.0 * deg, 360.0 * deg);

// Define the positions of the three holes, rotated by 120° around Z-axis
G4ThreeVector hole1Position = G4ThreeVector(50 * mm, 0 * mm, 6.63 * mm);
G4ThreeVector hole2Position = G4ThreeVector(50 * cos(120 * deg) * mm, 50 * sin(120 * deg) * mm, 6.63 * mm);
G4ThreeVector hole3Position = G4ThreeVector(50 * cos(-120 * deg) * mm, 50 * sin(-120 * deg) * mm, 6.63 * mm);

// Define rotation matrices for each hole to ensure independent transformations
G4RotationMatrix* holeRotation1 = new G4RotationMatrix();
holeRotation1->rotateX(90 * deg);
holeRotation1->rotateY(90 * deg);

G4RotationMatrix* holeRotation2 = new G4RotationMatrix();
holeRotation2->rotateX(90 * deg);
holeRotation2->rotateY(210 * deg); //90+120

G4RotationMatrix* holeRotation3 = new G4RotationMatrix();
holeRotation3->rotateX(90 * deg);
holeRotation3->rotateY(-30 * deg);//90-120


// Subtract each hole using its respective rotation matrix
G4SubtractionSolid* solidNbShield2_sub = new G4SubtractionSolid("solidNbShield2_sub", solidNbShield2, hole, holeRotation1, hole1Position);
G4SubtractionSolid* solidNbShield2_sub2 = new G4SubtractionSolid("solidNbShield2_sub2", solidNbShield2_sub, hole, holeRotation2, hole2Position);
G4SubtractionSolid* solidNbShield2_sub3 = new G4SubtractionSolid("solidNbShield2_sub3", solidNbShield2_sub2, hole, holeRotation3, hole3Position);

// Create the logical volume from the final subtracted shape
G4LogicalVolume* NbShield2_log = new G4LogicalVolume(solidNbShield2_sub3, Nb, "NbShield_Piece2_LV");

// Place the volume in the world
new G4PVPlacement(0, G4ThreeVector(0, 0, -25.5571 * mm), NbShield2_log, "NbShield_Piece2_PV", WorldLogVol, false, 0, true);


//added side 250 um PEEK

// Create PEEK solid
G4Tubs* solidPEEK = new G4Tubs("PEEK_Coating", 50.74 * mm, 50.99 * mm, (68.69 * mm) / 2.0, 0.0 * deg, 360.0 * deg);

// Subtract the same holes from the PEEK coating
G4SubtractionSolid* solidPEEK_sub = new G4SubtractionSolid("solidPEEK_sub", solidPEEK, hole, holeRotation1, hole1Position);
G4SubtractionSolid* solidPEEK_sub2 = new G4SubtractionSolid("solidPEEK_sub2", solidPEEK_sub, hole, holeRotation2, hole2Position);
G4SubtractionSolid* solidPEEK_sub3 = new G4SubtractionSolid("solidPEEK_sub3", solidPEEK_sub2, hole, holeRotation3, hole3Position);

// Create logical volume for PEEK Coating
G4LogicalVolume* PEEK_log = new G4LogicalVolume(solidPEEK_sub3, PEEK, "PEEK_Coating_LV");

// Place the PEEK coating inside the NbShield
new G4PVPlacement(0, G4ThreeVector(0, 0, -25.5571 * mm), PEEK_log, "PEEK_Coating_PV", WorldLogVol, false, 0, true);
*/

// no holes version

// Create the base cylindrical tube for NbShield Piece 2
G4Tubs* solidNbShield2 = new G4Tubs("NbShield_Piece2", 51 * mm, 51.5 * mm, (68.69 * mm) / 2.0, 0.0 * deg, 360.0 * deg);

// Create the logical volume from the shape
G4LogicalVolume* NbShield2_log = new G4LogicalVolume(solidNbShield2, Nb, "NbShield_Piece2_LV");

// Place the volume in the world
new G4PVPlacement(0, G4ThreeVector(0, 0, -25.5571 * mm), NbShield2_log, "NbShield_Piece2_PV", WorldLogVol, false, 0, true);


//added side 250 um PEEK

// Create PEEK solid
G4Tubs* solidPEEK = new G4Tubs("PEEK_Coating", 50.74 * mm, 50.99 * mm, (68.69 * mm) / 2.0, 0.0 * deg, 360.0 * deg);

// Create logical volume for PEEK Coating
G4LogicalVolume* PEEK_log = new G4LogicalVolume(solidPEEK, PEEK, "PEEK_Coating_LV");

// Place the PEEK coating inside the NbShield
new G4PVPlacement(0, G4ThreeVector(0, 0, -25.5571 * mm), PEEK_log, "PEEK_Coating_PV", WorldLogVol, false, 0, true);



// ----------------------------
// FilterFlange
// ----------------------------
G4Tubs* solidFilterFlange = new G4Tubs("FilterFlange", 13.11 * mm, 15.9 * mm, (4 * mm) / 2.0, 0.0 * deg, 360.0 * deg);
G4LogicalVolume* FilterFlange_log = new G4LogicalVolume(solidFilterFlange, Al, "FilterFlange_LV");
new G4PVPlacement(0, G4ThreeVector(0, 0, 78.4-34.34-25.5571 * mm), FilterFlange_log, "FilterFlange_PV", WorldLogVol, false, 0, true);

// ----------------------------
// FilterHolder
// ----------------------------
G4Tubs* solidFilterHolder = new G4Tubs("FilterHolder", 13.11 * mm, 15.9 * mm, (2 * mm) / 2.0, 0.0 * deg, 360.0 * deg);
G4LogicalVolume* FilterHolder_log = new G4LogicalVolume(solidFilterHolder, Al, "FilterHolder_LV");
new G4PVPlacement(0, G4ThreeVector(0, 0, 75.4-34.34-25.5571 * mm), FilterHolder_log, "FilterHolder_PV", WorldLogVol, false, 0, true);

// ----------------------------
// PEEKlowShield Pieces
// ----------------------------

//THICKNESS CHANGED TO 2 MM
G4Tubs* solidPEEKlowShield1 = new G4Tubs("PEEKlowShield_Piece1", 11.5 * mm, 13.5 * mm, (2.8 * mm) / 2.0, 0.0 * deg, 360.0 * deg);
G4LogicalVolume* PEEKlowShield1_log = new G4LogicalVolume(solidPEEKlowShield1, PEEK, "PEEKlowShield_Piece1_LV");
new G4PVPlacement(0, G4ThreeVector(0, 0, (73 - 34.34 - 25.5571) * mm), PEEKlowShield1_log, "PEEKlowShield_Piece1_PV", WorldLogVol, false, 0, true);

G4Cons* solidPEEKlowShield2 = new G4Cons("PEEKlowShield_Piece2", 48.5 * mm, 50.5 * mm, 11.5 * mm, 13.5 * mm, (6 * mm) / 2.0, 0.0 * deg, 360.0 * deg);
G4LogicalVolume* PEEKlowShield2_log = new G4LogicalVolume(solidPEEKlowShield2, PEEK, "PEEKlowShield_Piece2_LV");
new G4PVPlacement(0, G4ThreeVector(0, 0, (68.6 - 34.34 - 25.5571) * mm), PEEKlowShield2_log, "PEEKlowShield_Piece2_PV", WorldLogVol, false, 0, true);

G4Tubs* solidPEEKlowShield3 = new G4Tubs("PEEKlowShield_Piece3", 48.5 * mm, 50.5 * mm, (6 * mm) / 2.0, 0.0 * deg, 360.0 * deg);
G4LogicalVolume* PEEKlowShield3_log = new G4LogicalVolume(solidPEEKlowShield3, PEEK, "PEEKlowShield_Piece3_LV");
new G4PVPlacement(0, G4ThreeVector(0, 0, (62.6 - 34.34 - 25.5571)), PEEKlowShield3_log, "PEEKlowShield_Piece3_PV", WorldLogVol, false, 0, true);


//------------------------------------------------------------------------------------------------------
//-------------------------------  Legs  -------------------------------------------------------------
//------------------------------------------------------------------------------------------------------
// Define the leg as a cylindrical tube (G4Tubs)
G4Tubs* leg = new G4Tubs("leg", 21.6078 * mm, 44.9123 * mm, 0.5 * 408.2433 * mm, 0 * deg, 360 * deg);
G4LogicalVolume* leg_log = new G4LogicalVolume(leg, Al, "leg");

// Place multiple legs at specified positions
leg_phys = new G4PVPlacement(
    0,
    G4ThreeVector(407.823 * mm, 378.368 * mm, 343.648 -870 + 615* mm),
    leg_log, "leg", WorldLogVol, false, 0);

leg_phys = new G4PVPlacement(
    0,
    G4ThreeVector(531.686 * mm, 163.909 * mm, 343.648  -870+ 615* mm),
    leg_log, "leg", WorldLogVol, false, 0);

leg_phys = new G4PVPlacement(
    0,
    G4ThreeVector(378.368 * mm, -407.823 * mm, 343.648  -870+ 615* mm),
    leg_log, "leg", WorldLogVol, false, 0);

leg_phys = new G4PVPlacement(
    0,
    G4ThreeVector(163.909 * mm, -531.686 * mm, 343.648  -870+ 615* mm),
    leg_log, "leg", WorldLogVol, false, 0);

leg_phys = new G4PVPlacement(
    0,
    G4ThreeVector(-407.823 * mm, -378.368 * mm, 343.648  -870+ 615* mm),
    leg_log, "leg", WorldLogVol, false, 0);

leg_phys = new G4PVPlacement(
    0,
    G4ThreeVector(-531.686 * mm, -163.909 * mm, 343.648  -870+ 615* mm),
    leg_log, "leg", WorldLogVol, false, 0);

leg_phys = new G4PVPlacement(
    0,
    G4ThreeVector(-163.909 * mm, 531.686 * mm, 343.648  -870+ 615* mm),
    leg_log, "leg", WorldLogVol, false, 0);

    



//------------------------------------------------------------------------------------------------------
//---------------------------------------- Vgrooves ----------------------------------------------------
//------------------------------------------------------------------------------------------------------

// Placement
G4ThreeVector placePlate( -2.22601647*mm, 
    -29.7760171*mm, 
     564.690172*mm );
     
//-------------------- First Vgroove ----------------------

// Define the 2D polygon for the trapezoid
std::vector<G4TwoVector> polygon;
polygon.reserve(4);

// Top-left corner
polygon.push_back(G4TwoVector(-1189.5*mm, +938.5*mm)); // 1877/2 = 938.5
// Top-right corner
polygon.push_back(G4TwoVector(+1189.5*mm, +938.5*mm));
// Bottom-right corner
polygon.push_back(G4TwoVector(+1384.15*mm, -938.5*mm));
// Bottom-left corner
polygon.push_back(G4TwoVector(-1384.15*mm, -938.5*mm));

// Create the trapezoid as an extruded solid
G4double halfThickness = 0.48*mm / 2.0;  // = 0.24 mm
G4ExtrudedSolid* trapezoidSolid =
    new G4ExtrudedSolid("TrapezoidSolid",
                        polygon,
                        halfThickness,
                        G4TwoVector(0,0), 1.0,
                        G4TwoVector(0,0), 1.0);

// Create the cylindrical hole as a G4Tubs
G4double VG1holeRadius   = 160.0*mm;
G4double holeHalfZ    = halfThickness+1*mm;  // matches trapezoid thickness
//G4ThreeVector holePosition(2.22601647*mm, 29.7760171*mm-5*cm, 0.0); 
G4ThreeVector holePosition(
    -placePlate.x(), 
    -placePlate.y(), 
    0.0
);
G4Tubs* holeSolid =
    new G4Tubs("HoleSolid", 
               0.0, VG1holeRadius, 
               holeHalfZ, 
               0.*deg, 360.*deg);

// Subtract the hole from the trapezoid
G4SubtractionSolid* finalPlateSolid =
    new G4SubtractionSolid("PlateWithHole",
                           trapezoidSolid,
                           holeSolid,
                           0,                // no rotation
                           holePosition); //  hole is centered

// Build a logical volume
auto material = G4NistManager::Instance()->FindOrBuildMaterial("G4_Al"); // or any material
G4LogicalVolume* VG1_pz1_out_LV =
    new G4LogicalVolume(finalPlateSolid, material, "VG1_out");

// give it a visible attribute
VG1_pz1_out_LV->SetVisAttributes(G4VisAttributes(G4Colour(0.0,0.5,0.8)));  // for example

// Place it 
new G4PVPlacement(nullptr,                 // rotation
                  placePlate,          // translation
                  VG1_pz1_out_LV,        // the logical volume
                  "VG1_pz1_out",            // name
                  WorldLogVol,             // mother volume
                  false,               // no boolean operation here
                  0,                   // copy number
                  true);               // check overlaps


//////////////////////////////////////////////////////////////////////////////

// Half-dimensions for the second piece
G4double VG1_pz2_HalfWidthNegY = 2769.3*mm / 2.0;  
G4double VG1_pz2_HalfWidthPosY = 1460.0*mm / 2.0;  
G4double VG1_pz2_HalfHeight    = 2706.0*mm / 2.0;   
G4double VG1_pz2_HalfThickness = 0.48*mm / 2.0;      


/*
dx1 Half-length along x at the surface positioned at -dz
dx2 >Half-length along x at the surface positioned at +dz
dy1 Half-length along y at the surface positioned at -dz
dy2 >Half-length along y at the surface positioned at +dz
dz Half-length along z axis
*/


// Corrected call using the 5-argument constructor:
G4Trd* solidVG1_pz2_Trd = new G4Trd("VG1_pz2_",
                                     VG1_pz2_HalfWidthPosY,  // pdx1
                                     VG1_pz2_HalfWidthNegY,  // pdx2
                                     VG1_pz2_HalfThickness,     // pdy1
                                     VG1_pz2_HalfThickness,     // pdy2
                                     VG1_pz2_HalfHeight); // pdz

// Create logical volume
G4LogicalVolume* logicVG1_pz2_Solid =
    new G4LogicalVolume(solidVG1_pz2_Trd, material, "VG1_pz2_SolidLV");

// Place it, for example, at the same centroid or a new one:
G4ThreeVector VG1_pz2_Pos(-2.189*mm, -944.22-24-0.33*mm, -648.54-140+0.48*mm);

G4RotationMatrix* rot = new G4RotationMatrix();
//rot->rotateX(90 * deg);

new G4PVPlacement(rot,            // no rotation
                  VG1_pz2_Pos,            // translation
                  logicVG1_pz2_Solid,     // logical volume
                  "VG1_pz2_SolidPV",      // name
                  WorldLogVol,         // mother volume
                  false,              // no boolean operations
                  0,                  // copy number
                  true);              // check overlaps


// give it a visible attribute
logicVG1_pz2_Solid->SetVisAttributes(G4VisAttributes(G4Colour(0.0,0.5,0.8)));  // for example

//---------------------------------------- second layer of VG1 --------------------------------

// Placement
G4ThreeVector placePlate2( -2.22601647*mm, 
    -29.7760171*mm, 
     564.690172*mm -19.7*mm);

// Define the 2D polygon for the trapezoid
std::vector<G4TwoVector> polygon2;
polygon2.reserve(4);

// Top-left corner
polygon2.push_back(G4TwoVector(-1189.5*mm, +938.5*mm)); // 1877/2 = 938.5
// Top-right corner
polygon2.push_back(G4TwoVector(+1189.5*mm, +938.5*mm));
// Bottom-right corner
polygon2.push_back(G4TwoVector(+1384.15*mm, -918.8*mm)); //reduced by 19.7, the distance among the layers
// Bottom-left corner
polygon2.push_back(G4TwoVector(-1384.15*mm, -918.8*mm));

// Create the trapezoid as an extruded solid
G4ExtrudedSolid* trapezoidSolid2 =
    new G4ExtrudedSolid("TrapezoidSolid2",
                        polygon2,
                        halfThickness,
                        G4TwoVector(0,0), 1.0,
                        G4TwoVector(0,0), 1.0);

// Create the cylindrical hole as a G4Tubs
//G4ThreeVector holePosition2(2.22601647*mm, 29.7760171*mm-5*cm, 0.0); 
G4ThreeVector holePosition2(
    -placePlate2.x(), 
    -placePlate2.y(), 
    0.0
);
// Subtract the hole from the trapezoid
G4SubtractionSolid* finalPlateSolid2 =
    new G4SubtractionSolid("PlateWithHole",
                           trapezoidSolid2,
                           holeSolid,
                           0,                // no rotation
                           holePosition2); //  hole is centered

// Build a logical volume
G4LogicalVolume* VG1_pz1_in_LV =
    new G4LogicalVolume(finalPlateSolid2, material, "VG1_in");

// give it a visible attribute
VG1_pz1_in_LV->SetVisAttributes(G4VisAttributes(G4Colour(0.0,0.5,0.8)));  // for example

// Place it 
new G4PVPlacement(nullptr,                 // rotation
                  placePlate2,          // translation
                  VG1_pz1_in_LV,        // the logical volume
                  "VG1_pz1_in",            // name
                  WorldLogVol,             // mother volume
                  false,               // no boolean operation here
                  0,                   // copy number
                  true);               // check overlaps


//////////////////////////////////////////////////////////////////////////////


// Place the vertical section:
G4ThreeVector VG1_pz2_in_Pos(-2.189*mm, -944.22-24-0.33*mm+19.7*mm, -648.54-140+0.48*mm-19.7*mm);

new G4PVPlacement(rot,            // no rotation
                  VG1_pz2_in_Pos,            // translation
                  logicVG1_pz2_Solid,     // logical volume
                  "VG1_pz2_in_SolidPV",      // name
                  WorldLogVol,         // mother volume
                  false,              // no boolean operations
                  0,                  // copy number
                  true);              // check overlaps








//------------------------------------------------------
//-------------------- Second Vgroove ------------------
//------------------------------------------------------


// Placement
G4ThreeVector DeltaVG2(0,5*cm,-10*cm);

// Define the 2D polygon for the trapezoid
std::vector<G4TwoVector> polygon3;
polygon3.reserve(4);

// Top-left corner
polygon3.push_back(G4TwoVector(-1181.85*mm, +862*mm)); // 1724/2 = 862
// Top-right corner
polygon3.push_back(G4TwoVector(+1181.85*mm, +862*mm));
// Bottom-right corner
polygon3.push_back(G4TwoVector(+1355.5*mm, -862*mm));
// Bottom-left corner
polygon3.push_back(G4TwoVector(-1355.5*mm, -862*mm));


// Create the trapezoid as an extruded solid
G4ExtrudedSolid* trapezoidSolid3 =
    new G4ExtrudedSolid("trapezoidSolid3",
                        polygon3,
                        halfThickness,
                        G4TwoVector(0,0), 1.0,
                        G4TwoVector(0,0), 1.0);


G4ThreeVector holePosition3(
    -(placePlate2 + DeltaVG2).x(), 
    -(placePlate2 + DeltaVG2).y(), 
    0.0
);

// Subtract the hole from the trapezoid
G4SubtractionSolid* finalPlateSolid3 =
    new G4SubtractionSolid("PlateWithHole",
                           trapezoidSolid3,
                           holeSolid,
                           0,                // no rotation
                           holePosition3); //  hole is centered

// Build a logical volume
G4LogicalVolume* VG2_pz1_out_LV =
    new G4LogicalVolume(finalPlateSolid3, material, "VG2_out");

// give it a visible attribute
VG2_pz1_out_LV->SetVisAttributes(G4VisAttributes(G4Colour(0.0,0.5,0.8)));  // for example

// Place it 
new G4PVPlacement(nullptr,                 // rotation
                  placePlate2+DeltaVG2,          // translation
                  VG2_pz1_out_LV,        // the logical volume
                  "VG2_pz1_out",            // name
                  WorldLogVol,             // mother volume
                  false,               // no boolean operation here
                  0,                   // copy number
                  true);               // check overlaps


//////////////////////////////////////////////////////////////////////////////

// Half-dimensions for the second piece
G4double VG2_pz2_HalfWidthNegY = 2711.02*mm / 2.0;  
G4double VG2_pz2_HalfWidthPosY = 1418.93*mm / 2.0;  
G4double VG2_pz2_HalfHeight    = 2591.95*mm / 2.0;   
G4double VG2_pz2_HalfThickness = 0.48*mm / 2.0;      


/*
dx1 Half-length along x at the surface positioned at -dz
dx2 >Half-length along x at the surface positioned at +dz
dy1 Half-length along y at the surface positioned at -dz
dy2 >Half-length along y at the surface positioned at +dz
dz Half-length along z axis
*/


// Corrected call using the 5-argument constructor:
G4Trd* solidVG2_pz2_Trd = new G4Trd("VG2_pz2_",
                                     VG2_pz2_HalfWidthPosY,  // pdx1
                                     VG2_pz2_HalfWidthNegY,  // pdx2
                                     VG2_pz2_HalfThickness,     // pdy1
                                     VG2_pz2_HalfThickness,     // pdy2
                                     VG2_pz2_HalfHeight); // pdz

// Create logical volume
G4LogicalVolume* logicVG2_pz2_Solid =
    new G4LogicalVolume(solidVG2_pz2_Trd, material, "VG2_pz2_SolidLV");

// Place it, for example, at the same centroid or a new one:
G4ThreeVector VG2_pz2_Pos(-2.189*mm, -944.22-24-0.33*mm+75*mm, -648.54-140+0.48*mm+35*mm);


new G4PVPlacement(nullptr,            // no rotation
                  VG2_pz2_Pos+DeltaVG2,            // translation
                  logicVG2_pz2_Solid,     // logical volume
                  "VG2_pz2_SolidPV",      // name
                  WorldLogVol,         // mother volume
                  false,              // no boolean operations
                  0,                  // copy number
                  true);              // check overlaps


// give it a visible attribute
logicVG2_pz2_Solid->SetVisAttributes(G4VisAttributes(G4Colour(0.0,0.5,0.8)));  // for example

//---------------------------------------- second layer of VG2 --------------------------------

G4ThreeVector DeltainVG(0,5.5*cm,-19.7*mm);

// Create the trapezoid as an extruded solid
G4ExtrudedSolid* trapezoidSolid4 =
    new G4ExtrudedSolid("trapezoidSolid4",
                        polygon3,
                        halfThickness,
                        G4TwoVector(0,0), 1.0,
                        G4TwoVector(0,0), 1.0);

// Create the cylindrical hole as a G4Tubs
//G4ThreeVector holePosition4(2.22601647*mm, 29.7760171*mm-10*cm, 0.0); 
G4ThreeVector holePosition4(
    -(placePlate2+DeltaVG2+DeltainVG).x(), 
    -(placePlate2+DeltaVG2+DeltainVG).y(), 
    0.0
);


// Subtract the hole from the trapezoid
G4SubtractionSolid* finalPlateSolid4 =
    new G4SubtractionSolid("PlateWithHole",
                           trapezoidSolid4,
                           holeSolid,
                           0,                // no rotation
                           holePosition4); //  hole is centered

// Build a logical volume
G4LogicalVolume* VG2_pz1_in_LV =
    new G4LogicalVolume(finalPlateSolid4, material, "VG2_in");

// give it a visible attribute
VG2_pz1_in_LV->SetVisAttributes(G4VisAttributes(G4Colour(0.0,0.5,0.8)));  // for example

// Place it 
new G4PVPlacement(nullptr,                 // rotation
                  placePlate2+DeltaVG2+DeltainVG,          // translation
                  VG2_pz1_in_LV,        // the logical volume
                  "VG2_pz1_in",            // name
                  WorldLogVol,             // mother volume
                  false,               // no boolean operation here
                  0,                   // copy number
                  true);               // check overlaps


//////////////////////////////////////////////////////////////////////////////


// Place the vertical section:
G4ThreeVector VG2_pz2_in_Pos(-2.189*mm, -944.22-24-0.33*mm+19.7*mm+5.5*cm, -648.54-140+0.48*mm-19.7*mm+5.5*cm);

new G4PVPlacement(rot,            // no rotation
                  VG2_pz2_in_Pos+DeltaVG2+DeltainVG,            // translation
                  logicVG2_pz2_Solid,     // logical volume
                  "VG2_pz2_in_SolidPV",      // name
                  WorldLogVol,         // mother volume
                  false,              // no boolean operations
                  0,                  // copy number
                  true);              // check overlaps









//------------------------------------------------------
//-------------------- Third Vgroove ------------------
//------------------------------------------------------


// Placement
G4ThreeVector DeltaVG3(0,5*cm,-10*cm-19.7*mm);

// Define the 2D polygon for the trapezoid
std::vector<G4TwoVector> polygon4;
polygon4.reserve(4);

// Top-left corner
polygon4.push_back(G4TwoVector(-1174.15*mm, +760*mm)); 
// Top-right corner
polygon4.push_back(G4TwoVector(+1174.15*mm, +760*mm));
// Bottom-right corner
polygon4.push_back(G4TwoVector(+1326.85*mm, -760*mm));
// Bottom-left corner
polygon4.push_back(G4TwoVector(-1326.85*mm, -760*mm));


// Create the trapezoid as an extruded solid
G4ExtrudedSolid* trapezoidSolid5 =
    new G4ExtrudedSolid("trapezoidSolid5",
                        polygon4,
                        halfThickness,
                        G4TwoVector(0,0), 1.0,
                        G4TwoVector(0,0), 1.0);


G4ThreeVector holePosition5(
    -(placePlate2 + DeltaVG2+ DeltaVG3).x(), 
    -(placePlate2 + DeltaVG2+ DeltaVG3).y(), 
    0.0
);

G4Tubs* holeSolid2 =
    new G4Tubs("HoleSolid", 
               0.0, 86*mm, 
               holeHalfZ, 
               0.*deg, 360.*deg);

// Subtract the hole from the trapezoid
G4SubtractionSolid* finalPlateSolid5 =
    new G4SubtractionSolid("PlateWithHole",
                           trapezoidSolid5,
                           holeSolid2,
                           0,                // no rotation
                           holePosition5); //  hole is centered

// Build a logical volume
G4LogicalVolume* VG3_pz1_out_LV =
    new G4LogicalVolume(finalPlateSolid5, material, "VG3_out");

// give it a visible attribute
VG3_pz1_out_LV->SetVisAttributes(G4VisAttributes(G4Colour(0.0,0.5,0.8)));  // for example

// Place it 
new G4PVPlacement(nullptr,                 // rotation
                  placePlate2+DeltaVG2+ DeltaVG3,          // translation
                  VG3_pz1_out_LV,        // the logical volume
                  "VG3_pz1_out",            // name
                  WorldLogVol,             // mother volume
                  false,               // no boolean operation here
                  0,                   // copy number
                  true);               // check overlaps


//////////////////////////////////////////////////////////////////////////////

// Half-dimensions for the second piece
G4double VG3_pz2_HalfWidthNegY = 2653.7*mm / 2.0;  
G4double VG3_pz2_HalfWidthPosY = 1429.4*mm / 2.0;  
G4double VG3_pz2_HalfHeight    = 1520*mm / 2.0;   
G4double VG3_pz2_HalfThickness = 0.48*mm / 2.0;      


/*
dx1 Half-length along x at the surface positioned at -dz
dx2 >Half-length along x at the surface positioned at +dz
dy1 Half-length along y at the surface positioned at -dz
dy2 >Half-length along y at the surface positioned at +dz
dz Half-length along z axis
*/


// Corrected call using the 5-argument constructor:
G4Trd* solidVG3_pz2_Trd = new G4Trd("VG3_pz2_",
                                     VG3_pz2_HalfWidthPosY,  // pdx1
                                     VG3_pz2_HalfWidthNegY,  // pdx2
                                     VG3_pz2_HalfThickness,     // pdy1
                                     VG3_pz2_HalfThickness,     // pdy2
                                     VG3_pz2_HalfHeight); // pdz

// Create logical volume
G4LogicalVolume* logicVG3_pz2_Solid =
    new G4LogicalVolume(solidVG3_pz2_Trd, material, "VG3_pz2_SolidLV");

// Place it, for example, at the same centroid or a new one:
G4ThreeVector VG3_pz2_Pos(-2.189*mm, -944.22-24-0.33*mm+75*mm+103.5*mm, -648.54-140+0.48*mm+35*mm+53.5*cm);


new G4PVPlacement(nullptr,            // no rotation
                  VG3_pz2_Pos+DeltaVG2+ DeltaVG3,            // translation
                  logicVG3_pz2_Solid,     // logical volume
                  "VG3_pz2_SolidPV",      // name
                  WorldLogVol,         // mother volume
                  false,              // no boolean operations
                  0,                  // copy number
                  true);              // check overlaps


// give it a visible attribute
logicVG3_pz2_Solid->SetVisAttributes(G4VisAttributes(G4Colour(0.0,0.5,0.8)));  // for example

//---------------------------------------- second layer of VG3 --------------------------------

// Create the trapezoid as an extruded solid
G4ExtrudedSolid* trapezoidSolid6 =
    new G4ExtrudedSolid("trapezoidSolid6",
                        polygon4,
                        halfThickness,
                        G4TwoVector(0,0), 1.0,
                        G4TwoVector(0,0), 1.0);

// Create the cylindrical hole as a G4Tubs
//G4ThreeVector holePosition4(2.22601647*mm, 29.7760171*mm-10*cm, 0.0); 
G4ThreeVector holePosition6(
    -(placePlate2+DeltaVG2+DeltainVG+ DeltaVG3).x(), 
    -(placePlate2+DeltaVG2+DeltainVG+ DeltaVG3).y(), 
    0.0
);


// Subtract the hole from the trapezoid
G4SubtractionSolid* finalPlateSolid6 =
    new G4SubtractionSolid("PlateWithHole",
                           trapezoidSolid6,
                           holeSolid,
                           0,                // no rotation
                           holePosition6); //  hole is centered

// Build a logical volume
G4LogicalVolume* VG3_pz1_in_LV =
    new G4LogicalVolume(finalPlateSolid6, material, "VG3_in");

// give it a visible attribute
VG3_pz1_in_LV->SetVisAttributes(G4VisAttributes(G4Colour(0.0,0.5,0.8)));  // for example

// Place it 
new G4PVPlacement(nullptr,                 // rotation
                  placePlate2+DeltaVG2+DeltainVG+ DeltaVG3,          // translation
                  VG3_pz1_in_LV,        // the logical volume
                  "VG3_pz1_in",            // name
                  WorldLogVol,             // mother volume
                  false,               // no boolean operation here
                  0,                   // copy number
                  true);               // check overlaps


//////////////////////////////////////////////////////////////////////////////


// Place the vertical section:
G4ThreeVector VG3_pz2_in_Pos(-2.189*mm, -944.22-24-0.33*mm+19.7*mm+5.5*cm+93*mm+9.5*mm, -648.54-140+0.48*mm-19.7*mm+5.5*cm+535*mm);

new G4PVPlacement(rot,            // no rotation
                  VG3_pz2_in_Pos+DeltaVG2+DeltainVG+ DeltaVG3,            // translation
                  logicVG3_pz2_Solid,     // logical volume
                  "VG3_pz2_in_SolidPV",      // name
                  WorldLogVol,         // mother volume
                  false,              // no boolean operations
                  0,                  // copy number
                  true);              // check overlaps




//------------------------------------------------------------------------------------------------------
//--------------------------  Sensitive Detectors  -------------------------------------------------
//------------------------------------------------------------------------------------------------------
// Get the pointer to the sensitive detector manager.
G4SDManager* SDman = G4SDManager::GetSDMpointer();

// Create and register sensitive detectors for various volumes.
G4String TESarraySDname = "/TESSD";
TESSD* aTESSD = new TESSD(TESarraySDname);
SDman->AddNewDetector(aTESSD);
// Set the sensitive detector for pixel volumes.
// pxl_log->SetSensitiveDetector(aTESSD);
// pxl_log2->SetSensitiveDetector(aTESSD);
Bi_log->SetSensitiveDetector(aTESSD);
Au1_log->SetSensitiveDetector(aTESSD);
Au2_log->SetSensitiveDetector(aTESSD);


// Create ACD sensitive detector.
G4VSensitiveDetector* ACDarraySD = new ACDSD("ACDSD");
SDman->AddNewDetector(ACDarraySD);
ACDpxl_log->SetSensitiveDetector(ACDarraySD);
inACDpxl_log->SetSensitiveDetector(ACDarraySD);

// Create BSC sensitive detector.
// BSCSD* aBSCSD = new BSCSD("/BSCSD");
// SDman->AddNewDetector(aBSCSD);
// BSC_log->SetSensitiveDetector(aBSCSD);

// (Optional shield sensitive detector code is commented out.)
// SHIELDSD* aSHIELDSD = new SHIELDSD("/SHIELDSD");
// SDman->AddNewDetector(aSHIELDSD);
// passiveshield_log->SetSensitiveDetector(aSHIELDSD);

  // Assign new DummySensitiveDetector to DummySystem
  
  G4VSensitiveDetector* DummySystemSD = new DummySD("DummySD");
  SDman->AddNewDetector(DummySystemSD);
  //logicDummySystem->SetSensitiveDetector(DummySystemSD); // superfici registrazione particelle


//------------------------------------------------------------------------------------------------------
//-------------------------  Visualization Attributes  ---------------------------------------------
//------------------------------------------------------------------------------------------------------
// WorldLogVol->SetVisAttributes(G4VisAttributes::Invisible);

G4VisAttributes* VisAtt= new G4VisAttributes(G4Colour(.0,0.0,0.0));// invisible
VisAtt->SetVisibility(false);
// Xifu_log->SetVisAttributes (VisAtt);

// Create red, blue, yellow, etc. colors for different components.
VisAtt = new G4VisAttributes(G4Colour(1.0, 0.0, 0.0)); // red
VisAtt->SetVisibility(true);
// pxl_log->SetVisAttributes(VisAtt);
//Ring_log->SetVisAttributes(VisAtt);

VisAtt = new G4VisAttributes(G4Colour(0.6, 0.0, 0.0));

VisAtt = new G4VisAttributes(G4Colour(0.2, 0.0, 0.0)); // dim red
Xifu_log->SetVisAttributes(VisAtt);

VisAtt = new G4VisAttributes(G4Colour(0.0, 0.0, 1.0)); // blue
ACDpxl_log->SetVisAttributes(VisAtt);
inACDpxl_log->SetVisAttributes(VisAtt);
BottomCyl_log->SetVisAttributes(VisAtt);
BottomPlate_log->SetVisAttributes(VisAtt);
//Funnel_log->SetVisAttributes(VisAtt);
Bottom_log->SetVisAttributes(VisAtt);
Side_log->SetVisAttributes(VisAtt);
//Top_log->SetVisAttributes(VisAtt);
NbShield_log->SetVisAttributes(VisAtt);
SiMembrane_log->SetVisAttributes(VisAtt);
Si2_log->SetVisAttributes(VisAtt);

NbShield1_log->SetVisAttributes(VisAtt);
NbShield2_log->SetVisAttributes(VisAtt);



VisAtt = new G4VisAttributes(G4Colour(1.0, 1.0, 0.0)); // yellow
Au1_log->SetVisAttributes(VisAtt);
Au2_log->SetVisAttributes(VisAtt);
Au_log->SetVisAttributes(VisAtt);
Si2_coating_log->SetVisAttributes(VisAtt);
Gshield_log->SetVisAttributes(VisAtt);
Gshield2_log->SetVisAttributes(VisAtt);
AuShield_log->SetVisAttributes(VisAtt);

VisAtt = new G4VisAttributes(G4Colour(0.7, 0.7, 0.0)); // dark yellow

VisAtt = new G4VisAttributes(G4Colour(1.0, 0.5, 0.0)); // orange
ACDsupp_log->SetVisAttributes(VisAtt);
ACplate_log->SetVisAttributes(VisAtt);
//Polyfilter_log->SetVisAttributes(VisAtt);
//Polyfilter2_log->SetVisAttributes(VisAtt);
//Polyfilter3_log->SetVisAttributes(VisAtt);
//Polyfilter4_log->SetVisAttributes(VisAtt);
//Polyfilter5_log->SetVisAttributes(VisAtt);

VisAtt = new G4VisAttributes(G4Colour(1.0, 0.7, 0.2)); // light orange
cagecolumn_log->SetVisAttributes(VisAtt);
emptycagecolumn_log->SetVisAttributes(VisAtt);
cagewall_log->SetVisAttributes(VisAtt);
minicagewall_log->SetVisAttributes(VisAtt);
ONE_log->SetVisAttributes(VisAtt);
TWO_log->SetVisAttributes(VisAtt);
THREE_log->SetVisAttributes(VisAtt);

VisAtt = new G4VisAttributes(G4Colour(0.0, 0.3, 0.0)); // dark green
extcagewall_log->SetVisAttributes(VisAtt);
//Alfilter_log->SetVisAttributes(VisAtt);
//Alfilter2_log->SetVisAttributes(VisAtt);
//Alfilter3_log->SetVisAttributes(VisAtt);
//Alfilter4_log->SetVisAttributes(VisAtt);
//Alfilter5_log->SetVisAttributes(VisAtt);

VisAtt = new G4VisAttributes(G4Colour(0.3, 0.3, 0.3)); // dark grey
extboard_log->SetVisAttributes(VisAtt);
trecentomKbotPlate_log->SetVisAttributes(VisAtt);
trecentomKside_log->SetVisAttributes(VisAtt);
trecentomKtopPlate_log->SetVisAttributes(VisAtt);
trecentomKshield_topcyl_log->SetVisAttributes(VisAtt);

VisAtt = new G4VisAttributes(G4Colour(0.0, 0.8, 0.0)); // green
cinquantamKshield_botcyl_log->SetVisAttributes(VisAtt);
cinquantamKshield_botplate_log->SetVisAttributes(VisAtt);
cinquantamKshield_side_log->SetVisAttributes(VisAtt);
cinquantamKshield_topplate_log->SetVisAttributes(VisAtt);
cinquantamKshield_topcyl_log->SetVisAttributes(VisAtt);
cinquantamKshield_topcyl2_log->SetVisAttributes(VisAtt);

VisAtt = new G4VisAttributes(G4Colour(0.6, 0.6, 0.9)); // light blue

meshpiece_log->SetVisAttributes(VisAtt);
Aumeshpiece_log->SetVisAttributes(VisAtt);
//mesh2piece_log->SetVisAttributes(VisAtt);
//Aumesh2piece_log->SetVisAttributes(VisAtt);

VisAtt = new G4VisAttributes(G4Colour(0.7, 0.7, 0.9)); // lighter blue
//AC300K_log->SetVisAttributes(VisAtt);
//AC300KIC_log->SetVisAttributes(VisAtt);
//AC100K_log->SetVisAttributes(VisAtt);
//AC100KIC_log->SetVisAttributes(VisAtt);
//AC30K_log->SetVisAttributes(VisAtt);
//AC30KIC_log->SetVisAttributes(VisAtt);
//AC30Kdisk_log->SetVisAttributes(VisAtt);
//AC30KdiskC_log->SetVisAttributes(VisAtt);

VisAtt = new G4VisAttributes(G4Colour(0.7, 0.1, 0.3)); // pink

PEEKlowShield1_log->SetVisAttributes(VisAtt);
PEEKlowShield2_log->SetVisAttributes(VisAtt);
PEEKlowShield3_log->SetVisAttributes(VisAtt);
PEEK_log->SetVisAttributes(VisAtt);
PEEKShield_log->SetVisAttributes(VisAtt);


VisAtt = new G4VisAttributes(G4Colour(0.17, 0.17, 0.17)); // black
leg_log->SetVisAttributes(VisAtt);
Bi_log->SetVisAttributes(VisAtt);




  //------------------------------------------------------------------------------------------------------
  //---------------------    regions assignment: closer to the detector, lower the Ecut     --------------
  //------------------------------------------------------------------------------------------------------

  G4Region* InnerRegion =new G4Region("InnerRegion"); //everything directly seen by the detector
    // InnerRegion->AddRootLogicalVolume(_log);
    InnerRegion->AddRootLogicalVolume(Au1_log);
    InnerRegion->AddRootLogicalVolume(Bi_log);
    InnerRegion->AddRootLogicalVolume(Au2_log);
    InnerRegion->AddRootLogicalVolume(SiMembrane_log);
    InnerRegion->AddRootLogicalVolume(Si2_log);
    InnerRegion->AddRootLogicalVolume(Si2_coating_log);
    InnerRegion->AddRootLogicalVolume(Au_log);
    InnerRegion->AddRootLogicalVolume(ACDpxl_log);
    InnerRegion->AddRootLogicalVolume(wafer_log);
    InnerRegion->AddRootLogicalVolume(wafer2_log);
    InnerRegion->AddRootLogicalVolume(ACDsupp_log);
    InnerRegion->AddRootLogicalVolume(Alfilter_log);
    InnerRegion->AddRootLogicalVolume(Polyfilter_log);
    InnerRegion->AddRootLogicalVolume(meshpiece_log);
    InnerRegion->AddRootLogicalVolume(Aumeshpiece_log);
    InnerRegion->AddRootLogicalVolume(BottomCyl_log);
    InnerRegion->AddRootLogicalVolume(BottomPlate_log);
    InnerRegion->AddRootLogicalVolume(Bottom_log);
    InnerRegion->AddRootLogicalVolume(Side_log);
    InnerRegion->AddRootLogicalVolume(Gshield_log);
    InnerRegion->AddRootLogicalVolume(Gshield2_log);
    InnerRegion->AddRootLogicalVolume(PEEKShield_log);
    InnerRegion->AddRootLogicalVolume(AuShield_log);
    InnerRegion->AddRootLogicalVolume(NbShield_log);
    InnerRegion->AddRootLogicalVolume(NbShield1_log);
    InnerRegion->AddRootLogicalVolume(NbShield2_log);
    InnerRegion->AddRootLogicalVolume(FilterFlange_log);
    InnerRegion->AddRootLogicalVolume(FilterHolder_log);
    InnerRegion->AddRootLogicalVolume(PEEKlowShield1_log);
    InnerRegion->AddRootLogicalVolume(PEEKlowShield2_log);
    InnerRegion->AddRootLogicalVolume(PEEKlowShield3_log);
    InnerRegion->AddRootLogicalVolume(PEEK_log);

  G4Region* IntermediateRegion =new G4Region("IntermediateRegion"); //the FPA not directly seen by the detector

    IntermediateRegion->AddRootLogicalVolume(inACDpxl_log);
    IntermediateRegion->AddRootLogicalVolume(ACplate_log);
    IntermediateRegion->AddRootLogicalVolume(cinquantamKshield_botcyl_log);
    IntermediateRegion->AddRootLogicalVolume(cinquantamKshield_botplate_log);
    IntermediateRegion->AddRootLogicalVolume(cinquantamKshield_side_log);
    IntermediateRegion->AddRootLogicalVolume(cinquantamKshield_topplate_log);
    IntermediateRegion->AddRootLogicalVolume(cinquantamKshield_topcyl_log);
    IntermediateRegion->AddRootLogicalVolume(cinquantamKshield_topcyl2_log);
    IntermediateRegion->AddRootLogicalVolume(trecentomKbotPlate_log);
    IntermediateRegion->AddRootLogicalVolume(trecentomKside_log);
    IntermediateRegion->AddRootLogicalVolume(trecentomKtopPlate_log);
    IntermediateRegion->AddRootLogicalVolume(trecentomKbotPlate_log);
    IntermediateRegion->AddRootLogicalVolume(trecentomKside_log);
    IntermediateRegion->AddRootLogicalVolume(trecentomKtopPlate_log);
    IntermediateRegion->AddRootLogicalVolume(trecentomKshield_topcyl_log);
    IntermediateRegion->AddRootLogicalVolume(cagecolumn_log);
    IntermediateRegion->AddRootLogicalVolume(emptycagecolumn_log);
    IntermediateRegion->AddRootLogicalVolume(cagewall_log);
    IntermediateRegion->AddRootLogicalVolume(minicagewall_log);
    IntermediateRegion->AddRootLogicalVolume(extcagewall_log);
    IntermediateRegion->AddRootLogicalVolume(extboard_log);
 
    

  G4Region* ExternalRegion =new G4Region("ExternalRegion"); //the external region
    ExternalRegion->AddRootLogicalVolume(ONE_log);
    ExternalRegion->AddRootLogicalVolume(TWO_log);
    ExternalRegion->AddRootLogicalVolume(THREE_log);
    ExternalRegion->AddRootLogicalVolume(leg_log);
    ExternalRegion->AddRootLogicalVolume(Tube50K_log);
    ExternalRegion->AddRootLogicalVolume(Tube50KCover_log);
    ExternalRegion->AddRootLogicalVolume(Tube50KBase_log);
    ExternalRegion->AddRootLogicalVolume(Tube20K_log);
    ExternalRegion->AddRootLogicalVolume(Tube20KCover_log);
    ExternalRegion->AddRootLogicalVolume(Tube20KBase_log);
    ExternalRegion->AddRootLogicalVolume(Tube4K_log);
    ExternalRegion->AddRootLogicalVolume(CoverPiece1_log);
    ExternalRegion->AddRootLogicalVolume(CoverPiece2_log);
    ExternalRegion->AddRootLogicalVolume(CoverPiece3_log);
    ExternalRegion->AddRootLogicalVolume(Baseplate1_log);
    ExternalRegion->AddRootLogicalVolume(Baseplate2_log);
    ExternalRegion->AddRootLogicalVolume(Baseplate3_log);
    ExternalRegion->AddRootLogicalVolume(Rev02Baseplate1_log);
    ExternalRegion->AddRootLogicalVolume(Rev02Baseplate2_log);
    ExternalRegion->AddRootLogicalVolume(Baffle50K1_log);
    ExternalRegion->AddRootLogicalVolume(Baffle50K2_log);
    ExternalRegion->AddRootLogicalVolume(VG1_pz1_in_LV);
    ExternalRegion->AddRootLogicalVolume(VG1_pz1_out_LV);
    ExternalRegion->AddRootLogicalVolume(logicVG1_pz2_Solid);
    ExternalRegion->AddRootLogicalVolume(VG2_pz1_out_LV);
    ExternalRegion->AddRootLogicalVolume(VG2_pz1_in_LV);
    ExternalRegion->AddRootLogicalVolume(logicVG2_pz2_Solid);
    ExternalRegion->AddRootLogicalVolume(VG3_pz1_out_LV);
    ExternalRegion->AddRootLogicalVolume(logicVG3_pz2_Solid);
    ExternalRegion->AddRootLogicalVolume(VG3_pz1_in_LV);
    ExternalRegion->AddRootLogicalVolume(logicVG3_pz2_Solid);



   PrintLogicalVolumesAndRegions();

  //return fParser.GetWorldVolume();
  return WorldVol_phys;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
