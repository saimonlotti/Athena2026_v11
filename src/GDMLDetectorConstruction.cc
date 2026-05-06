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
#include "Mesh5Parameterisation.hh"#include "G4Material.hh"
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
#include "G4GenericTrap.hh"
#include "G4Trd.hh"
#include "G4Hype.hh"
#include "G4EllipticalTube.hh"
#include "G4TessellatedSolid.hh"
#include "G4QuadrangularFacet.hh"
#include "G4TriangularFacet.hh"
#include "G4ThreeVector.hh"
#include "G4Transform3D.hh"
#include "G4SubtractionSolid.hh"
#include "G4UnionSolid.hh"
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
}//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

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
}// --- Colorazione Automatica basata sul Materiale ---

void ColorizeByMaterial() {
    G4LogicalVolumeStore* lvStore = G4LogicalVolumeStore::GetInstance();
    
    for (auto const& lv : *lvStore) {
        G4Material* mat = lv->GetMaterial();
        G4String matName = mat->GetName();
        G4VisAttributes* visAtt = new G4VisAttributes();

        // Logica di assegnazione colori
        if (matName == "G4_Au" || matName == "Au") {
            visAtt->SetColour(G4Colour(1.0, 0.9, 0.0)); // Giallo Oro
            visAtt->SetForceSolid(true);
        }
        else if (matName == "G4_Bi" || matName == "Bi") {
            visAtt->SetColour(G4Colour(0.5, 0.0, 0.5)); // Viola
            visAtt->SetForceSolid(true);
        }
        else if (matName == "G4_Si" || matName == "Si") {
            visAtt->SetColour(G4Colour(0.4, 0.4, 0.4, 0.6)); // Grigio Bluastro trasparente
            visAtt->SetForceSolid(true);
        }
        else if (matName == "SiliconNitride" || matName == "Si3N4") {
            visAtt->SetColour(G4Colour(0.0, 1.0, 1.0)); // Cyan
            visAtt->SetForceSolid(true);
        }
        else if (matName == "Al6061" || matName == "G4_Al") {
            visAtt->SetColour(G4Colour(0.5, 0.5, 0.5)); // Alluminio
            visAtt->SetForceSolid(true);
        }
        else if (matName == "G4_Galactic" || matName == "G4_AIR" && matName != "tmp") {
            visAtt->SetVisibility(false); // Nascondi i volumi di vuoto/aria
        }
        else if (matName == "tmp") {
            visAtt->SetColour(G4Colour(0.1, 0.1, 0.1)); // materiali da definire in grigio scuro
            visAtt->SetForceSolid(true);}
        else {
            // Colore di default per materiali non specificati
            visAtt->SetColour(G4Colour(1.0, 1.0, 1.0, 0.2)); 
            visAtt->SetVisibility(true);
        }

        lv->SetVisAttributes(visAtt);
    }
}//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

G4VPhysicalVolume* GDMLDetectorConstruction::Construct()
{
  G4double Au1_thickness = 0.02 * um;
  G4double Bi_thickness = 5.5 * um;
  G4double Au2_thickness = 1.07 * um;
  G4double SiMembrane_thickness = 0.5 * um;
  G4double wafer_thickness = 0.3*mm;
  G4double AuCoating_thickness = 3.5 *um;
  G4double Si2_thickness = 300*um;
  G4double Si2_hole_size = 209 * um;
  G4double bottom_z_absorbers_position = Au1_thickness+Au2_thickness+Bi_thickness;
  G4double ACDthickness = 500*um;
  G4double ACD_distance = 1*mm;
  G4double ACDarrayPos_z = -1*(ACD_distance+bottom_z_absorbers_position+ACDthickness/2);
  G4double ACDpxlGAP = 20*um;
  G4double pxlheight = 10.05 * mm;
  G4double pxlwideside = pxlheight * 2 * pow(3,-0.5) * mm;
  G4double pxlshortside = pxlwideside*0.5;
  G4double inACDthickness = 450*um;
  G4double inpxlheight = pxlheight-50*um;
  G4double inpxlwideside = pxlwideside-50*um;
  G4double inpxlshortside = inpxlwideside*0.5;
  G4double frame_apothem_ext = pxlheight + 1 * mm + 2.8 * mm;
  G4double frame_apothem_int = pxlheight + 1 * mm;
  G4double frame_thickness = ACDthickness;
  G4double SM1bracket_apothem_ext = 10.55 * mm;
  G4double SM1bracket_thickness = 0.41 * mm;
  G4double SM1bracket_cryoacdistance = 2.5 * mm;
  G4double SM1bracket_2_apothem_int = 16.35 * mm;
  G4double SM1bracket_2_apothem_ext = 17.31 * mm;
  G4double SM1bracket_2_thickness = 4.83 * mm;
  G4double SM1bracket_3_apothem_int = SM1bracket_2_apothem_ext;
  G4double SM1bracket_3_apothem_ext = SM1bracket_3_apothem_int + 1 * mm;
  G4double SM1bracket_3_thickness = 1 * mm;
  G4double SM1bracket_box_x = 16.17 * mm;
  G4double SM1bracket_box_y = 1.95  * mm;
  G4double SM1bracket_box_z = 2.5   * mm;
  G4double hexPlate_height = 3.70 * mm;
  G4double hexPlate_apo_in = 17.31 * mm;
  G4double hexPlate_thick = 25.86 * mm;
  G4double hexPlate_apo_out = hexPlate_apo_in + hexPlate_thick;
  G4double expHall_x = 3*m;
  G4double expHall_y = 3*m;
  G4double expHall_z = 3*m;
  G4double arrayelement_size = 317 * um;
  G4double arrayelement_thickness = Au1_thickness + Bi_thickness + Au2_thickness + Si2_thickness + AuCoating_thickness;
  G4double absorber_size = 310.6 * um;
  G4double array_HalfThickness = arrayelement_thickness * 0.5;
  G4double phiStart = 0;
  G4double phiTotal = 0;
  G4double XifuPos_x = 0.0*mm;
  G4double XifuPos_y = 0.0*mm;
  G4double XifuPos_z = -array_HalfThickness;
  G4double z_position = arrayelement_thickness * 0.5;// -------------------------------------------------------------------------------------------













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
G4Material* G4_Galactic  = G4NistManager::Instance()->FindOrBuildMaterial("G4_Galactic");

G4Material* tmp  = G4_Galactic; //materiale temporaneo per i solidi

// Elementi necessari per le miscele
G4NistManager* nist = G4NistManager::Instance();


G4Element* elH  = G4NistManager::Instance()->FindOrBuildElement("H");
G4Element* elC  = G4NistManager::Instance()->FindOrBuildElement("C");
G4Element* elN  = G4NistManager::Instance()->FindOrBuildElement("N");
G4Element* elO  = G4NistManager::Instance()->FindOrBuildElement("O");
G4Element* elMg = G4NistManager::Instance()->FindOrBuildElement("Mg");
G4Element* elAl = G4NistManager::Instance()->FindOrBuildElement("Al");
G4Element* elSi = G4NistManager::Instance()->FindOrBuildElement("Si");
G4Element* elP  = G4NistManager::Instance()->FindOrBuildElement("P");
G4Element* elS  = G4NistManager::Instance()->FindOrBuildElement("S");
G4Element* elCl = G4NistManager::Instance()->FindOrBuildElement("Cl");
G4Element* elCr = G4NistManager::Instance()->FindOrBuildElement("Cr");
G4Element* elMn = G4NistManager::Instance()->FindOrBuildElement("Mn");
G4Element* elFe = G4NistManager::Instance()->FindOrBuildElement("Fe");
G4Element* elNi = G4NistManager::Instance()->FindOrBuildElement("Ni");
G4Element* elCu = G4NistManager::Instance()->FindOrBuildElement("Cu");
G4Element* elZn = G4NistManager::Instance()->FindOrBuildElement("Zn");
G4Element* elMo = G4NistManager::Instance()->FindOrBuildElement("Mo");

//Aluminum Alloy 6061: Composizione standard: Al 97.9%, Mg 1.0%, Si 0.6%, Cu 0.28%, Cr 0.22% 
//https://asm.matweb.com/search/SpecificMaterial.asp?bassnum=MA6061t6
G4Material* Al6061 = new G4Material("Al6061", 2.70*g/cm3, 5);
Al6061->AddElement(elAl, 97.9*perCent);
Al6061->AddElement(elMg, 1.0*perCent);
Al6061->AddElement(elSi, 0.6*perCent);
Al6061->AddElement(elCu, 0.28*perCent);
Al6061->AddElement(elCr, 0.22*perCent);

//Stainless Steel 304L: Versione a basso contenuto di carbonio: Fe 69%, Cr 19%, Ni 10%, Mn 2%.
//https://www.azom.com/article.aspx?ArticleID=965
G4Material* SS304L = new G4Material("StainlessSteel304L", 8.00*g/cm3, 4);
SS304L->AddElement(elFe, 69.0*perCent);
SS304L->AddElement(elCr, 19.0*perCent);
SS304L->AddElement(elNi, 10.0*perCent);
SS304L->AddElement(elMn, 2.0*perCent);

//FR4 (Vetronite): Basato su tabella Si10 O25 C21 H25 Cl
G4Material* FR4 = new G4Material("FR4", 1.85*g/cm3, 5);
FR4->AddElement(elSi, 10);
FR4->AddElement(elO,  25);
FR4->AddElement(elC,  21);
FR4->AddElement(elH,  25);
FR4->AddElement(elCl, 1);

//Glass Polyimide: di soliito contiene N e H  --> check con edoardo
G4Material* GlassPolyimide = new G4Material("GlassPolyimide", 1.95*g/cm3, 2);
GlassPolyimide->AddElement(elC, 44*perCent);
GlassPolyimide->AddElement(elO, 56*perCent);

//Si02
G4Material* SiO2 = new G4Material("SiO2", 2.32*g/cm3, 2);
SiO2->AddElement(elSi, 1);
SiO2->AddElement(elO,  2);

//Si3N4
G4Material* Si3N4 = new G4Material("SiliconNitride", 3.17*g/cm3, 2);
    Si3N4->AddElement(elSi, 3);
    Si3N4->AddElement(elN, 4);

//kapton 
//https://physics.nist.gov/cgi-bin/Star/compos.pl?matno=179
G4Material* Kapton = new G4Material("Kapton", 1.42*g/cm3, 4);
Kapton->AddElement(elC, 22);
Kapton->AddElement(elH, 10);
Kapton->AddElement(elN, 2);
Kapton->AddElement(elO, 5);

// PEEK (C19 H14 O3)
G4Material* peek = new G4Material("PEEK", 1.30*g/cm3, 3);
peek->AddElement(elC, 19);
peek->AddElement(elH, 14);
peek->AddElement(elO, 3);

// Cryophy (81% Ni, 5% Mo, 14% Fe)
G4Material* cryophy = new G4Material("Cryophy", 8.72*g/cm3, 3);
cryophy->AddElement(elNi, 81.0*perCent);
cryophy->AddElement(elMo, 5.0*perCent);
cryophy->AddElement(elFe, 14.0*perCent);

///////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////// regions declaration /////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////////////

  G4Region* InnerRegion =new G4Region("InnerRegion"); //everything directly seen by the detector
  G4Region* IntermediateRegion =new G4Region("IntermediateRegion"); //the FPA not directly seen by the detector
  G4Region* ExternalRegion =new G4Region("ExternalRegion"); //the external region



//////////////////////////////////////////////////////
  // Parameters
  
    G4double TES_z = z_position;
    G4double ACD_Mother_apothem = frame_apothem_ext;
    G4double ACD_Mother_Z_Half = ACDthickness * 0.5;
    G4double phiStart_ACD = 0;
    G4double phiTotal_ACD = 360*deg;
    G4double ACDarrayPos1_x = (pxlshortside+ACDpxlGAP+pxlheight/(2*sqrt(3)))*0.5;
    G4double ACDarrayPos1_y = (pxlheight+ACDpxlGAP)*0.5;
    G4double ACDarrayPos2_x = -ACDarrayPos1_x;
    G4double ACDarrayPos2_y = -ACDarrayPos1_y;
    G4double ACDarrayPos3_x = ACDarrayPos1_x;
    G4double ACDarrayPos3_y = -ACDarrayPos1_y;
    G4double ACDarrayPos4_x = -ACDarrayPos1_x;
    G4double ACDarrayPos4_y = ACDarrayPos1_y;
    G4double TES_support_R_ext = 43.25 * mm;
    G4double TES_support_thick = 0.32 * mm;
    G4double TES_support_z_pos = -TES_support_thick*0.4;
    G4double TES_support_inner_apothem = 6.8 * mm;
    G4double baseDensity = tmp->GetDensity();
    G4double densityratio = 0.7056;
    G4double BoardThickness = 1 * mm;
    G4double BoardPos_z = - TES_support_z_pos + TES_support_thick*0.5 + BoardThickness*0.5;
    G4double TopBoardThickness = 0.52 * mm;
    G4double VerticalGap = 1.27 * mm;
    G4double BoardTopPos_z = BoardPos_z + (BoardThickness * 0.5) + VerticalGap + (TopBoardThickness * 0.5);
    G4double baseDensity2 = tmp->GetDensity();
    G4double V_true_solid = 18428.7496 * mm3;
    G4double V_simp_solid = 38542.1738 * mm3;
    G4double densityratio2 = V_true_solid / V_simp_solid;
    G4double density_solid_adj = baseDensity2 * densityratio2;
    G4double solid_z_center = -40.68 * mm;
    G4double solid_height = 70.25 * mm;
    G4double solid_apo_in = 43.86 * mm;
    G4double solid_wall = 1.77 * mm;
    G4double solid_apo_out = solid_apo_in + solid_wall;
    G4double baseDensity3 = tmp->GetDensity();
    G4double V_true_sh2 = 18732.909 * mm3;
    G4double V_simp_sh2 = 34736.1619 * mm3;
    G4double densityratio3 = V_true_sh2 / V_simp_sh2;
    G4double density_sh2_adj = baseDensity3 * densityratio3;
    G4double sh2_z_center = -37.58 * mm;
    G4double sh2_height = 60.45 * mm;
    G4double sh2_apo_in = 40.47 * mm;
    G4double sh2_wall = 2.00 * mm;
    G4double sh2_apo_out = sh2_apo_in + sh2_wall;
    G4double V_true_ring = 3301.293 * mm3;
    G4double V_simp_ring = 6203.0697 * mm3;
    G4double density_ring_base = tmp->GetDensity();
    G4double density_ring_adj = density_ring_base * (V_true_ring / V_simp_ring);
    G4double ring_z_center = -20.86 * mm;
    G4double ring_height = 13.35 * mm;
    G4double ring_R_in = 21.20 * mm;
    G4double ring_thick = 3.35 * mm;
    G4double ring_R_out = ring_R_in + ring_thick;
    G4double V_true_extRing = 40384.998 * mm3;
    G4double V_simp_extRing = 98687.845 * mm3;
    G4double density_extRing_base = tmp->GetDensity();
    G4double density_extRing_adj = density_extRing_base * (V_true_extRing / V_simp_extRing);
    G4double extRing_z_center = -36.70667 * mm;
    G4double extRing_height = 62.70 * mm;
    G4double extRing_R_in = 33.50 * mm;
    G4double extRing_thick = 6.79 * mm;
    G4double extRing_R_out = extRing_R_in + extRing_thick;
    G4double SupRing_height = 6.10 * mm;
    G4double SupRing_R_in = 29.10 * mm;
    G4double SupRing_thick = 4.40 * mm;
    G4double SupRing_R_out = SupRing_R_in + SupRing_thick;
    G4double SupRing_z_center = extRing_z_center + extRing_height * 0.5 - SupRing_height * 0.5;
    G4double hexPlate_z_center = SupRing_z_center + (SupRing_height * 0.5) + (hexPlate_height * 0.5);
    G4double V_true_hexPlate = 9794.5468 * mm3;
    G4double V_simp_hexPlate = 19692.9638 * mm3;
    G4double density_hexPlate_base = tmp->GetDensity();
    G4double density_hexPlate_adj = density_hexPlate_base * (V_true_hexPlate / V_simp_hexPlate);
    G4double eps = 0.01 * mm;
    G4double PEEK_total_height = 7.50 * mm;
    G4double PEEK_mother_Rout = 49.00 * mm;
    G4double sub_R_bot = 42.77 * mm;
    G4double sub_R_top = 33.83 * mm;
    G4double sub_H = 2 * mm + eps;
    G4double base_thick = 2.00 * mm;
    G4double cone_H = 4.5 * mm;
    G4double bevel_H = 0.81 * mm;
    G4double collar_H = 3* mm;
    G4double rel_z_base = -PEEK_total_height/2.0 + base_thick/2.0;
    G4double rel_z_cone = rel_z_base + base_thick/2.0 + cone_H/2.0;
    G4double rel_z_bevel = rel_z_base + base_thick/2.0 + cone_H + bevel_H/2.0;
    G4double rel_z_collar = rel_z_base + base_thick/2.0 + cone_H + collar_H/2.0;
    G4double z_world = 10.0 * mm;
    G4double z_PEEK_Mother = 2.66 * mm + PEEK_total_height / 2.0;
    G4double nbTube1_height = 24.00 * mm;
    G4double Nb_Assembly_Rout = 54.48 * mm;
    G4double flare_height = 3.98 * mm;
    G4double Nb_Assembly_H = 220.0 * mm;
    G4double nbTube1_rel_z = -Nb_Assembly_H/2.0 + nbTube1_height/2.0;
    G4double nbTube1_R_in = 10.00 * mm;
    G4double nbTube1_R_out = 10.50 * mm;
    G4double flare_rel_z = nbTube1_rel_z + nbTube1_height/2.0 + flare_height/2.0;
    G4double fpa_z_shift = -150.0 * mm; // posizione mother criophy  rispetto a FPA
    G4double Nb_Assembly_z_world_shift = -118.9 * mm + (Nb_Assembly_H/2.0 - nbTube1_height/2.0);
    G4double Nb_Assembly_z_world = 0;
    G4double extMother_Z_world_shift = - 37 * mm; // -37 per allineare il cryophi con fpa shell
    G4double extMother_Z_world = -1 * mm + extMother_Z_world_shift; // -37 per allineare il cryophi con fpa shell
    G4double extMother_H    = 270.00 * mm; 
    G4double extMother_Rout = 87.50 * mm; 
    G4double cryoTube1_H    = 33.00 * mm; 
    G4double cryoTube1_Rin  = 17.00 * mm; 
    G4double cryoTube1_Rout = 18.00 * mm; 
    G4double cryoTube1_z_rel = -110.5 * mm; 
    G4double cryoFlange1_H    = 1.00 * mm; 
    G4double cryoFlange1_Rin  = 18.00 * mm; 
    G4double cryoFlange1_Rout = 87.50 * mm; 
    G4double cryoFlange1_z_rel = cryoTube1_z_rel + cryoTube1_H/2.0 + cryoFlange1_H/2.0; 
    G4double cryoRing_H    = 36. * mm; 
    G4double cryoRing_Rin  = 75.00 * mm; 
    G4double cryoRing_Rout = 76.00 * mm; 
    G4double cryoRing_z_rel = cryoFlange1_z_rel + (cryoFlange1_H + cryoRing_H) / 2.0; 
    G4double cryoMainTube_H    = 121.06 * mm; //
    G4double cryoMainTube_Rin  = 76.00 * mm;  //
    G4double cryoMainTube_Rout = 77.21 * mm;  //
    G4double cryoMainTube_z_rel = cryoFlange1_z_rel + (cryoFlange1_H / 2.0) + (cryoMainTube_H / 2.0);
    G4double cryoCone_H       = 19.70 * mm; //
    G4double cryoCone_Rin_bot = 76.00 * mm; //
    G4double cryoCone_Rout_bot= 77.20 * mm; //
    G4double cryoCone_Rin_top = 31.90 * mm; //
    G4double cryoCone_Rout_top= 32.80 * mm; //
    G4double cryoCone_z_rel = cryoMainTube_z_rel + cryoMainTube_H/2.0 + cryoCone_H/2.0; 
    G4double cryoTopTube_H    = 78.02 * mm; 
    G4double cryoTopTube_Rin  = 31.85 * mm; 
    G4double cryoTopTube_Rout = 32.85 * mm; 
    G4double cryoTopTube_z_rel = cryoCone_z_rel + (cryoCone_H / 2.0) + (cryoTopTube_H / 2.0);
    G4double funnel_Rin = 14.13 * mm;
    G4double funnel_Rout = 46.96 * mm;
    G4double funnel_H = 2.87 * mm;
    G4double funnel_t = 0.50 * mm;
    G4double m_funnel = (funnel_Rout - funnel_Rin) / (funnel_H - funnel_t);
    G4double z_p0 = -funnel_H/2.0;
    G4double z_p1 = -funnel_H/2.0 + funnel_t;
    G4double z_p2 = funnel_H/2.0 - funnel_t;
    G4double z_p3 = funnel_H/2.0;
    G4double funnel_z_center = flare_rel_z + flare_height/2.0 + funnel_H/2.0;
    G4double joint_HTotal = 4.25 * mm;
    G4double joint_HBase = 0.50 * mm;
    G4double joint_Rin_bot = 47.00 * mm;
    G4double joint_Rin_top = 51.48 * mm;
    G4double joint_Rout_top = 52.62 * mm;
    G4double joint_thick = joint_Rout_top - joint_Rin_top;
    G4double joint_z_center = funnel_z_center + funnel_H/2.0 + joint_HTotal/2.0;
    G4double upperJoint_HTotal = 4.52 * mm;
    G4double upperJoint_Rin_bot = 51.52 * mm;
    G4double upperJoint_Rout_bot = 52.66 * mm;
    G4double upperJoint_Rout_top = 54.52 * mm;
    G4double upperJoint_thick = upperJoint_Rout_bot - upperJoint_Rin_bot;
    G4double upperJoint_Rin_top = upperJoint_Rout_top - upperJoint_thick;
    G4double upperJoint_z_center = joint_z_center + joint_HTotal/2.0 + upperJoint_HTotal/2.0;
    G4double nbTube_seg_height = 5.58 * mm;
    G4double nbTube_seg_Rin = 51.50 * mm;
    G4double nbTube_seg_Rout = 54.52 * mm;
    G4double nbTube_seg_z_center = upperJoint_z_center + upperJoint_HTotal/2.0 + nbTube_seg_height/2.0;
    G4double nbTube_seg2_height = 2.00 * mm;
    G4double nbTube_seg2_Rin = 51.52 * mm;
    G4double nbTube_seg2_Rout = 53.27 * mm;
    G4double nbTube_seg2_z_center = nbTube_seg_z_center + nbTube_seg_height/2.0 + nbTube_seg2_height/2.0;
    G4double nbTube_seg3_height = 5.15 * mm;
    G4double nbTube_seg3_Rin = 52.02 * mm;
    G4double nbTube_seg3_Rout = 54.52 * mm;
    G4double nbTube_seg3_z_center = nbTube_seg2_z_center + nbTube_seg2_height/2.0 + nbTube_seg3_height/2.0;
    G4double nbTube_seg4_height = 76.96 * mm;
    G4double nbTube_seg4_Rin = 51.52 * mm;
    G4double nbTube_seg4_Rout = 52.02 * mm;
    G4double nbTube_seg4_z_center = nbTube_seg3_z_center + nbTube_seg3_height/2.0 + nbTube_seg4_height/2.0;
    G4double flare2_height = 4.05 * mm;
    G4double flare2_Rin_bot = 51.52 * mm;
    G4double flare2_Rout_bot = 52.02 * mm;
    G4double flare2_Rin_top = 49.50 * mm;
    G4double flare2_Rout_top = 50.24 * mm;
    G4double flare2_z_center = nbTube_seg4_z_center + nbTube_seg4_height/2.0 + flare2_height/2.0;
    G4double flare3_height = 6.65 * mm;
    G4double flare3_Rin_bot = 49.50 * mm;
    G4double flare3_Rout_bot = 50.24 * mm;
    G4double flare3_Rin_top = 42.25 * mm;
    G4double flare3_Rout_top = 42.99 * mm;
    G4double flare3_z_center = flare2_z_center + flare2_height/2.0 + flare3_height/2.0;
    G4double cap_height = 1.00 * mm;
    G4double cap_Rin = 13.67 * mm;
    G4double cap_Rout_bot = 42.99 * mm;
    G4double cap_Rout_top = 41.90 * mm;
    G4double cap_z_center = flare3_z_center + flare3_height/2.0 + cap_height/2.0;
    G4double triple_H = 39.00 * mm;
    G4double nb_Rin_bot = 14.05 * mm;
    G4double nb_Rout_bot = 14.40 * mm;
    G4double nb_Rin_top = 18.98 * mm;
    G4double nb_Rout_top = 19.31 * mm;
    G4double au_thickness = 0.01 * mm;
    G4double peek_thickness = 0.25 * mm;
    G4double triple_z_center = cap_z_center + cap_height/2.0 + triple_H/2.0;
    G4double lastNbTube_H = 5.00 * mm;
    G4double lastNbTube_Rin = 19.35 * mm;
    G4double lastNbTube_Rout = 26.85 * mm;
    G4double lastNbTube_z_center = triple_z_center + triple_H/2.0 + lastNbTube_H/2.0;
    G4double fin_base = 24.43 * mm;
    G4double fin_height = 22.48 * mm;
    G4double fin_thick = 1.50 * mm;
    G4double fin_dist = 17.34 * mm;
    G4double fin_z_base = cap_z_center + (cap_height * 0.5);
    G4double V_true_ringShield = 125800.54 * mm3; 
    G4double V_simp_ringShield = 363262.99 * mm3; 
    G4double ringShield_H    = 48.3 * mm;  //
    G4double ringShield_Rin  = 53.5 * mm;  //
    G4double ringShield_Rout = 72.5 * mm;  //
    G4double supTube_H    = 64.5 * mm;
    G4double supTube_Rin  = 12.0 * mm;
    G4double supTube_Rout = 13.3 * mm;
    G4double flare_bottom_world = Nb_Assembly_z_world + flare_rel_z - (flare_height * 0.5);
    G4double contact_Z_rel = flare_bottom_world - extMother_Z_world;
    G4double supTube_z_center = contact_Z_rel - (supTube_H * 0.5) - 2.4 *mm;
    G4double arm_L = 58.2 * mm;
    G4double arm_W = 14.3 * mm;
    G4double arm_T = 2.9 * mm; 
    G4double arm_z_center = contact_Z_rel - (arm_T * 0.5) - 2.4 *mm;
    G4double tube_ratio = 6987.4949 / 6485.116; //
    G4double arm_ratio = 2593.7789 / 2434.93758; //
    G4double subBase_X = 10.0 * mm; //
    G4double subBase_Y = 5.0 * mm;  //
    G4double subBase_Z = 15.0 * mm; //
    G4double subTube_H = 59.9 * mm; //
    G4double subTube_Rin_bot = 0.9 * mm; //
    G4double subTube_Rout_bot = 2.4 * mm; //
    G4double subTube_Rin_top = 7.4 * mm; //
    G4double subTube_Rout_top = 8.2 * mm; //
    G4double subFunnel_H = 28.9 * mm; //
    G4double subFunnel_Rin_bot = 7.4 * mm; //
    G4double subFunnel_Rout_bot = 8.2 * mm; //
    G4double subFunnel_Rin_top = 23.7 * mm; //
    G4double subFunnel_Rout_top = 28.6 * mm; //
    G4double series_gap = 1.1 * mm;      
    G4double bottom_offset = 4.3 * mm;
    G4double subBase_z_center = supTube_z_center - (supTube_H * 0.5) + bottom_offset + (subBase_Z / 2.0);
    G4double subTube_z_center = subBase_z_center + subBase_Z/2.0 + series_gap + (subTube_H / 2.0);
    G4double subFunnel_z_center = subTube_z_center + subTube_H/2.0 + series_gap + subFunnel_H/2.0;
    G4double fpaMother_H    = 683.00 * mm; 
    G4double fpaMother_Rout = 262.50 * mm; 
    G4double z_shift_internal = 159.237 * mm; 
    G4double extMother_pos_z = z_shift_internal - (-39.507 * mm); // cryoMainTube_Phys è piazzato a z = -39.507 dentro extMother_log.
    G4double fpa_z_world = 0.0 * mm; // posizione mother FPA 
    G4double plateThick = 8.0 * mm;
    G4double fpaPlate_z_rel   = - 175 * mm; // posizione della piastra di supporto FPA rispetto alla mother FPA 
    G4double V_true_fpaBase = 174844.84 * mm3; 
    G4double V_simp_fpaBase = 1321203.1 * mm3; 
    G4double fpaBase_H    = 22.0 * mm; 
    G4double fpaBase_Rin  = 22.0 * mm; 
    G4double fpaBase_Rout = 140.0 * mm; 
    G4double fpaBase_z_rel = fpaPlate_z_rel + plateThick/2.0 + fpaBase_H/2.0; // Posizione Z relativa a extMother_log
    G4double triThick = 10.0 * mm; 
    G4double frame_radial_dist = 85.48 * mm; // Distanza dal centro per i telai
    G4double box_radial_dist   = - 99.13 * mm; // Distanza per le scatole
    //G4double frame_z_center = - 35.0 * mm; // Quota per i telai //allineato con shell
    G4double box_z_center   = - 24.5 * mm; // Quota per le scatole
    G4double fpaBaseThick = 4.6 * mm;
    G4double fpaShellTopThick = 2.0 * mm;
    G4double topHoleRadius = 30.0 * mm;
    G4double fpaHexBase_z_rel = fpaBase_z_rel + fpaBase_H /2.0 + fpaBaseThick/2.0; //Posizione Z relativa a extMother_log
    G4double shell_H = 194.4 * mm; 
    G4double fpaNeck_H    = 35.9 * mm; //
    G4double fpaNeck2_H    = 1.8 * mm; //
    G4double fpaNeck_RinTop  = 30.0 * mm; //
    G4double fpaNeck_Rin  = 37.5 * mm; //
    G4double fpaNeck_Rout = 39.0 * mm; //
    G4double shell_halfH = shell_H / 2.0;
    G4double fpaShell_z_rel = fpaHexBase_z_rel + fpaBaseThick/2.0 + shell_halfH;
    G4double shell_R1in  = 138.4 * mm; // Raggio interno fondo
    G4double shell_R1out = 141.1 * mm; // Raggio esterno fondo
    G4double shell_R2in  = 108.9 * mm; // Raggio interno cima
    G4double shell_R2out = 111.7 * mm; // Raggio esterno cima
    G4double fpaShellTop_z_rel = fpaShell_z_rel + shell_H/2.0 + fpaShellTopThick/2.0; //Posizione Z relativa a extMother_log
    G4double fpaNeck_z_rel = fpaShellTop_z_rel + fpaShellTopThick/2.0 + fpaNeck_H/2.0;
    G4double fpaNeck2_z_rel = fpaNeck_z_rel + fpaNeck_H/2.0 + fpaNeck2_H/2.0;
    G4double win_base = 195.7 * mm;
    G4double win_top  = 1.0 * mm; 
    G4double win_H    = (win_base /2. * pow(3,0.5)); 
    G4double radial_dist = 125.0 * mm; 
    G4double win_z_pos = -shell_H / 2.0 + 15.4 * mm + win_H / 2.0;
    G4double frame_z_center = win_z_pos + fpaShell_z_rel; 
    G4double FPAframeBox_halfThick = 26.9 / 2.0 * mm;
    G4double FPAframeBox_radial_dist = 158.85 * mm; 
    G4double FPAframeBox_z_offset = frame_z_center;
    G4double XXK_shield_H  = 244.0 * mm;
    G4double XXK_shield_Rin    = 190.0 * mm;
    G4double XXK_shield_Rout   = 191.0 * mm;
    G4double XXK_base_H        = 1.0 * mm;
    G4double XXK_base_Rout     = 191.0 * mm;
    G4double gap_cryo_to_XXK_shield = 161.0 * mm;
    G4double cryoTube1_bottom = cryoTube1_z_rel - (cryoTube1_H / 2.0);
    G4double XXK_shield_top = cryoTube1_bottom - gap_cryo_to_XXK_shield;
    G4double XXK_shieldTube_z_pos = XXK_shield_top - (XXK_shield_H / 2.0);
    G4double XXK_shieldBase_z_pos = XXK_shield_top - XXK_shield_H - (XXK_base_H / 2.0);
    G4double XXK_outerMother_R = 262.5 * mm;
    G4double XXK_outerMother_H = 685.0 * mm;
    G4double cryoBottom = cryoTube1_z_rel - (cryoTube1_H / 2.0);
    G4double XXK_outerMother_shift = 63.5 * mm;
    //G4double XXK_outerMother_z_pos = cryoBottom - XXK_outerMother_shift; // Il centro è a 63.5 mm sotto il fondo di cryoTube1
    G4double XXK_outerMother_z_pos = 0.0 * mm; // Il centro è a 63.5 mm sotto il fondo di cryoTube1
    G4double XXK_shieldTube_shift = 161.0 * mm; // La cima dello schermo è a 161 mm dal cryoBottom. 
    G4double local_shield_top = -(XXK_shieldTube_shift - XXK_outerMother_shift);
    G4double XXK_local_tube_z = local_shield_top - (XXK_shield_H / 2.0);
    G4double XXK_local_base_z = local_shield_top - XXK_shield_H - (XXK_base_H / 2.0);
    G4double plate_Rin  = 39.1 * mm;
    G4double plate_Rout = 165.0 * mm;
    G4double plate_H    = 12.0 * mm;
    G4double rim_Rin  = 249.0 * mm;
    G4double rim_Rout = 262.5 * mm;
    G4double rim_H    = 41.0 * mm;
    G4double baseRing_Rin  = 130.0 * mm;
    G4double baseRing_Rout = 262.5 * mm;
    G4double baseRing_H    = 8.0 * mm;
    G4double plate_z_pos = XXK_local_tube_z + XXK_shield_H / 2.0 ; 
    G4double rim_z_pos = plate_z_pos + (plate_H / 2.0) + (rim_H / 2.0); 
    G4double XXK_baseRing_z_pos = rim_z_pos + rim_H / 2.0 - baseRing_H / 2.0;
    G4double XXK_cone_H     = 392.0 * mm;
    G4double XXK_cone_R1in  = 237.5 * mm; // Bottom
    G4double XXK_cone_R1out = 238.5 * mm; // Bottom
    G4double XXK_cone_R2in  = 172.5 * mm; // Top
    G4double XXK_cone_R2out = 173.2 * mm; // Top
    G4double cone_z_pos = XXK_baseRing_z_pos + baseRing_H/2.0 + XXK_cone_H/2.0;
    G4double XXK_topCap_Rin  = 30.0 * mm;
    G4double XXK_topCap_Rout = 173.2 * mm;
    G4double XXK_topCap_H    = 1.0 * mm;
    G4double topCap_z_pos = cone_z_pos + (XXK_cone_H / 2.0) + (XXK_topCap_H / 2.0);
    G4double topCap_upper_surface = topCap_z_pos + (XXK_topCap_H / 2.0);
    G4double gap_to_outer_lid = 36.6 * mm;
    G4double vessel_Rin      = 348.0 * mm;
    G4double vessel_Rout     = 349.0 * mm;
    G4double vessel_H        = 757.1 * mm; // Altezza del tubo cilindrico
    G4double vessel_lid_H    = 1.0 * mm;   // Spessore dei coperchi
    G4double vessel_lid_Rin  = 60.7 * mm;  // Foro nel coperchio superiore
    G4double outer_assembly_top_Z = topCap_upper_surface + gap_to_outer_lid + vessel_lid_H;
    G4double vesselTopLid_z = outer_assembly_top_Z - (vessel_lid_H / 2.0);
    G4double vesselTube_z   = outer_assembly_top_Z - vessel_lid_H - (vessel_H / 2.0);
    G4double vesselBotLid_z = outer_assembly_top_Z - vessel_lid_H - vessel_H - (vessel_lid_H / 2.0);
    G4double vesselTop_upper_surface = vesselTopLid_z + (vessel_lid_H / 2.0);
    G4double gap_to_ZZK = 19.6 * mm; //
    G4double ZZK_inner_ceiling_Z = vesselTop_upper_surface + gap_to_ZZK;
    G4double ZZK_tube_Rin    = 470.0 * mm;
    G4double ZZK_tube_Rout   = 473.0 * mm;
    G4double ZZK_tube_H      = 795.7 * mm;
    G4double ZZK_topLid_H    = 4.0 * mm;
    G4double ZZK_topLid_Rin  = 63.1 * mm;
    G4double ZZK_botLid_H    = 3.0 * mm;
    G4double ZZK_topLid_z = ZZK_inner_ceiling_Z + (ZZK_topLid_H / 2.0);
    G4double ZZK_tube_z   = ZZK_inner_ceiling_Z - (ZZK_tube_H / 2.0);
    G4double ZZK_botLid_z = ZZK_inner_ceiling_Z - ZZK_tube_H - (ZZK_botLid_H / 2.0);
    G4double filter1_H       = 56.0 * mm;
    G4double filter1_Rin     = 73.5 * mm;
    G4double filter1_RoutTop = 105.0 * mm;
    G4double filter1_RoutBot = 94.5 * mm; 
    G4double filter1_z_pos = ZZK_inner_ceiling_Z + ZZK_topLid_H / 2.0 + filter1_H / 2.0;
    G4double filter2_H    = 217.0 * mm;
    G4double filter2_Rin  = 96.6 * mm;
    G4double filter2_Rout = 105.0 * mm;
    G4double filter2_z_pos = filter1_z_pos + (filter1_H / 2.0) + (filter2_H / 2.0);
    G4double cryoMother_R = 473.0 * mm;
    G4double cryoMother_H = 1075.7 * mm;
    G4double z_xifu_rel = 334.35 * mm;    //(Z superficie Xifu = 334.35 mm nel world senza shift)
    G4double cryoMother_z_pos = topCap_z_pos + XXK_topCap_H / 2.0 + 333.2*mm - (cryoMother_H / 2.0) - z_xifu_rel; // Posizione Z del centro del cryoMother nel world, spostato in modo che la superficie di Xifu sia a z=0 nel world.










  //------------------ Get WORLD Logical Volume ----------------------------------------

  //G4LogicalVolume* WorldLogVol = fParser.GetVolume("worldVOL");

    G4Box* WorldVol_box = new G4Box("WorldVol",expHall_x,expHall_y,expHall_z);
    WorldLogVol = new G4LogicalVolume(WorldVol_box, G4_Galactic,"WorldVol",0,0,0);
    WorldVol_phys = new G4PVPlacement(0,G4ThreeVector(),WorldLogVol,"WorldVol",0,false,0);


    
// ----------------------------------------------------------------------------------
// ---------------------------- Cryostat Mother Volume  -----------------------------
// ----------------------------------------------------------------------------------

// --- 2. Definizione del Solido e Logico ---
G4Tubs* cryoMother_solid = new G4Tubs("CryoMother_Solid",
                                      0.0 * mm, cryoMother_R,
                                      cryoMother_H / 2.0,
                                      0.0 * deg, 360.0 * deg);

G4LogicalVolume* cryoMother_log = new G4LogicalVolume(cryoMother_solid, 
                                                      G4_Galactic, // Materiale di riempimento
                                                      "CryoMother_Log");

// --- 3. Associazione alla Regione Esterna ---
ExternalRegion->AddRootLogicalVolume(cryoMother_log);

// --- 4.Posizione Z nel World ---
new G4PVPlacement(0, G4ThreeVector(0, 0, cryoMother_z_pos),
                  cryoMother_log, "CryoMother_Phys",
                  WorldLogVol, false, 0, true);

// ----------------------------------------------------------------------------------
// -------------------- Volume Madre dello shield XXK --------------------------
// ----------------------------------------------------------------------------------

G4Tubs* XXK_outerMother_solid = new G4Tubs("XXK_OuterMother_Solid",
                                           0.0 * mm, XXK_outerMother_R,
                                           XXK_outerMother_H / 2.0,
                                           0.0 * deg, 360.0 * deg);

G4LogicalVolume* XXK_outerMother_log = new G4LogicalVolume(XXK_outerMother_solid, 
                                                           G4_Galactic, // Materiale di fondo
                                                           "XXK_OuterMother_Log");

XXK_outerMother_log->SetRegion(ExternalRegion);
ExternalRegion->AddRootLogicalVolume(XXK_outerMother_log);

new G4PVPlacement(0, G4ThreeVector(0, 0, XXK_outerMother_z_pos),
                  XXK_outerMother_log, "XXK_OuterMother_Phys",
                  cryoMother_log, false, 0, true);

// ----------------------------------------------------------------------------------
// ----------------------- FPA Assembly Mother Volume -------------------------------
// ----------------------------------------------------------------------------------

// 2. Definizione del Solido
G4Tubs* fpaMother_solid = new G4Tubs("FPA_Mother_Solid",
                                      0.0 * mm,           // Raggio interno
                                      fpaMother_Rout,     // Raggio esterno (R262.5)
                                      fpaMother_H / 2.0,  // Metà altezza (341.5)
                                      0.0 * deg, 360.0 * deg);

// 3. Volume Logico
G4LogicalVolume* fpaMother_log = new G4LogicalVolume(fpaMother_solid, 
                                                     G4_Galactic, 
                                                     "FPA_Mother_Log");

// 4.  Posizionamento
G4VPhysicalVolume* fpa_phys = new G4PVPlacement(0, 
                                                G4ThreeVector(0, 0, fpa_z_world + XXK_outerMother_shift + XXK_shieldTube_shift + 10 * mm), 
                                                fpaMother_log, 
                                                "FPA_Mother_Phys", 
                                                XXK_outerMother_log, 
                                                false, 
                                                0, 
                                                true);

// 7. Regione
IntermediateRegion->AddRootLogicalVolume(fpaMother_log);

// ----------------------------------------------------------------------------------
// -----------------------  Cryophi Mother Volume -------------------------------
// ----------------------------------------------------------------------------------

// 2. Definizione del Solido (Cilindro pieno per contenere tutto)
G4Tubs* extMother_solid = new G4Tubs("ExternalShield_Mother_Solid",
                                      0.0 * mm,           // Raggio interno
                                      extMother_Rout,     // Raggio esterno (R87.50)
                                      extMother_H / 2.0,  // Metà altezza (127.0)
                                      0.0 * deg, 360.0 * deg);

// 3. Volume Logico
G4LogicalVolume* extMother_log = new G4LogicalVolume(extMother_solid, 
                                                     G4_Galactic, 
                                                     "ExternalShield_Mother_Log");


new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, extMother_Z_world), 
                  extMother_log, 
                  "ExternalShield_Mother_Phys", 
                  fpaMother_log, 
                  false, 
                  0, 
                  true);

// 5. Assegnazione alla Regione 
IntermediateRegion->AddRootLogicalVolume(extMother_log);

// Rendi il contenitore invisibile per vedere i pezzi interni
extMother_log->SetVisAttributes(G4VisAttributes::GetInvisible());

// Mother Nb Volume Solid
G4Tubs* Nb_Assembly_solid = new G4Tubs("Nb_Assembly_Solid", 
                                      0.0, Nb_Assembly_Rout, 
                                      Nb_Assembly_H/2.0, 
                                      0.0*deg, 360.0*deg);

G4LogicalVolume* Nb_Assembly_log = new G4LogicalVolume(Nb_Assembly_solid, 
                                                     G4_Galactic, 
                                                     "Nb_Assembly_Log");



    //------------------ Detector parameterisation ----------------------------------------

    G4int numSide=6;
    G4int numZPlanes=2;
    G4String pName="XifuAu";
    G4double zPlane[2]={-array_HalfThickness,array_HalfThickness};
    G4double rInner[2]={0,0};

    G4double rOuter[2]={ 6.8*mm, 6.8*mm};//apothem


   G4Polyhedra* Xifu_hex = new G4Polyhedra(pName,
	phiStart,
	phiTotal,
	numSide,
	numZPlanes,
	zPlane,
	rInner,
	rOuter );   
    
    Xifu_log =new G4LogicalVolume(Xifu_hex,G4_Galactic,"Xifu");   
    
    Xifu_phys=new G4PVPlacement(0, G4ThreeVector(XifuPos_x,XifuPos_y,XifuPos_z+0.0001*um),Xifu_log,"Xifu",Nb_Assembly_log, false, 0);

// La superficie top di Xifu coincide con z = 0 nel frame di Nb_Assembly, calcolo la posizione Z di questa superficie nel frame del mondo:
    G4double z_surface =
    cryoMother_z_pos
  + XXK_outerMother_z_pos
  + (fpa_z_world + XXK_outerMother_shift + XXK_shieldTube_shift + 10 * mm)
  + extMother_Z_world;

// G4cout << "\n\n\n\n\n Z superficie Xifu = " << z_surface/mm << " mm\n\n\n\n" << G4endl; 
// Z superficie Xifu = 334.35 mm ---> confermato che è a z=0 nel world dopo aver shiftato il cryoMother.


  // Create the main array element box
  G4Box* arrayelement_box = new G4Box("arrayelement_box", arrayelement_size * 0.5, arrayelement_size * 0.5, arrayelement_thickness * 0.5);
  G4LogicalVolume* arrayelement_log = new G4LogicalVolume(arrayelement_box, G4_Galactic, "arrayelement");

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
//G4cout << "\n\n\n\n\nFondo dell'assorbitore: Z = " << TES_z <<endl<<endl<<endl;

 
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

G4int numSide_ACD = 6;
G4int numZPlanes_ACD = 2;

G4double zPlane_ACD[2] = {-ACD_Mother_Z_Half, ACD_Mother_Z_Half};
G4double rInner_ACD[2] = {0, 0};
G4double rOuter_ACD[2] = {ACD_Mother_apothem, ACD_Mother_apothem}; 

G4Polyhedra* ACD_Mother_Solid = new G4Polyhedra("ACD_Mother_Solid",
                                                phiStart_ACD,
                                                phiTotal_ACD,
                                                numSide_ACD,
                                                numZPlanes_ACD,
                                                zPlane_ACD,
                                                rInner_ACD,
                                                rOuter_ACD);

G4LogicalVolume* ACD_Mother_Log = new G4LogicalVolume(ACD_Mother_Solid, G4_Galactic, "ACD_Mother_Log");

// Piazzamento nel World
new G4PVPlacement(0, G4ThreeVector(0, 0, ACDarrayPos_z), ACD_Mother_Log, "ACD_Mother_Phys", Nb_Assembly_log, false, 0);
ACD_Mother_Log->SetVisAttributes(G4VisAttributes::Invisible);

//pixel cryoac
  G4Trap* inACDpxl = new G4Trap("inACDpxl", 
			  inACDthickness, 
			  inpxlheight,
			  inpxlwideside, 
			  inpxlshortside);

  inACDpxl_log =new G4LogicalVolume(inACDpxl,Si,"inACDpxl");

  G4RotationMatrix rotm  = G4RotationMatrix();//pxl1



   inACDpxl_phys=new G4PVPlacement(0, G4ThreeVector(ACDarrayPos1_x,ACDarrayPos1_y,0),inACDpxl_log,"1",ACD_Mother_Log, false, 0);

//pxl2

    rotm.rotateZ(180*deg);     G4ThreeVector position2 = G4ThreeVector(ACDarrayPos2_x,ACDarrayPos2_y,0);
    G4Transform3D transform2 = G4Transform3D(rotm,position2);
  inACDpxl_phys=new G4PVPlacement(transform2,inACDpxl_log,"2",ACD_Mother_Log, false, 0);

//pxl3
    rotm.rotateY(180*deg);     G4ThreeVector position3 = G4ThreeVector(ACDarrayPos3_x,ACDarrayPos3_y,0);
    G4Transform3D transform3 = G4Transform3D(rotm,position3);

   inACDpxl_phys=new G4PVPlacement(transform3,inACDpxl_log,"3",ACD_Mother_Log, false, 0);

//pxl4
    rotm.rotateZ(180*deg);     G4ThreeVector position4 = G4ThreeVector(ACDarrayPos4_x,ACDarrayPos4_y,0);
    G4Transform3D transform4 = G4Transform3D(rotm,position4);

   inACDpxl_phys=new G4PVPlacement(transform4,inACDpxl_log,"4",ACD_Mother_Log, false, 0);
// ----------------------------------------------------------------------------------
// -------------------- Define  ACD outer array ------------------------------------------
// ----------------------------------------------------------------------------------


G4Trap* ACDpxl = new G4Trap("ACDpxl", 
			ACDthickness, 
			pxlheight,
			pxlwideside, 
			pxlshortside);   G4SubtractionSolid* ACDsub=new G4SubtractionSolid("ACDsubtraction",ACDpxl, inACDpxl);

  ACDpxl_log =new G4LogicalVolume(ACDsub,Si,"ACDpxl");

//pxl1

   ACDpxl_phys=new G4PVPlacement(0, G4ThreeVector(ACDarrayPos1_x,ACDarrayPos1_y,0),ACDpxl_log,"1",ACD_Mother_Log, false, 0);

//pxl2

   ACDpxl_phys=new G4PVPlacement(transform2,ACDpxl_log,"2",ACD_Mother_Log, false, 0);

//pxl3

   ACDpxl_phys=new G4PVPlacement(transform3,ACDpxl_log,"3",ACD_Mother_Log, false, 0);

//pxl4

   ACDpxl_phys=new G4PVPlacement(transform4,ACDpxl_log,"4",ACD_Mother_Log, false, 0);
// CryoAC frame
G4double r_ext[2] = {frame_apothem_ext, frame_apothem_ext};
G4double r_int[2] = {frame_apothem_int, frame_apothem_int};
G4double z_p[2] = {-frame_thickness*0.5, frame_thickness*0.5};

G4Polyhedra* hex_ext = new G4Polyhedra("hex_ext", 0, 360*deg, 6, 2, z_p, r_int, r_ext);

// Volume Logico
G4LogicalVolume* frame_log = new G4LogicalVolume(hex_ext, Si, "ACD_Frame_Log");

// Volume fisico
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, 0), 
                  frame_log, 
                  "ACD_Frame_Phys", 
                  ACD_Mother_Log, 
                  false, 
                  0,
                  true);

InnerRegion->AddRootLogicalVolume(frame_log);// SM1 bracket

G4double SM1bracket_r_ext[2] = {SM1bracket_apothem_ext, SM1bracket_apothem_ext};
G4double SM1bracket_r_int[2] = {0, 0};
G4double SM1bracket_z_p[2] = {-SM1bracket_thickness*0.5, SM1bracket_thickness*0.5};

G4Polyhedra* SM1bracket = new G4Polyhedra("SM1bracket", 0, 360*deg, 6, 2, SM1bracket_z_p, SM1bracket_r_int, SM1bracket_r_ext);

// Volume Logico
G4LogicalVolume* SM1bracket_log = new G4LogicalVolume(SM1bracket, tmp, "SM1bracket_Log");

// Volume fisico
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, ACDarrayPos_z - ACDthickness*0.5 - SM1bracket_cryoacdistance - SM1bracket_thickness*0.5), 
                  SM1bracket_log, 
                  "SM1bracket_Phys", 
                  Nb_Assembly_log, 
                  false, 
                  0,
                  true);

InnerRegion->AddRootLogicalVolume(SM1bracket_log);

// piece 2

G4double SM1bracket_2_r_ext[2] = {SM1bracket_2_apothem_ext, SM1bracket_2_apothem_ext};
G4double SM1bracket_2_r_int[2] = {SM1bracket_2_apothem_int, SM1bracket_2_apothem_int};
G4double SM1bracket_2_z_p[2] = {-SM1bracket_2_thickness*0.5, SM1bracket_2_thickness*0.5};

G4Polyhedra* SM1bracket_2 = new G4Polyhedra("SM1bracket_2", 0, 360*deg, 6, 2, SM1bracket_2_z_p, SM1bracket_2_r_int, SM1bracket_2_r_ext);

// Volume Logico
G4LogicalVolume* SM1bracket_2_log = new G4LogicalVolume(SM1bracket_2, tmp, "SM1bracket_2_Log");

// Volume fisico
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, ACDarrayPos_z - ACDthickness*0.5 - SM1bracket_2_thickness*0.5), 
                  SM1bracket_2_log, 
                  "SM1bracket_2_Phys", 
                  Nb_Assembly_log, 
                  false, 
                  0,
                  true);

InnerRegion->AddRootLogicalVolume(SM1bracket_2_log);// piece 3

G4double SM1bracket_3_r_ext[2] = {SM1bracket_3_apothem_ext, SM1bracket_3_apothem_ext};
G4double SM1bracket_3_r_int[2] = {SM1bracket_3_apothem_int, SM1bracket_3_apothem_int};
G4double SM1bracket_3_z_p[2] = {-SM1bracket_3_thickness*0.5, SM1bracket_3_thickness*0.5};

G4Polyhedra* SM1bracket_3 = new G4Polyhedra("SM1bracket_3", 0, 360*deg, 6, 2, SM1bracket_3_z_p, SM1bracket_3_r_int, SM1bracket_3_r_ext);

// Volume Logico
G4LogicalVolume* SM1bracket_3_log = new G4LogicalVolume(SM1bracket_3, tmp, "SM1bracket_3_Log");

// Volume fisico
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, hexPlate_z_center - hexPlate_thick * 0.5 - SM1bracket_3_thickness * 0.5), 
                  SM1bracket_3_log, 
                  "SM1bracket_3_Phys", 
                  Nb_Assembly_log, 
                  false, 
                  0,
                  true);

InnerRegion->AddRootLogicalVolume(SM1bracket_3_log);

//piece 4

G4Box* SM1bracket_box = new G4Box("SM1bracket_box", SM1bracket_box_x*0.5, SM1bracket_box_y*0.5, SM1bracket_box_z*0.5);
G4LogicalVolume* SM1bracket_4_log = new G4LogicalVolume(SM1bracket_box, tmp, "SM1bracket_Box_Log");

// Initial position of the first box
G4ThreeVector pos0(0, -SM1bracket_2_apothem_int+SM1bracket_box_y*0.5, ACDarrayPos_z - ACDthickness * 0.5 - SM1bracket_box_z * 0.5);

for (G4int i = 0; i < 3; i++) {
  // Calculate rotation angle: 0, 120, 240 degrees
  G4double localAngle = i * 120 * deg;

  // Create a rotation matrix
  G4RotationMatrix* rot = new G4RotationMatrix();
  rot->rotateZ(localAngle); // Rotate around Z axis

  // Rotate the position vector as well to maintain symmetry around the center
  G4ThreeVector movedPos = pos0;
  movedPos.rotateZ(-localAngle);

  G4String physName = "SM1bracket_Phys";

  // Placement
  new G4PVPlacement(rot,            // Rotation
            movedPos,       // Position
            SM1bracket_4_log, // Logical volume
            physName,       // Name
            Nb_Assembly_log,    // Mother volume
            false,          // No boolean operation
            i,              // Copy number
            true);          // Overlap check
}

InnerRegion->AddRootLogicalVolume(SM1bracket_4_log);// --- Parameters for the TES Surround TES_support ---

 // Matches Xifu_hex apothem

// --- 1. Create the outer circular plate ---
G4Tubs* outer_disk = new G4Tubs("TES_support", 
                                0.0,            // Inner radius
                                TES_support_R_ext,   // Outer radius
                                TES_support_thick/2, // Half-thickness
                                0.0*deg,        // Start angle
                                360.0*deg);     // Spanning angle

// --- 2. Create the hexagonal hole ---
G4double z_hole[2] = {-TES_support_thick, TES_support_thick}; // Slightly taller to ensure clean subtraction
G4double r_in_hole[2] = {0, 0};
G4double r_out_hole[2] = {TES_support_inner_apothem, TES_support_inner_apothem};

G4Polyhedra* hex_hole = new G4Polyhedra("TES_support_Hex_Hole", 0, 360*deg, 6, 2, 
                                        z_hole, r_in_hole, r_out_hole);

// --- 3. Subtract the hexagon from the disk ---
G4SubtractionSolid* TES_support_solid = new G4SubtractionSolid("TES_Surround_TES_support", 
                                                          outer_disk, 
                                                          hex_hole);

G4LogicalVolume* TES_support_log = new G4LogicalVolume(TES_support_solid, tmp, "TES_support_Log");

// --- 4. Placement in World ---
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, TES_support_z_pos), 
                  TES_support_log, 
                  "TES_support_Phys", 
                  Nb_Assembly_log, 
                  false, 
                  0, 
                  true); // Overlap check enabled

InnerRegion->AddRootLogicalVolume(TES_support_log);

// ----------------------------------------------------------------------------------
// ------------------------- Define  Irregular Solids --------------------------------
// ----------------------------------------------------------------------------------

// base material

 // Adjusted density ratio for the material to account for holes and gaps in the board structure
G4Material* tmp_adjusted  = new G4Material("tmp_adjusted", baseDensity * densityratio, 1);;
tmp_adjusted->AddElement(elAl, 100*perCent);

G4cout << "\n\n\n\n\n Sostituire con il materiale corretto!!!" << endl << endl << endl;

// --- 1. Define the 2D polygon vertices ---
std::vector<G4TwoVector> polygonVertices;
polygonVertices.push_back(G4TwoVector(11.41 * mm, -18.26 * mm));
polygonVertices.push_back(G4TwoVector(21.50 * mm,  -0.78 * mm));
polygonVertices.push_back(G4TwoVector(38.31 * mm,  -0.50 * mm));
polygonVertices.push_back(G4TwoVector(42.81 * mm,  -3.15 * mm));
polygonVertices.push_back(G4TwoVector(39.77 * mm, -16.96 * mm));
polygonVertices.push_back(G4TwoVector(34.70 * mm, -25.78 * mm));
polygonVertices.push_back(G4TwoVector(24.14 * mm, -35.52 * mm));
polygonVertices.push_back(G4TwoVector(20.33 * mm, -33.69 * mm));

// --- 2. Define the extrusion parameters ---

 

// Define z-planes (offset and scale can be used for tapered shapes, not needed here)
std::vector<G4ExtrudedSolid::ZSection> zSections;
zSections.push_back(G4ExtrudedSolid::ZSection(-BoardThickness*0.5, G4TwoVector(0,0), 1.0));
zSections.push_back(G4ExtrudedSolid::ZSection( BoardThickness*0.5, G4TwoVector(0,0), 1.0));

// --- 3. Create the Extruded Solid ---
G4ExtrudedSolid* Board_Solid = new G4ExtrudedSolid("Board_Solid",
                                                       polygonVertices,
                                                       zSections);

// --- 4. Create the Logical Volume (using 'tmp' material) ---
G4LogicalVolume* Board_Log = new G4LogicalVolume(Board_Solid,
                                                     tmp_adjusted, 
                                                     "Board_log");

// --- 5. Place the copies with specific rotations  --- // Position just above the TES support

G4double angles[] = {0*deg, 60*deg, 180*deg, 240*deg};

for (G4int i = 0; i < 4; i++) {    
    // Create a unique rotation matrix for each copy
    G4RotationMatrix* rot = new G4RotationMatrix();
  rot->rotateZ(angles[i]); // Rotate the solid on its axis
    
    // Create a unique physical volume name
    G4String physName = "Board_Phys";
    
    // Placement
    new G4PVPlacement(rot,                // Rotation
                      G4ThreeVector(0,0,TES_support_z_pos + TES_support_thick*0.5 + BoardThickness*0.5), // Position remains at center
                      Board_Log,      // Logical volume
                      physName,           // Name
                      Nb_Assembly_log,        // Mother volume
                      false,              // No boolean operation
                      i,                  // Copy number
                      true);              // Geometric overlap check ENABLED
}

InnerRegion->AddRootLogicalVolume(Board_Log);

// ----------------------------------------------------------------------------------
// -------------------- Define Top Board Solids (0.52 mm) ---------------------------
// ----------------------------------------------------------------------------------

// --- 6. Define the extrusion parameters for the Top Boards ---

// Offset relative to the bottom boards

std::vector<G4ExtrudedSolid::ZSection> topZSections;
topZSections.push_back(G4ExtrudedSolid::ZSection(-TopBoardThickness*0.5, G4TwoVector(0,0), 1.0));
topZSections.push_back(G4ExtrudedSolid::ZSection( TopBoardThickness*0.5, G4TwoVector(0,0), 1.0));

// --- 7. Create the Top Extruded Solid ---
G4ExtrudedSolid* BoardTop_Solid = new G4ExtrudedSolid("BoardTop_Solid",
                                                       polygonVertices, 
                                                       topZSections);

G4LogicalVolume* BoardTop_Log = new G4LogicalVolume(BoardTop_Solid,
                                                     tmp_adjusted, 
                                                     "BoardTop_log");

// --- 8. Place the Top copies rotated and shifted along Z ---

// The new Z position is: original board Z + original board half-thickness + gap + top board half-thickness



for (G4int i = 0; i < 4; i++) {    
    G4RotationMatrix* rotTop = new G4RotationMatrix();
  rotTop->rotateZ(angles[i]);
    
    G4String physNameTop = "BoardTop_Phys";
    
    // Placement with Z offset
    new G4PVPlacement(rotTop,
                      G4ThreeVector(0, 0, BoardTopPos_z), 
                      BoardTop_Log,
                      physNameTop,
                      Nb_Assembly_log,
                      false,
                      i,
                      true); // Geometric overlap check ENABLED
}
InnerRegion->AddRootLogicalVolume(BoardTop_Log);
// ----------------------------------------------------------------------------------
// -------------------- Define Hexagonal solid with Density Adjustment -------------
// ----------------------------------------------------------------------------------

// --- 1. Material definition with density adjustment ---

// base material, in principle different from the one used for the board, but for now we can use the same and just adjust it with the volume ratio
// Adjusted density to account for the difference between the simplified solid and the actual volume of the structure

G4Material* tmp_adjusted2  = new G4Material("tmp_adjusted", density_solid_adj, 1);;
tmp_adjusted2->AddElement(elAl, 100*perCent);// --- 2. Geometry Parameters ---

G4double zPlanes_solid[2] = {-solid_height/2, solid_height/2}; // Z-planes positions relative to the center of the solid
// Define internal and external apothems 
G4double rInner_solid[2] = {solid_apo_in, solid_apo_in};
G4double rOuter_solid[2] = {solid_apo_out, solid_apo_out};

// --- 3. Solid and Logical Volume ---
G4Polyhedra* solid_solid = new G4Polyhedra("solid_Hex_Solid",
                                            0*deg, 360*deg, // Full rotation
                                            6,              // 6 sides (Hexagon)
                                            2,              // 2 Z-planes
                                            zPlanes_solid,
                                            rInner_solid,
                                            rOuter_solid);

G4LogicalVolume* solid_log = new G4LogicalVolume(solid_solid, tmp_adjusted2, "solid_Hex_Log");

// --- 4. Physical Placement ---
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, solid_z_center), 
                  solid_log, 
                  "solid_Hex_Phys", 
                  Nb_Assembly_log, 
                  false, 
                  0, 
                  true); // Overlap check ENABLED



IntermediateRegion->AddRootLogicalVolume(solid_log);// ----------------------------------------------------------------------------------
// -------------------- Define Hexagonal Shield 2 with Density Adjustment -----------
// ----------------------------------------------------------------------------------

// --- 1. Material definition with density adjustment ---
 // Adjusted density to keep mass constant

G4Material* tmp_adjusted3 = new G4Material("tmp_shield2_adj", density_sh2_adj, 1);
tmp_adjusted3->AddElement(elAl, 100*perCent);

// --- 2. Geometry Parameters ---

G4double zPlanes_sh2[2] = {-sh2_height/2, sh2_height/2}; // Z-planes relative to the center

// Define internal and external apothems (Polyhedra uses apothem directly)
G4double rInner_sh2[2] = {sh2_apo_in, sh2_apo_in};
G4double rOuter_sh2[2] = {sh2_apo_out, sh2_apo_out};

// --- 3. Solid and Logical Volume ---
G4Polyhedra* sh2_solid = new G4Polyhedra("shield2_Hex_Solid",
                                          0*deg, 360*deg, // Full rotation
                                          6,              // 6 sides (Hexagon)
                                          2,              // 2 Z-planes
                                          zPlanes_sh2,
                                          rInner_sh2,
                                          rOuter_sh2);

G4LogicalVolume* sh2_log = new G4LogicalVolume(sh2_solid, tmp_adjusted3, "shield2_Hex_Log");

// --- 4. Physical Placement ---
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, sh2_z_center), 
                  sh2_log, 
                  "shield2_Hex_Phys", 
                  Nb_Assembly_log, 
                  false, 
                  0, 
                  true); // Overlap check ENABLED

IntermediateRegion->AddRootLogicalVolume(sh2_log);

// ----------------------------------------------------------------------------------
// -------------------- Define Ring with Density Adjustment -------------------------
// ----------------------------------------------------------------------------------

// --- 1. Material definition with density adjustment for the Ring ---// base material, in principle different from the one used for the board, but for now we can use the same and just adjust it with the volume ratio
G4Material* tmp_ring = new G4Material("tmp_ring", density_ring_adj, 1);
tmp_ring->AddElement(elAl, 100*perCent);

// --- 2. Geometry Parameters (G4Tubs) ---// --- 3. Solid and Logical Volume ---
// G4Tubs: name, inner radius, outer radius, half-z, start angle, spanning angle
G4Tubs* ring_solid = new G4Tubs("Ring_Solid",
                               ring_R_in,
                               ring_R_out,
                               ring_height / 2.0,
                               0.0 * deg,
                               360.0 * deg);

G4LogicalVolume* ring_log = new G4LogicalVolume(ring_solid, tmp_ring, "Ring_Log");

// --- 4. Physical Placement ---
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, ring_z_center), 
                  ring_log, 
                  "Ring_Phys", 
                  Nb_Assembly_log, 
                  false, 
                  0, 
                  true); // Overlap check ENABLED


IntermediateRegion->AddRootLogicalVolume(ring_log);// ----------------------------------------------------------------------------------
// ---------------- Define External Ring with Density Adjustment (very simplified) --------------------
// ----------------------------------------------------------------------------------

// --- 1. Material definition with density adjustment for the External Ring ---
 
G4Material* tmp_extRing = new G4Material("tmp_extRing", density_extRing_adj, 1);
tmp_extRing->AddElement(elAl, 100*perCent);

// --- 2. Geometry Parameters ---

// --- 3. Solid and Logical Volume ---
// G4Tubs: name, inner radius, outer radius, half-z, start angle, spanning angle
G4Tubs* extRing_solid = new G4Tubs("ExternalRing_Solid",
                                   extRing_R_in,
                                   extRing_R_out,
                                   extRing_height / 2.0,
                                   0.0 * deg,
                                   360.0 * deg);

G4LogicalVolume* extRing_log = new G4LogicalVolume(extRing_solid, tmp_extRing, "ExternalRing_Log");

// --- 4. Physical Placement ---
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, extRing_z_center), 
                  extRing_log, 
                  "ExternalRing_Phys", 
                  Nb_Assembly_log, 
                  false, 
                  0, 
                  true); // Overlap check ENABLED

// --- 5. Region Assignment ---
IntermediateRegion->AddRootLogicalVolume(extRing_log);

// ----------------------------------------------------------------------------------
// -------------------- Define Support Ring ------------------------------------
// ----------------------------------------------------------------------------------

// --- 2. Geometry Parameters (G4Tubs) ---
  // Height // Inner radius  // Radial thickness



// --- 3. Solid and Logical Volume ---
G4Tubs* SupRing_solid = new G4Tubs("SupportRing_Solid",
                                   SupRing_R_in,
                                   SupRing_R_out,
                                   SupRing_height / 2.0,
                                   0.0 * deg,
                                   360.0 * deg);

G4LogicalVolume* SupRing_log = new G4LogicalVolume(SupRing_solid, tmp, "SupportRing_Log"); //volumi molto simili densità inalterata

// --- 4. Physical Placement ---
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, SupRing_z_center), 
                  SupRing_log, 
                  "SupportRing_Phys", 
                  Nb_Assembly_log, 
                  false, 
                  0, 
                  true); // Overlap check ENABLED

// --- 5. Region Assignment ---
IntermediateRegion->AddRootLogicalVolume(SupRing_log);

// ----------------------------------------------------------------------------------
// ---------------- Define Hexagonal Plate with Density Adjustment ------------------
// ----------------------------------------------------------------------------------

// --- 1. Material definition with density adjustment ---
 
G4Material* tmp_hexPlate = new G4Material("tmp_hexPlate", density_hexPlate_adj, 1);
tmp_hexPlate->AddElement(elAl, 100*perCent);

G4double zPlanes_hexPlate[2] = {-hexPlate_height * 0.5, hexPlate_height * 0.5};
G4double rInner_hexPlate[2]  = {hexPlate_apo_in, hexPlate_apo_in};
G4double rOuter_hexPlate[2]  = {hexPlate_apo_out, hexPlate_apo_out};

// --- 3. Solid and Logical Volume ---
G4Polyhedra* hexPlate_solid = new G4Polyhedra("HexPlate_Solid",
                                              0*deg, 360*deg,
                                              6,              // 6 sides
                                              2,              // 2 Z-planes
                                              zPlanes_hexPlate,
                                              rInner_hexPlate,
                                              rOuter_hexPlate);

G4LogicalVolume* hexPlate_log = new G4LogicalVolume(hexPlate_solid, tmp_hexPlate, "HexPlate_Log");

// --- 4. Physical Placement ---
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, hexPlate_z_center), 
                  hexPlate_log, 
                  "HexPlate_Phys", 
                  Nb_Assembly_log, 
                  false, 
                  0, 
                  true); // Overlap check ENABLED

// --- 5. Region Assignment ---
IntermediateRegion->AddRootLogicalVolume(hexPlate_log);

// ----------------------------------------------------------------------------------
// -------------------- Define PEEKlowShield  --------------------------
// ----------------------------------------------------------------------------------

G4Tubs* PEEK_mother_solid = new G4Tubs("PEEK_Mother_Solid", 
                                        0, PEEK_mother_Rout, 
                                        PEEK_total_height/2.0, 
                                        0*deg, 360*deg);

G4LogicalVolume* PEEK_mother_log = new G4LogicalVolume(PEEK_mother_solid, 
                                                       G4_Galactic, 
                                                       "PEEK_Mother_Log");

// --- 2. base disk  --- ok
 
G4Cons* hole_for_sub_base = new G4Cons("HoleForSub", 0, sub_R_bot, 0, sub_R_top, sub_H/2.0, 0, 360*deg);

// Base Plate


G4Tubs* base_raw = new G4Tubs("BaseRaw", 33.83*mm, 49.00*mm, base_thick/2., 0, 360*deg);

G4SubtractionSolid* base_sub = new G4SubtractionSolid("Base_Sub", base_raw, hole_for_sub_base, 0, G4ThreeVector(0,0,0));
G4LogicalVolume* base_log = new G4LogicalVolume(base_sub, tmp, "Base_Log");

// Conical Section -- ok

 
G4Cons* cone_raw = new G4Cons("ConeRaw", 0, 38.28*mm, 0, 17.68*mm, cone_H/2., 0, 360*deg);
G4Cons* hole_for_sub = new G4Cons("HoleForSub", 0, 33.61 * mm, 0, 13 * mm, (cone_H + eps) / 2.0, 0, 360*deg);
G4SubtractionSolid* cone_sub = new G4SubtractionSolid("Cone_Sub", cone_raw, hole_for_sub, 0, G4ThreeVector(0,0, 0));
G4LogicalVolume* cone_log = new G4LogicalVolume(cone_sub, tmp, "Cone_Log");

// bevel -- ok

 
G4Cons* bevel = new G4Cons("bevelRaw", 14.* mm, 17.68*mm, 14.* mm, 14.* mm, bevel_H/2., 0, 360*deg);
G4LogicalVolume* bevel_log = new G4LogicalVolume(bevel, tmp, "bevel_Log");

// Top Collar -- ok


G4Tubs* collar_raw = new G4Tubs("CollarRaw", 13.00*mm, 14.00*mm, collar_H/2., 0, 360*deg);
G4LogicalVolume* collar_log = new G4LogicalVolume(collar_raw, tmp, "collar_Log");

// --- 3. Relative Placements inside Mother Volume ---
// The center of the mother volume is Z=0.

                                           

new G4PVPlacement(0, G4ThreeVector(0,0, rel_z_base),   base_log,   "PEEK_Base_Phys",   PEEK_mother_log, false, 0, true);
new G4PVPlacement(0, G4ThreeVector(0,0, rel_z_cone),   cone_log,   "PEEK_Cone_Phys",   PEEK_mother_log, false, 0, true);
new G4PVPlacement(0, G4ThreeVector(0,0, rel_z_bevel), bevel_log, "PEEK_bevel_Phys", PEEK_mother_log, false, 0, true);
new G4PVPlacement(0, G4ThreeVector(0,0, rel_z_collar), collar_log, "PEEK_Collar_Phys", PEEK_mother_log, false, 0, true);

// --- 4. Placement of the Mother Volume in World ---

 // Valore da inserire una volta inserito il niobio // fatto
new G4PVPlacement(0, G4ThreeVector(0,0, z_PEEK_Mother), PEEK_mother_log, "PEEK_Mother_Phys", Nb_Assembly_log, false, 0, true);

// --- 5. Region Assignment ---
InnerRegion->AddRootLogicalVolume(base_log);
InnerRegion->AddRootLogicalVolume(cone_log);
InnerRegion->AddRootLogicalVolume(bevel_log);
InnerRegion->AddRootLogicalVolume(collar_log);

// ----------------------------------------------------------------------------------
// -------------------- Niobium Screen Assembly (Mother Volume) --------------------
// ----------------------------------------------------------------------------------

// --- 2. Piece 1: Niobium Tube ---
// Positioned at the bottom of the mother volume

G4Tubs* nbTube1_solid = new G4Tubs("Nb_Screen_1_Solid",
                                   nbTube1_R_in, nbTube1_R_out,
                                   nbTube1_height / 2.0,
                                   0.0 * deg, 360.0 * deg);

G4LogicalVolume* nbTube1_log = new G4LogicalVolume(nbTube1_solid, Nb, "Nb_Screen_1_Log");

new G4PVPlacement(0, G4ThreeVector(0, 0, nbTube1_rel_z), 
                  nbTube1_log, "Nb_Screen_1_Phys", 
                  Nb_Assembly_log, false, 0, true);

// --- 3. Piece 2: Flared Ring ---

// Z-planes relative to the center of the solid
const G4int numZPlanesFlare = 3;

G4double zPlanesFlare[numZPlanesFlare] = {
-flare_height/2.0, // Plane 0: Absolute Bottom
-flare_height/2.0 + 0.50*mm, // Plane 1: Top of the 0.5mm cylindrical base
flare_height/2.0 // Plane 2: Top of the flare
};

G4double rInnerFlare[numZPlanesFlare] = {10.00*mm, 10.00*mm, 10.00*mm};
G4double rOuterFlare[numZPlanesFlare] = {10.56*mm, 10.56*mm, 14.15*mm};

G4Polycone* flare_solid = new G4Polycone("FlaredRing_Solid",
                                         0.0*deg, 360.0*deg,
                                         numZPlanesFlare, zPlanesFlare,
                                         rInnerFlare, rOuterFlare);

G4LogicalVolume* flare_log = new G4LogicalVolume(flare_solid, Nb, "FlaredRing_Log");

new G4PVPlacement(0, G4ThreeVector(0, 0, flare_rel_z), 
                  flare_log, "FlaredRing_Phys", 
                  Nb_Assembly_log, false, 0, true);

// --- 4. Assembly Placement in World ---
new G4PVPlacement(0, G4ThreeVector(0, 0, Nb_Assembly_z_world), 
                  Nb_Assembly_log, "Nb_Assembly_Phys", 
                  extMother_log, false, 0, true);

// --- 5. Region Assignment ---
InnerRegion->AddRootLogicalVolume(nbTube1_log);
InnerRegion->AddRootLogicalVolume(flare_log);

// ----------------------------------------------------------------------------------
// -------------------- Define Funnel Shield (Polycone) -----------------------------
// ----------------------------------------------------------------------------------

const G4int nZ_funnel = 4;
G4double zFunnel[nZ_funnel] = {z_p0, z_p1, z_p2, z_p3};

// Radii at each plane to maintain constant vertical thickness
G4double rInFunnel[nZ_funnel] = {
    funnel_Rin, 
    funnel_Rin, 
    funnel_Rin + m_funnel * (z_p2 - z_p1), 
    funnel_Rout
};
G4double rOutFunnel[nZ_funnel] = {
    funnel_Rin, 
    funnel_Rin + m_funnel * funnel_t, 
    funnel_Rout, 
    funnel_Rout
};

G4Polycone* funnel_solid = new G4Polycone("Funnel_Solid", 
                                         0*deg, 360*deg, 
                                         nZ_funnel, 
                                         zFunnel, 
                                         rInFunnel, 
                                         rOutFunnel);

G4LogicalVolume* funnel_log = new G4LogicalVolume(funnel_solid, Nb, "Funnel_Log");

// Placement: Sits on top of the flared ring 
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, funnel_z_center), 
                  funnel_log, 
                  "Funnel_Phys", 
                  Nb_Assembly_log, 
                  false, 
                  0, 
                  true);

// Region Assignment
InnerRegion->AddRootLogicalVolume(funnel_log);

// ----------------------------------------------------------------------------------
// -------------------- Define Outer Flanged Ring (Polycone) ------------------------
// ----------------------------------------------------------------------------------
 // 1.14 mm

const G4int nZ_joint = 3;
G4double zJoint[nZ_joint] = {
    -joint_HTotal/2.0,                // Fondo
    -joint_HTotal/2.0 + joint_HBase,  // Fine parte verticale
     joint_HTotal/2.0                 // Sommità
};

G4double rInJoint[nZ_joint]  = {joint_Rin_bot, joint_Rin_bot, joint_Rin_top};
G4double rOutJoint[nZ_joint] = {joint_Rin_bot + joint_thick, 
                                joint_Rin_bot + joint_thick, 
                                joint_Rout_top};

G4Polycone* joint_solid = new G4Polycone("JointRing_Solid", 
                                         0*deg, 360*deg, 
                                         nZ_joint, 
                                         zJoint, 
                                         rInJoint, 
                                         rOutJoint);

G4LogicalVolume* joint_log = new G4LogicalVolume(joint_solid, Nb, "JointRing_Log");

// Posizionamento sopra lo scudo a imbuto



new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, joint_z_center), 
                  joint_log, 
                  "JointRing_Phys", 
                  Nb_Assembly_log, 
                  false, 
                  0, 
                  true);

InnerRegion->AddRootLogicalVolume(joint_log);

// ----------------------------------------------------------------------------------
// -------------------- Define Upper Flanged Ring (Polycone) ------------------------
// ----------------------------------------------------------------------------------

const G4int nZ_upperJoint = 2;
G4double zUpperJoint[nZ_upperJoint] = {
    -upperJoint_HTotal/2.0,
     upperJoint_HTotal/2.0
};

G4double rInUpperJoint[nZ_upperJoint]  = {upperJoint_Rin_bot, upperJoint_Rin_top};
G4double rOutUpperJoint[nZ_upperJoint] = {upperJoint_Rout_bot, upperJoint_Rout_top};

G4Polycone* upperJoint_solid = new G4Polycone("UpperJointRing_Solid", 
                                              0*deg, 360*deg, 
                                              nZ_upperJoint, 
                                              zUpperJoint, 
                                              rInUpperJoint, 
                                              rOutUpperJoint);

G4LogicalVolume* upperJoint_log = new G4LogicalVolume(upperJoint_solid, Nb, "UpperJointRing_Log");

// Posizionamento 
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, upperJoint_z_center), 
                  upperJoint_log, 
                  "UpperJointRing_Phys", 
                  Nb_Assembly_log, 
                  false, 
                  0, 
                  true);

InnerRegion->AddRootLogicalVolume(upperJoint_log);

// ----------------------------------------------------------------------------------
// -------------------- Define Niobium Tube Segment (G4Tubs) ------------------------
// ----------------------------------------------------------------------------------

// Parametri 

// Creazione del solido cilindrico
G4Tubs* nbTube_seg_solid = new G4Tubs("NbTube_Seg_Solid",
                                     nbTube_seg_Rin, nbTube_seg_Rout,
                                     nbTube_seg_height / 2.0,
                                     0.0 * deg, 360.0 * deg);

G4LogicalVolume* nbTube_seg_log = new G4LogicalVolume(nbTube_seg_solid, Nb, "NbTube_Seg_Log");

// Posizionamento sopra l'anello svasato precedente (UpperJointRing)
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, nbTube_seg_z_center), 
                  nbTube_seg_log, 
                  "NbTube_Seg_Phys", 
                  Nb_Assembly_log, 
                  false, 
                  0, 
                  true);

// Assegnazione alla regione interna
InnerRegion->AddRootLogicalVolume(nbTube_seg_log);

// --- Segment 2 ---

 

G4Tubs* nbTube_seg2_solid = new G4Tubs("NbTube_Seg2_Solid",
                                       nbTube_seg2_Rin, nbTube_seg2_Rout,
                                       nbTube_seg2_height / 2.0,
                                       0.0 * deg, 360.0 * deg);

G4LogicalVolume* nbTube_seg2_log = new G4LogicalVolume(nbTube_seg2_solid, Nb, "NbTube_Seg2_Log");

// Posizionamento sopra il segmento precedente (nbTube_seg)
new G4PVPlacement(0, G4ThreeVector(0, 0, nbTube_seg2_z_center), 
                  nbTube_seg2_log, "NbTube_Seg2_Phys", 
                  Nb_Assembly_log, false, 0, true);

// --- Segment 3 ---
 

G4Tubs* nbTube_seg3_solid = new G4Tubs("NbTube_Seg3_Solid",
                                       nbTube_seg3_Rin, nbTube_seg3_Rout,
                                       nbTube_seg3_height / 2.0,
                                       0.0 * deg, 360.0 * deg);

G4LogicalVolume* nbTube_seg3_log = new G4LogicalVolume(nbTube_seg3_solid, Nb, "NbTube_Seg3_Log");

// Posizionamento sopra il segmento appena creato (nbTube_seg2)
new G4PVPlacement(0, G4ThreeVector(0, 0, nbTube_seg3_z_center), 
                  nbTube_seg3_log, "NbTube_Seg3_Phys", 
                  Nb_Assembly_log, false, 0, true);

// Assegnazione alla regione interna
InnerRegion->AddRootLogicalVolume(nbTube_seg2_log);
InnerRegion->AddRootLogicalVolume(nbTube_seg3_log);// segment 4


G4Tubs* nbTube_seg4_solid = new G4Tubs("NbTube_Seg4_Solid",
                                       nbTube_seg4_Rin, nbTube_seg4_Rout,
                                       nbTube_seg4_height / 2.0,
                                       0.0 * deg, 360.0 * deg);

G4LogicalVolume* nbTube_seg4_log = new G4LogicalVolume(nbTube_seg4_solid, Nb, "NbTube_Seg4_Log");

// Posizionamento sopra il segmento nbTube_seg3

new G4PVPlacement(0, G4ThreeVector(0, 0, nbTube_seg4_z_center), 
                  nbTube_seg4_log, "NbTube_Seg4_Phys", 
                  Nb_Assembly_log, false, 0, true);// --- 2. Second Flared Ring ---

const G4int nZ_flare2 = 2;
G4double zFlare2[nZ_flare2] = {-flare2_height/2.0, flare2_height/2.0};
G4double rInFlare2[nZ_flare2] = {flare2_Rin_bot, flare2_Rin_top};
G4double rOutFlare2[nZ_flare2] = {flare2_Rout_bot, flare2_Rout_top};

G4Polycone* flare2_solid = new G4Polycone("FlaredRing2_Solid", 
                                          0*deg, 360*deg, 
                                          nZ_flare2, zFlare2, 
                                          rInFlare2, rOutFlare2);

G4LogicalVolume* flare2_log = new G4LogicalVolume(flare2_solid, Nb, "FlaredRing2_Log");

// Posizionamento sopra il tubo appena creato (nbTube_seg4)
new G4PVPlacement(0, G4ThreeVector(0, 0, flare2_z_center), 
                  flare2_log, "FlaredRing2_Phys", 
                  Nb_Assembly_log, false, 0, true);

// Assegnazione Region
InnerRegion->AddRootLogicalVolume(nbTube_seg4_log);
InnerRegion->AddRootLogicalVolume(flare2_log);

// segment 5

const G4int nZ_flare3 = 2;
G4double zFlare3[nZ_flare3]    = {-flare3_height/2.0, flare3_height/2.0};
G4double rInFlare3[nZ_flare3]  = {flare3_Rin_bot, flare3_Rin_top};
G4double rOutFlare3[nZ_flare3] = {flare3_Rout_bot, flare3_Rout_top};

G4Polycone* flare3_solid = new G4Polycone("FlaredRing3_Solid", 
                                          0*deg, 360*deg, 
                                          nZ_flare3, zFlare3, 
                                          rInFlare3, rOutFlare3);

G4LogicalVolume* flare3_log = new G4LogicalVolume(flare3_solid, Nb, "FlaredRing3_Log");

// Posizionamento sopra flare2

new G4PVPlacement(0, G4ThreeVector(0, 0, flare3_z_center), 
                  flare3_log, "FlaredRing3_Phys", 
                  Nb_Assembly_log, false, 0, true);// --- 2. Beveled Closing Disk  ---

 
const G4int nZ_cap = 2;
G4double zCap[nZ_cap]    = {-cap_height/2.0, cap_height/2.0};
G4double rInCap[nZ_cap]  = {cap_Rin, cap_Rin};
G4double rOutCap[nZ_cap] = {cap_Rout_bot, cap_Rout_top};

G4Polycone* cap_solid = new G4Polycone("ClosingDisk_Solid", 
                                       0*deg, 360*deg, 
                                       nZ_cap, zCap, 
                                       rInCap, rOutCap);

G4LogicalVolume* cap_log = new G4LogicalVolume(cap_solid, Nb, "ClosingDisk_Log");

// Posizionamento sopra flare3

new G4PVPlacement(0, G4ThreeVector(0, 0, cap_z_center), 
                  cap_log, "ClosingDisk_Phys", 
                  Nb_Assembly_log, false, 0, true);

// Registrazione nelle Region
InnerRegion->AddRootLogicalVolume(flare3_log);
InnerRegion->AddRootLogicalVolume(cap_log);

// ----------------------------------------------------------------------------------
// -------------------- Niobium / Gold / PEEK Triple Segment -----------------------
// ----------------------------------------------------------------------------------

// segment 6: Triple Layer (Niobium + Gold + PEEK)
G4double zPlanes_triple[2] = {-triple_H/2.0, triple_H/2.0};

// --- 1. Niobium Shell (Esterno) ---
G4double rIn_Nb[2] = {nb_Rin_bot, nb_Rin_top};
G4double rOut_Nb[2] = {nb_Rout_bot, nb_Rout_top};
G4Polycone* nb_triple_solid = new G4Polycone("Nb_Triple_Solid", 0*deg, 360*deg, 2, zPlanes_triple, rIn_Nb, rOut_Nb);
G4LogicalVolume* nb_triple_log = new G4LogicalVolume(nb_triple_solid, Nb, "Nb_Triple_Log");

// --- 2. Gold Layer (Intermedio) ---
G4double rIn_Au[2] = {nb_Rin_bot - au_thickness, nb_Rin_top - au_thickness};
G4double rOut_Au[2] = {nb_Rin_bot, nb_Rin_top};
G4Polycone* au_triple_solid = new G4Polycone("Au_Triple_Solid", 0*deg, 360*deg, 2, zPlanes_triple, rIn_Au, rOut_Au);
G4LogicalVolume* au_triple_log = new G4LogicalVolume(au_triple_solid, Au, "Au_Triple_Log");

// --- 3. PEEK Layer (Interno) ---
G4double rIn_peek[2] = {nb_Rin_bot - au_thickness - peek_thickness, nb_Rin_top - au_thickness - peek_thickness};
G4double rOut_peek[2] = {nb_Rin_bot - au_thickness, nb_Rin_top - au_thickness};
G4Polycone* peek_triple_solid = new G4Polycone("PEEK_Triple_Solid", 0*deg, 360*deg, 2, zPlanes_triple, rIn_peek, rOut_peek);
G4LogicalVolume* peek_triple_log = new G4LogicalVolume(peek_triple_solid, peek, "PEEK_Triple_Log");

// --- Posizionamento ---
// Sopra il disco di chiusura (ClosingDisk_Phys)

new G4PVPlacement(0, G4ThreeVector(0, 0, triple_z_center), nb_triple_log, "Nb_Triple_Phys", Nb_Assembly_log, false, 0, true);
new G4PVPlacement(0, G4ThreeVector(0, 0, triple_z_center), au_triple_log, "Au_Triple_Phys", Nb_Assembly_log, false, 0, true);
new G4PVPlacement(0, G4ThreeVector(0, 0, triple_z_center), peek_triple_log, "PEEK_Triple_Phys", Nb_Assembly_log, false, 0, true);

// Region Assignment
InnerRegion->AddRootLogicalVolume(nb_triple_log);
InnerRegion->AddRootLogicalVolume(au_triple_log);
InnerRegion->AddRootLogicalVolume(peek_triple_log);

// last segment

// Creazione del solido
G4Tubs* lastNbTube_solid = new G4Tubs("LastNbTube_Solid",
                                      lastNbTube_Rin, lastNbTube_Rout,
                                      lastNbTube_H / 2.0,
                                      0.0 * deg, 360.0 * deg);

G4LogicalVolume* lastNbTube_log = new G4LogicalVolume(lastNbTube_solid, Nb, "LastNbTube_Log");

// Posizionamento sopra il segmento a triplo strato (triple_triple)
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, lastNbTube_z_center), 
                  lastNbTube_log, 
                  "LastNbTube_Phys", 
                  Nb_Assembly_log, 
                  false, 
                  0, 
                  true); // Overlap check ENABLED

// Assegnazione alla regione interna
InnerRegion->AddRootLogicalVolume(lastNbTube_log);

// ----------------------------------------------------------------------------------
// -------------------- Niobium Triangular Supports (Fins) -------------------------
// ----------------------------------------------------------------------------------

// 1. Definizione del profilo 2D (Triangolo rettangolo nel piano XY)
std::vector<G4TwoVector> finVertices;
finVertices.push_back(G4TwoVector(0, 0));
finVertices.push_back(G4TwoVector(fin_base, 0));
finVertices.push_back(G4TwoVector(0, fin_height));

// 2. Definizione dell'estrusione (spessore lungo Z)
std::vector<G4ExtrudedSolid::ZSection> finZSections;
finZSections.push_back(G4ExtrudedSolid::ZSection(-fin_thick/2.0, G4TwoVector(0,0), 1.0));
finZSections.push_back(G4ExtrudedSolid::ZSection( fin_thick/2.0, G4TwoVector(0,0), 1.0));

G4ExtrudedSolid* fin_solid = new G4ExtrudedSolid("Nb_Fin_Solid", finVertices, finZSections);
G4LogicalVolume* fin_log = new G4LogicalVolume(fin_solid, Nb, "Nb_Fin_Log");

// 3. Posizionamento delle 4 alette

for (G4int i = 0; i < 4; i++) {    
  // 1. Definiamo la rotazione partendo da zero ad ogni ciclo
  G4RotationMatrix rot; 
  rot.rotateX(90.0 * deg); // Alza la pinna nel piano XZ
  G4double localAngle = i * 90 * deg;
  rot.rotateZ(localAngle);      // Ruota la pinna per l'orientamento radiale (segno +)
    
  // 2. Definiamo la posizione partendo dall'asse X ad ogni ciclo
  G4ThreeVector pos(fin_dist, 0, fin_z_base);
  pos.rotateZ(localAngle);      // Ruota il punto di piazzamento

  // 3. Usiamo G4Transform3D per combinare rotazione e posizione in modo sicuro
  new G4PVPlacement(G4Transform3D(rot, pos),
            fin_log, 
            "Nb_Fin_Phys", 
            Nb_Assembly_log, 
            false, 
            i, 
            true);
}
// Assegnazione alla regione
InnerRegion->AddRootLogicalVolume(fin_log);




// ----------------------------------------------------------------------------------
// -------------------- Cryoperm Shield Segment 1 (G4Tubs) --------------------------
// ----------------------------------------------------------------------------------

// 2. Definizione del Solido
G4Tubs* cryoTube1_solid = new G4Tubs("CryoTube1_Solid",
                                     cryoTube1_Rin, 
                                     cryoTube1_Rout,
                                     cryoTube1_H / 2.0, 
                                     0.0 * deg, 
                                     360.0 * deg);

// 3. Volume Logico (Materiale Cryophy/Cryoperm)
G4LogicalVolume* cryoTube1_log = new G4LogicalVolume(cryoTube1_solid, 
                                                     cryophy, 
                                                     "CryoTube1_Log");

// 4. Posizionamento relativo a extMother_log
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, cryoTube1_z_rel), 
                  cryoTube1_log, 
                  "CryoTube1_Phys", 
                  extMother_log, 
                  false, 
                  0, 
                  true); // Overlap check attivo

// 5. Assegnazione alla Regione Esterna
IntermediateRegion->AddRootLogicalVolume(cryoTube1_log);

// ----------------------------------------------------------------------------------
// -------------------- Cryoperm Shield: Flange 1 (G4Tubs) --------------------------
// ----------------------------------------------------------------------------------

// 2. Definizione del Solido
G4Tubs* cryoFlange1_solid = new G4Tubs("CryoFlange1_Solid",
                                       cryoFlange1_Rin, 
                                       cryoFlange1_Rout,
                                       cryoFlange1_H / 2.0,
                                       0.0 * deg, 
                                       360.0 * deg);

// 3. Volume Logico
G4LogicalVolume* cryoFlange1_log = new G4LogicalVolume(cryoFlange1_solid, 
                                                       cryophy, 
                                                       "CryoFlange1_Log");


new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, cryoFlange1_z_rel), 
                  cryoFlange1_log, 
                  "CryoFlange1_Phys", 
                  extMother_log, 
                  false, 
                  0, 
                  true);

// 5. Assegnazione alla Regione Esterna
IntermediateRegion->AddRootLogicalVolume(cryoFlange1_log);


// ----------------------------------------------------------------------------------
// -------------------- Cryoperm Shield: Ring (G4Tubs) -------------------------
// ----------------------------------------------------------------------------------

// 2. Definizione del Solido
G4Tubs* cryoRing_solid = new G4Tubs("cryoRing_Solid",
                                        cryoRing_Rin, 
                                        cryoRing_Rout,
                                        cryoRing_H / 2.0,
                                        0.0 * deg, 
                                        360.0 * deg);

// 3. Volume Logico
G4LogicalVolume* cryoRing_log = new G4LogicalVolume(cryoRing_solid, 
                                                        cryophy, 
                                                        "cryoRing_Log");

// 4. Posizionamento relativo

new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, cryoRing_z_rel), 
                  cryoRing_log, 
                  "cryoRing_Phys", 
                  extMother_log, 
                  false, 
                  0, 
                  true);

// 5. Assegnazione alla Regione Esterna
IntermediateRegion->AddRootLogicalVolume(cryoRing_log);


// ----------------------------------------------------------------------------------
// -------------------- Cryoperm Shield: Main Cylinder (G4Tubs) ---------------------
// ----------------------------------------------------------------------------------

// 2. Definizione del Solido
G4Tubs* cryoMainTube_solid = new G4Tubs("CryoMainTube_Solid",
                                        cryoMainTube_Rin, 
                                        cryoMainTube_Rout,
                                        cryoMainTube_H / 2.0,
                                        0.0 * deg, 
                                        360.0 * deg);

// 3. Volume Logico (Materiale Cryophy/Cryoperm)
G4LogicalVolume* cryoMainTube_log = new G4LogicalVolume(cryoMainTube_solid, 
                                                        cryophy, 
                                                        "CryoMainTube_Log");

// 4. Posizionamento relativo a extMother_log. La base si appoggia sopra la flangia 

new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, cryoMainTube_z_rel), 
                  cryoMainTube_log, 
                  "CryoMainTube_Phys", 
                  extMother_log, 
                  false, 
                  0, 
                  true); // Overlap check attivo

// 5. Assegnazione alla Regione Intermedia (come richiesto)
IntermediateRegion->AddRootLogicalVolume(cryoMainTube_log);

// ----------------------------------------------------------------------------------
// -------------------- Cryoperm Shield: Flared Transition (G4Polycone) -------------
// ----------------------------------------------------------------------------------

// 2. Definizione del solido tramite Polycone per gestire la variazione dei raggi
const G4int nZ_cryoCone = 2;
G4double zPlanes_cryoCone[nZ_cryoCone]    = {-cryoCone_H/2.0, cryoCone_H/2.0};
G4double rInPlanes_cryoCone[nZ_cryoCone]  = {cryoCone_Rin_bot, cryoCone_Rin_top};
G4double rOutPlanes_cryoCone[nZ_cryoCone] = {cryoCone_Rout_bot, cryoCone_Rout_top};

G4Polycone* cryoCone_solid = new G4Polycone("CryoCone_Solid",
                                            0.0 * deg, 360.0 * deg,
                                            nZ_cryoCone,
                                            zPlanes_cryoCone,
                                            rInPlanes_cryoCone,
                                            rOutPlanes_cryoCone);

// 3. Volume Logico
G4LogicalVolume* cryoCone_log = new G4LogicalVolume(cryoCone_solid, cryophy, "CryoCone_Log");

// 4. Posizionamento relativo 

new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, cryoCone_z_rel), 
                  cryoCone_log, 
                  "CryoCone_Phys", 
                  extMother_log, 
                  false, 
                  0, 
                  true);

// 5. Assegnazione alla Regione Intermedia
IntermediateRegion->AddRootLogicalVolume(cryoCone_log);

// ----------------------------------------------------------------------------------
// -------------------- Cryoperm Shield: Top Cylinder (G4Tubs) ----------------------
// ----------------------------------------------------------------------------------

// 2. Definizione del Solido
G4Tubs* cryoTopTube_solid = new G4Tubs("CryoTopTube_Solid",
                                       cryoTopTube_Rin, 
                                       cryoTopTube_Rout,
                                       cryoTopTube_H / 2.0,
                                       0.0 * deg, 
                                       360.0 * deg);

// 3. Volume Logico
G4LogicalVolume* cryoTopTube_log = new G4LogicalVolume(cryoTopTube_solid, 
                                                       cryophy, 
                                                       "CryoTopTube_Log");

// 4. Posizionamento (poggiato sul cono)

new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, cryoTopTube_z_rel), 
                  cryoTopTube_log, 
                  "CryoTopTube_Phys", 
                  extMother_log, 
                  false, 
                  0, 
                  true);

// 5. Assegnazione alla Regione Intermedia
IntermediateRegion->AddRootLogicalVolume(cryoTopTube_log);

// ----------------------------------------------------------------------------------
// -------------------- RingShield  -----------------------
// ----------------------------------------------------------------------------------

// --- 1. Definizione Materiale con densità corretta ---
// Rapporto tra volume reale e semplificato 
G4double density_ringShield = Al->GetDensity() * (V_true_ringShield / V_simp_ringShield);

G4Material* tmp_RingShield = new G4Material("tmp_RingShield", density_ringShield, 1);
tmp_RingShield->AddElement(elAl, 100*perCent);

G4Tubs* ringShield_solid = new G4Tubs("RingShield_Solid",
                                      ringShield_Rin, ringShield_Rout,
                                      ringShield_H / 2.0,
                                      0.0 * deg, 360.0 * deg);

G4LogicalVolume* ringShield_log = new G4LogicalVolume(ringShield_solid, tmp_RingShield, "RingShield_Log");

// --- 3. Posizionamento ---
// L'anello è posizionato a 59.4 mm dal fondo dell'assembly di niobio
// Per calcolare la Z locale in extMother_log, allineiamo i riferimenti:
G4double nb_bottom_in_extMother = -118.9 * mm - extMother_Z_world; 
G4double ringShield_z_rel = nb_bottom_in_extMother + 59.4 * mm + ringShield_H / 2.0;

new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, ringShield_z_rel), 
                  ringShield_log, 
                  "RingShield_Phys", 
                  extMother_log, 
                  false, 
                  0, 
                  true);

// --- 4. Assegnazione Regione ---
IntermediateRegion->AddRootLogicalVolume(ringShield_log);

// ----------------------------------------------------------------------------------
// -------------------- Bottom Support Structure (Tube + 3 Arms) --------------------
// ----------------------------------------------------------------------------------

// --- 1. Definizione Materiali (tmp_SupportTube e tmp_SupportArm) ---
G4Material* tmp_SupportTube = new G4Material("tmp_SupportTube", Al->GetDensity() * tube_ratio, 1);
tmp_SupportTube->AddElement(elAl, 100*perCent);

G4Material* tmp_SupportArm = new G4Material("tmp_SupportArm", Al->GetDensity() * arm_ratio, 1);
tmp_SupportArm->AddElement(elAl, 100*perCent);

// --- 2. Central Support Tube ---

G4Tubs* supTube_solid = new G4Tubs("SupportTube_Solid", supTube_Rin, supTube_Rout, 
                                   supTube_H/2.0, 0*deg, 360*deg);
G4LogicalVolume* supTube_log = new G4LogicalVolume(supTube_solid, tmp_SupportTube, "SupportTube_Log");


new G4PVPlacement(0, G4ThreeVector(0, 0, supTube_z_center), supTube_log, 
                  "SupportTube_Phys", extMother_log, false, 0, true);

// --- 3. Radial Arms (Fins) ---
G4Box* arm_solid = new G4Box("SupportArm_Solid", arm_L/2.0, arm_W/2.0, arm_T/2.0);
G4LogicalVolume* arm_log = new G4LogicalVolume(arm_solid, tmp_SupportArm, "SupportArm_Log");

// Posizionamento dei 3 bracci a 120 gradi
// Allineati con la sommità del tubo centrale
for (G4int i = 0; i < 3; i++) {
    G4double angle = i * 120.0 * deg;
    
    G4RotationMatrix rot;
    rot.rotateZ(angle);
    
    // Distanza radiale del centro del braccio: R_out_tubo + L/2
    G4double arm_dist = supTube_Rout + arm_L/2.0;
    G4ThreeVector pos(arm_dist, 0, arm_z_center);
    pos.rotateZ(angle);
    
    new G4PVPlacement(G4Transform3D(rot, pos), arm_log, "SupportArm_Phys", 
                      extMother_log, false, i, true);
}

// Assegnazione Region
IntermediateRegion->AddRootLogicalVolume(supTube_log);
IntermediateRegion->AddRootLogicalVolume(arm_log);


// ----------------------------------------------------------------------------------
// -------------------- Inner Series: Tapered Assembly with Gaps --------------------
// ----------------------------------------------------------------------------------

// Materiale base per i calcoli di densità
G4double rho_Al = Al->GetDensity();

// Imbuto superiore
G4double funnel_ratio = 3844.3131 / 10056.271; //
G4Material* tmp_SubFunnel = new G4Material("tmp_SubFunnel", rho_Al * funnel_ratio, 1);
tmp_SubFunnel->AddElement(elAl, 100*perCent);

// Tubo conico centrale
G4double midTube_ratio = 2653.4093 / 3154.6423; //
G4Material* tmp_SubTube = new G4Material("tmp_SubTube", rho_Al * midTube_ratio, 1);
tmp_SubTube->AddElement(elAl, 100*perCent);

// Blocco di base
G4double baseBlock_ratio = 750.0 / 700.0; //
G4Material* tmp_BaseBlock = new G4Material("tmp_BaseBlock", rho_Al * baseBlock_ratio, 1);
tmp_BaseBlock->AddElement(elAl, 100*perCent);

// --- 1. Blocco di Base (G4Box) ---
G4Box* subBase_solid = new G4Box("SubBase_Solid", subBase_X/2.0, subBase_Y/2.0, subBase_Z/2.0);
G4LogicalVolume* subBase_log = new G4LogicalVolume(subBase_solid, tmp_BaseBlock, "SubBase_Log");

// Posizionamento 
new G4PVPlacement(0, G4ThreeVector(0,0, subBase_z_center + extMother_Z_world_shift), subBase_log, "SubBase_Phys", extMother_log, false, 0, true);

// --- 2. Tubo Conico Centrale (G4Polycone) ---
const G4int nZ_subTube = 2;
G4double zSubTube[nZ_subTube] = {-subTube_H/2.0, subTube_H/2.0};
G4double rInSubTube[nZ_subTube] = {subTube_Rin_bot, subTube_Rin_top};
G4double rOutSubTube[nZ_subTube] = {subTube_Rout_bot, subTube_Rout_top};

G4Polycone* subTube_solid = new G4Polycone("SubTube_Solid", 0*deg, 360*deg, nZ_subTube, zSubTube, rInSubTube, rOutSubTube);
G4LogicalVolume* subTube_log = new G4LogicalVolume(subTube_solid, tmp_SubTube, "SubTube_Log");

new G4PVPlacement(0, G4ThreeVector(0,0, subTube_z_center + extMother_Z_world_shift), subTube_log, "SubTube_Phys", extMother_log, false, 0, true);

// --- 3. Imbuto Superiore (G4Polycone) ---
const G4int nZ_subFunnel = 2;
G4double zSubFunnel[nZ_subFunnel] = {-subFunnel_H/2.0, subFunnel_H/2.0};
G4double rInSubFunnel[nZ_subFunnel] = {subFunnel_Rin_bot, subFunnel_Rin_top};
G4double rOutSubFunnel[nZ_subFunnel] = {subFunnel_Rout_bot, subFunnel_Rout_top};

G4Polycone* subFunnel_solid = new G4Polycone("SubFunnel_Solid", 0*deg, 360*deg, nZ_subFunnel, zSubFunnel, rInSubFunnel, rOutSubFunnel);
G4LogicalVolume* subFunnel_log = new G4LogicalVolume(subFunnel_solid, tmp_SubFunnel, "SubFunnel_Log");

new G4PVPlacement(0, G4ThreeVector(0,0, subFunnel_z_center + extMother_Z_world_shift), subFunnel_log, "SubFunnel_Phys", extMother_log, false, 0, true);

// Assegnazione Region
IntermediateRegion->AddRootLogicalVolume(subBase_log);
IntermediateRegion->AddRootLogicalVolume(subTube_log);
IntermediateRegion->AddRootLogicalVolume(subFunnel_log);

// ----------------------------------------------------------------------------------
// -------------------- FPA Irregular Plate (IntermediateRegion) --------------------
// ----------------------------------------------------------------------------------

// --- 2. Definizione Vertici Poligono Esterno  ---
std::vector<G4TwoVector> outerVertices;
outerVertices.push_back(G4TwoVector(-137.7 * mm,   85.2 * mm)); // Top-Left
outerVertices.push_back(G4TwoVector(-160.2 * mm,   23.2 * mm)); // Left
outerVertices.push_back(G4TwoVector( -0.1 * mm, -167.6 * mm));  // Bottom-Left
outerVertices.push_back(G4TwoVector( 57.4 * mm, -157.4 * mm));  // Bottom-Right
outerVertices.push_back(G4TwoVector(142.6 * mm,   76.6 * mm));  // Right
outerVertices.push_back(G4TwoVector(100.2 * mm,  127.1 * mm));  // Top-Right

// --- 3. Definizione Vertici Foro Interno ---
std::vector<G4TwoVector> holeVertices;
holeVertices.push_back(G4TwoVector(-78.8 * mm,  67.1 * mm));  // Top-Left
holeVertices.push_back(G4TwoVector(-101.7 * mm,  4.2 * mm));  // Left
holeVertices.push_back(G4TwoVector(-13.5 * mm, -100.9 * mm)); // Bottom-Right
holeVertices.push_back(G4TwoVector(47.2 * mm, -90.2 * mm));  // Bottom-Left
holeVertices.push_back(G4TwoVector( 94.1 * mm,  38.7 * mm));  // Right
holeVertices.push_back(G4TwoVector( 51.0 * mm,  90.0 * mm));  // Top-Right

// --- 4. Creazione dei Solidi Estrusi ---
std::vector<G4ExtrudedSolid::ZSection> PlatezSections;
PlatezSections.push_back(G4ExtrudedSolid::ZSection(-plateThick/2.0, G4TwoVector(0,0), 1.0));
PlatezSections.push_back(G4ExtrudedSolid::ZSection( plateThick/2.0, G4TwoVector(0,0), 1.0));
std::vector<G4ExtrudedSolid::ZSection> holeZSections;
holeZSections.push_back(G4ExtrudedSolid::ZSection(-plateThick/2.0 - 0.1*mm, G4TwoVector(0,0), 1.0));
holeZSections.push_back(G4ExtrudedSolid::ZSection( plateThick/2.0 + 0.1*mm, G4TwoVector(0,0), 1.0));

G4ExtrudedSolid* outerPlate_solid = new G4ExtrudedSolid("OuterPlate_Solid", outerVertices, PlatezSections);
G4ExtrudedSolid* hole_solid = new G4ExtrudedSolid("Hole_Solid", holeVertices, holeZSections);

// Sottrazione del foro
G4SubtractionSolid* finalPlate_solid = new G4SubtractionSolid("FPAPlate_Solid", outerPlate_solid, hole_solid);

// --- 5. Volume Logico e Piazzamento ---
G4LogicalVolume* plate_log = new G4LogicalVolume(finalPlate_solid, tmp, "FPAPlate_Log");

new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, fpaPlate_z_rel), 
                  plate_log, 
                  "FPAPlate_Phys", 
                  fpaMother_log, 
                  false, 
                  0, 
                  true);

// Assegnazione Regione
IntermediateRegion->AddRootLogicalVolume(plate_log);


// ----------------------------------------------------------------------------------
// -------------------- FPA Circular Base Plate ----------------
// ----------------------------------------------------------------------------------

// 1. Definizione Materiale tmp con densità corretta

G4double density_fpaBase = Al->GetDensity() * (V_true_fpaBase / V_simp_fpaBase);

G4Material* tmp_FPABasePlate = new G4Material("tmp_FPABasePlate", density_fpaBase, 1);
tmp_FPABasePlate->AddElement(elAl, 100*perCent);

// 2. Definizione Geometria (G4Tubs)
G4Tubs* fpaBase_solid = new G4Tubs("FPABasePlate_Solid",
                                   fpaBase_Rin, fpaBase_Rout,
                                   fpaBase_H / 2.0,
                                   0.0 * deg, 360.0 * deg);

G4LogicalVolume* fpaBase_log = new G4LogicalVolume(fpaBase_solid, tmp_FPABasePlate, "FPABasePlate_Log");

// 3. Posizionamento: Poggiata sulla piastra irregolare 
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, fpaBase_z_rel), 
                  fpaBase_log, 
                  "FPABasePlate_Phys", 
                  fpaMother_log, 
                  false, 
                  0, 
                  true);

// 4. Assegnazione Regione
IntermediateRegion->AddRootLogicalVolume(fpaBase_log);

// ----------------------------------------------------------------------------------
// -------------------- FPA Simplified Tapered Shell (G4Cons) -----------------------
// ----------------------------------------------------------------------------------

// 2. Creazione del guscio conico cavo (Solido unico, senza sottrazioni interne)
G4Cons* shell_cone_solid = new G4Cons("ShellCone_Solid",
                                       shell_R1in, shell_R1out,
                                       shell_R2in, shell_R2out,
                                       shell_H / 2.0,
                                       0.0 * deg, 360.0 * deg);

// 3. Creazione della finestra triangolare per la sottrazione
// Usiamo un trapezio (G4Trd) per simulare la finestra triangolare rastremata

G4Trd* window_cut = new G4Trd("Window_Cut", 
                               win_base / 2.0, win_top / 2.0, 
                               50.0 * mm, 50.0 * mm, // Spessore abbondante per il taglio
                               win_H / 2.0);

// 1. Creazione del Volume Logico per il "cutter" (solo per debug)
/*
G4LogicalVolume* debugWin_log = new G4LogicalVolume(window_cut, Al, "DebugWindow_Log");
G4VisAttributes* debugVis = new G4VisAttributes(G4Colour(1.0, 0.0, 0.0, 0.4)); // Rosso semi-trasparente
debugVis->SetForceSolid(true);
debugWin_log->SetVisAttributes(debugVis);
*/


// 4. Sottrazione delle 3 finestre

G4VSolid* shell_final = shell_cone_solid;

    for (G4int i = 0; i < 3; i++) {
        G4double angle = i * 120.0 * deg;

        G4RotationMatrix rotW; 
        rotW.rotateZ(angle + 90.0 * deg); 

        G4ThreeVector posW(radial_dist, 0, win_z_pos);
        posW.rotateZ(angle); 

        shell_final = new G4SubtractionSolid("Shell_With_Window", 
                                         shell_final, 
                                         window_cut, 
                                         G4Transform3D(rotW, posW));


    }

// 5. Volume Logico e Piazzamento
G4LogicalVolume* fpaShell_log = new G4LogicalVolume(shell_final, Al, "FPAShell_Log");

new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, fpaShell_z_rel), 
                  fpaShell_log, 
                  "FPAShell_Phys", 
                  fpaMother_log, 
                  false, 0, true);

IntermediateRegion->AddRootLogicalVolume(fpaShell_log);


// ----------------------------------------------------------------------------------
// -------------------- FPA Triangular Frame ---------------------------
// ----------------------------------------------------------------------------------
// --- 1. Definizione Materiali ---
G4double box_ratio = 31468.0375 / 28579.8824; //
G4Material* tmp_FPABoxMat = new G4Material("tmp_FPABoxMat", Al->GetDensity() * box_ratio, 1);
tmp_FPABoxMat->AddElement(elAl, 100*perCent);

// 1. Vertici ESTERNI in ordine Antiorario (partendo dal basso-sinistra)
std::vector<G4TwoVector> triOuter;
triOuter.push_back(G4TwoVector(-59.7 * mm, -81.6 * mm));
triOuter.push_back(G4TwoVector(-42.2 * mm, -91.7 * mm));
triOuter.push_back(G4TwoVector( 97.0 * mm, -11.3 * mm));
triOuter.push_back(G4TwoVector( 97.0 * mm,  11.3 * mm));
triOuter.push_back(G4TwoVector(-42.2 * mm,  91.7 * mm));
triOuter.push_back(G4TwoVector(-59.7 * mm,  81.6 * mm));

// 2. Vertici INTERNI (Foro) in ordine Antiorario 
std::vector<G4TwoVector> triInner;
triInner.push_back(G4TwoVector(-46.2 * mm, -68.0 * mm));
triInner.push_back(G4TwoVector(-37.2 * mm, -73.2 * mm));
triInner.push_back(G4TwoVector( 67.0 * mm, -13.0 * mm));
triInner.push_back(G4TwoVector( 74.5 * mm,   0.0 * mm));
triInner.push_back(G4TwoVector( 67.0 * mm,  13.0 * mm));
triInner.push_back(G4TwoVector(-37.2 * mm,  73.2 * mm));
triInner.push_back(G4TwoVector(-46.2 * mm,  68.0 * mm));

// 3. Estrusione (Spessore 10 mm)
std::vector<G4ExtrudedSolid::ZSection> triZ;
triZ.push_back(G4ExtrudedSolid::ZSection(-triThick/2., G4TwoVector(0,0), 1.0));
triZ.push_back(G4ExtrudedSolid::ZSection( triThick/2., G4TwoVector(0,0), 1.0));

// Sezioni per il foro (leggermente più lunghe per la sottrazione booleana)
std::vector<G4ExtrudedSolid::ZSection> triZ_hole;
triZ_hole.push_back(G4ExtrudedSolid::ZSection(-triThick/2. - 0.1*mm, G4TwoVector(0,0), 1.0));
triZ_hole.push_back(G4ExtrudedSolid::ZSection( triThick/2. + 0.1*mm, G4TwoVector(0,0), 1.0));

G4ExtrudedSolid* triOuter_solid = new G4ExtrudedSolid("TriOuter_Solid", triOuter, triZ);
G4ExtrudedSolid* triInner_solid = new G4ExtrudedSolid("TriInner_Solid", triInner, triZ_hole);
G4SubtractionSolid* fpaFrame_solid = new G4SubtractionSolid("FPAFrame_Solid", triOuter_solid, triInner_solid);

G4LogicalVolume* fpaFrame_log = new G4LogicalVolume(fpaFrame_solid, tmp, "FPAFrame_Log");

// --- 3. Scatola Rettangolare ---
G4double boxW = 60.6*mm; G4double boxT = 10.2*mm; G4double boxH = 46.0*mm; //
G4Box* fpaBox_solid = new G4Box("FPABox_Solid", boxW/2., boxT/2., boxH/2.);
G4LogicalVolume* fpaBox_log = new G4LogicalVolume(fpaBox_solid, tmp_FPABoxMat, "FPABox_Log");

// --- 4. Posizionamento con simmetria a 120 gradi ---

for (G4int i = 0; i < 3; i++) {
    G4double localAngle = i * 120.0 * deg; //

    // --- A. Posizionamento Telai ---
    G4RotationMatrix rotF; 
    rotF.rotateY(-90.0 * deg);    // Alza il telaio dal piano XY al piano XZ
    rotF.rotateZ(localAngle);     // Ruota per l'orientamento radiale

    //G4ThreeVector posF(frame_radial_dist, 0, frame_z_center);
    G4ThreeVector posF(frame_radial_dist, 0, frame_z_center - 24 * mm); // Allineato con la finestra

    posF.rotateZ(localAngle);     // Ruota il punto di piazzamento

    new G4PVPlacement(G4Transform3D(rotF, posF), 
                      fpaFrame_log, "FPAFrame_Phys", 
                      fpaMother_log, false, i, true);

    // --- B. Posizionamento Scatole (Boxes) ---
    // Le scatole sono sfasate di 60 gradi rispetto ai telai
    G4double boxAngle = - localAngle; // la box è dal lato opposto al telaio, quindi non serve offset di 60 gradi

    G4RotationMatrix rotB;

    rotB.rotateZ(boxAngle + 90.0 * deg); // Orientamento tangenziale/radiale della scatola


    G4ThreeVector posB(box_radial_dist, 0, frame_z_center); // Allineato con la finestra
    posB.rotateZ(boxAngle);       // Ruota il punto di piazzamento

    new G4PVPlacement(G4Transform3D(rotB, posB), 
                      fpaBox_log, "FPABox_Phys", 
                      fpaMother_log, false, i, true);
}

// Assegnazione Region
IntermediateRegion->AddRootLogicalVolume(fpaFrame_log);
IntermediateRegion->AddRootLogicalVolume(fpaBox_log);


// ----------------------------------------------------------------------------------
// -------------------- FPA Hexagonal Base Plate ---------------
// ----------------------------------------------------------------------------------
/* 
// 1. Vertici ESTERNI (Antiorario)
std::vector<G4TwoVector> fpaBaseOuter;
fpaBaseOuter.push_back(G4TwoVector(-140.0*mm, -18.0*mm));
fpaBaseOuter.push_back(G4TwoVector(  54.5*mm, -130.2*mm));
fpaBaseOuter.push_back(G4TwoVector(  85.5*mm, -112.3*mm));
fpaBaseOuter.push_back(G4TwoVector(  85.4*mm,  112.3*mm));
fpaBaseOuter.push_back(G4TwoVector(  54.4*mm,  130.2*mm));
fpaBaseOuter.push_back(G4TwoVector(-140.0*mm,   17.8*mm));

// 2. Vertici INTERNI (Foro - Antiorario)
std::vector<G4TwoVector> fpaBaseInner;
fpaBaseInner.push_back(G4TwoVector(-125.0*mm, -15.6*mm));
fpaBaseInner.push_back(G4TwoVector(  43.7*mm, -112.9*mm));
fpaBaseInner.push_back(G4TwoVector(  70.5*mm,  -97.3*mm));
fpaBaseInner.push_back(G4TwoVector(  70.4*mm,   97.4*mm));
fpaBaseInner.push_back(G4TwoVector(  43.6*mm,  112.9*mm));
fpaBaseInner.push_back(G4TwoVector(-125.0*mm,   15.4*mm));

// 3. Definizione dello spessore e sezioni Z
std::vector<G4ExtrudedSolid::ZSection> zSecBase;
zSecBase.push_back(G4ExtrudedSolid::ZSection(-fpaBaseThick/2., G4TwoVector(0,0), 1.0));
zSecBase.push_back(G4ExtrudedSolid::ZSection( fpaBaseThick/2., G4TwoVector(0,0), 1.0));

// Sezioni per il foro (leggermente sovradimensionate in Z per una sottrazione pulita)
std::vector<G4ExtrudedSolid::ZSection> zSecBaseHole;
zSecBaseHole.push_back(G4ExtrudedSolid::ZSection(-fpaBaseThick/2. - 0.1*mm, G4TwoVector(0,0), 1.0));
zSecBaseHole.push_back(G4ExtrudedSolid::ZSection( fpaBaseThick/2. + 0.1*mm, G4TwoVector(0,0), 1.0));

// 4. Creazione dei Solidi
G4ExtrudedSolid* basePlateOuter_solid = new G4ExtrudedSolid("BasePlateOuter_Solid", fpaBaseOuter, zSecBase);
G4ExtrudedSolid* basePlateInner_solid = new G4ExtrudedSolid("BasePlateInner_Solid", fpaBaseInner, zSecBaseHole);
G4SubtractionSolid* fpaHexBase_solid = new G4SubtractionSolid("FPAHexBase_Solid", basePlateOuter_solid, basePlateInner_solid);

// 5. Volume Logico (Materiale tmp - Alluminio)
G4LogicalVolume* fpaHexBase_log = new G4LogicalVolume(fpaHexBase_solid, tmp, "FPAHexBase_Log");

// 6. Posizionamento Relativo a fpaMother_log
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, fpaHexBase_z_rel), 
                  fpaHexBase_log, 
                  "FPAHexBase_Phys", 
                  fpaMother_log, 
                  false, 0, true);

// 7. Assegnazione Regione
IntermediateRegion->AddRootLogicalVolume(fpaHexBase_log);

// ----------------------------------------------------------------------------------
// -------------------- FPA Top Hexagonal Plate ----------------
// ----------------------------------------------------------------------------------

// 1. Vertici del poligono esterno (Antiorario - CCW)
std::vector<G4TwoVector> fpaShellTopOuter;
fpaShellTopOuter.push_back(G4TwoVector(-105.0 * mm, -38.2 * mm));
fpaShellTopOuter.push_back(G4TwoVector(  19.5 * mm, -110.0 * mm));
fpaShellTopOuter.push_back(G4TwoVector(  85.5 * mm,  -71.9 * mm));
fpaShellTopOuter.push_back(G4TwoVector(  85.4 * mm,   71.9 * mm));
fpaShellTopOuter.push_back(G4TwoVector(  19.4 * mm,  110.0 * mm));
fpaShellTopOuter.push_back(G4TwoVector(-105.0 * mm,   38.0 * mm));

// 2. Definizione dello spessore e sezioni Z
std::vector<G4ExtrudedSolid::ZSection> zSecTop;
zSecTop.push_back(G4ExtrudedSolid::ZSection(-fpaShellTopThick/2., G4TwoVector(0,0), 1.0));
zSecTop.push_back(G4ExtrudedSolid::ZSection( fpaShellTopThick/2., G4TwoVector(0,0), 1.0));

G4ExtrudedSolid* fpaShellTopPlate_solid = new G4ExtrudedSolid("fpaShellTopPlate_Solid", fpaShellTopOuter, zSecTop);

// 3. Foro circolare centrale
G4Tubs* fpaShellTopHole_solid = new G4Tubs("fpaShellTopHole_Solid", 
                                       0.0, topHoleRadius, 
                                       (fpaShellTopThick + 0.2*mm)/2., // Leggermente più alto per sottrazione pulita
                                       0.0, 360.0*deg);

// Sottrazione booleana
G4SubtractionSolid* fpaShellTopFinal_solid = new G4SubtractionSolid("fpaShellTopFinal_Solid", 
                                                               fpaShellTopPlate_solid, 
                                                               fpaShellTopHole_solid);

// 4. Volume Logico (Materiale Alluminio per visibilità)
G4LogicalVolume* fpaShellTop_log = new G4LogicalVolume(fpaShellTopFinal_solid, tmp, "fpaShellTop_Log");

// 5. Posizionamento Relativo a fpaMother_log
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, fpaShellTop_z_rel), 
                  fpaShellTop_log, 
                  "fpaShellTop_Phys", 
                  fpaMother_log, 
                  false, 0, true);

// 6. Assegnazione Regione
IntermediateRegion->AddRootLogicalVolume(fpaShellTop_log);
*/

// ----------------------------------------------------------------------------------
// -------------------- FPA Circular Base Plate (Sostituisce Hex) -------------------
// ----------------------------------------------------------------------------------

// Usiamo i raggi del cono alla base (R1)
G4Tubs* fpaShellBase_solid = new G4Tubs("fpaShellBase_Solid", 
                                   0,   //
                                   shell_R1out,  
                                   fpaBaseThick/2., 
                                   0.0*deg, 360.0*deg);

G4LogicalVolume* fpaShellBase_log = new G4LogicalVolume(fpaShellBase_solid, tmp, "fpaShellBase_Log");

new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, fpaHexBase_z_rel), 
                  fpaShellBase_log, 
                  "fpaShellBase_Phys", 
                  fpaMother_log, 
                  false, 0, true);

IntermediateRegion->AddRootLogicalVolume(fpaShellBase_log);

// ----------------------------------------------------------------------------------
// -------------------- FPA Circular Top Plate (Sostituisce Hex) --------------------
// ----------------------------------------------------------------------------------

// Usiamo il raggio del cono alla sommità (R2)
G4Tubs* fpaShellTop_solid = new G4Tubs("fpaShellTop_Solid", 
                                  topHoleRadius, // Raggio interno (per il collo)
                                  shell_R2out,   // Raggio esterno (combacia col cono)
                                  fpaShellTopThick/2., 
                                  0.0*deg, 360.0*deg);

G4LogicalVolume* fpaShellTop_log = new G4LogicalVolume(fpaShellTop_solid, tmp, "fpaShellTop_Log");

new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, fpaShellTop_z_rel), 
                  fpaShellTop_log, 
                  "fpaShellTop_Phys", 
                  fpaMother_log, 
                  false, 0, true);

IntermediateRegion->AddRootLogicalVolume(fpaShellTop_log);


// ----------------------------------------------------------------------------------
// -------------------- FPA Top Neck Cylinder ------------------
// ----------------------------------------------------------------------------------

// 2. Definizione del Solido (G4Tubs)
G4Tubs* fpaNeck_solid = new G4Tubs("FPANeck_Solid",
                                   fpaNeck_Rin, fpaNeck_Rout,
                                   fpaNeck_H / 2.0,
                                   0.0 * deg, 360.0 * deg);

// 3. Volume Logico (Alluminio per visibilità)
G4LogicalVolume* fpaNeck_log = new G4LogicalVolume(fpaNeck_solid, tmp, "FPANeck_Log");

// 4. Posizionamento relativo: Appoggiato su fpaShellTop_z_rel
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, fpaNeck_z_rel), 
                  fpaNeck_log, 
                  "FPANeck_Phys", 
                  fpaMother_log, 
                  false, 0, true);

// 5. Assegnazione Regione
IntermediateRegion->AddRootLogicalVolume(fpaNeck_log);

// secondo pezzo cilindrico
G4Tubs* fpaNeck2_solid = new G4Tubs("FPANeck2_Solid",
                                   fpaNeck_RinTop, fpaNeck_Rout,
                                   fpaNeck2_H / 2.0,
                                   0.0 * deg, 360.0 * deg);

G4LogicalVolume* fpaNeck2_log = new G4LogicalVolume(fpaNeck2_solid, tmp, "FPANeck2_Log");

new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, fpaNeck2_z_rel), 
                  fpaNeck2_log, 
                  "FPANeck2_Phys", 
                  fpaMother_log, 
                  false, 0, true);

IntermediateRegion->AddRootLogicalVolume(fpaNeck2_log);


// ----------------------------------------------------------------------------------   
// -------------------- FPA Box  ------------------
// ----------------------------------------------------------------------------------   
// --- 1. Definizione dei vertici del poligono ---
std::vector<G4TwoVector> polygon;
polygon.push_back({-64.3*mm,  80.1*mm});  // Top-Left
polygon.push_back({-64.3*mm,  11.2*mm});  // Mid-Left
polygon.push_back({-107.9*mm, -75.2*mm}); // Shoulder-Left
polygon.push_back({-94.1*mm, -108.7*mm}); // Bottom-Left
polygon.push_back({ 94.0*mm, -108.5*mm}); // Bottom-Right
polygon.push_back({ 108.0*mm, -75.3*mm}); // Shoulder-Right
polygon.push_back({ 66.1*mm,  11.2*mm});  // Mid-Right
polygon.push_back({ 66.1*mm,  80.1*mm});  // Top-Right

// --- 2. Creazione del Solido Estruso ---
// Estrudiamo da -FPAframeBox_halfThick a +FPAframeBox_halfThick lungo l'asse Z locale
G4ExtrudedSolid* FPAframeBox_solid = new G4ExtrudedSolid("FPAframeBox_Solid", polygon, FPAframeBox_halfThick, 
                                                    G4TwoVector(0,0), 1.0, G4TwoVector(0,0), 1.0);

// --- 3. Materiale (con fattore di riempimento Vtrue/Vsimp) ---
G4double total_Vtrue = 52460.80 + 114594.85;
G4double total_Vsimp = 241159.13 + 583131.01;
G4double box_density = Al->GetDensity() * (total_Vtrue / total_Vsimp);

G4Material* ElBox_mat = new G4Material("ElBox_Material", box_density, 1);
ElBox_mat->AddMaterial(Al, 100*perCent);

G4LogicalVolume* FPAframeBox_log = new G4LogicalVolume(FPAframeBox_solid, ElBox_mat, "FPAframeBox_Log");

for (G4int i = 0; i < 3; i++) {
    G4double angle = i * 120.0 * deg ; 

    // --- ROTAZIONE ---
    G4RotationMatrix rotB;
    rotB.rotateX(90.0 * deg );
    rotB.rotateZ(angle + 90 * deg);

    // --- POSIZIONE ---
    G4ThreeVector posB(FPAframeBox_radial_dist, 0, FPAframeBox_z_offset);
    posB.rotateZ(angle);

    new G4PVPlacement(G4Transform3D(rotB, posB), 
                      FPAframeBox_log, "FPAframeBox_Phys", 
                      fpaMother_log, false, i, true);
}

// VisAttributes
G4VisAttributes* boxVis = new G4VisAttributes(G4Colour(0.0, 0.8, 0.2, 0.5)); // Verde
boxVis->SetForceSolid(true);
FPAframeBox_log->SetVisAttributes(boxVis);

// ----------------------------------------------------------------------------------
// -------------------- Schermo Cilindrico Esterno e Base ---------------------------
// ----------------------------------------------------------------------------------

// --- 2. Definizione dei Solidi ---
// Cilindro (Tubo)
G4Tubs* XXK_shieldTube_solid = new G4Tubs("XXK_ShieldTube_Solid", 
                                      XXK_shield_Rin, XXK_shield_Rout, 
                                      XXK_shield_H / 2.0, 
                                      0.0*deg, 360.0*deg);

// Base (Disco pieno)
G4Tubs* XXK_shieldBase_solid = new G4Tubs("XXK_ShieldBase_Solid", 
                                      0.0 * mm, XXK_base_Rout, 
                                      XXK_base_H / 2.0, 
                                      0.0*deg, 360.0*deg);

// --- 3. Volumi Logici ---
G4LogicalVolume* XXK_shieldTube_log = new G4LogicalVolume(XXK_shieldTube_solid, tmp, "XXK_ShieldTube_Log");
G4LogicalVolume* XXK_shieldBase_log = new G4LogicalVolume(XXK_shieldBase_solid, tmp, "XXK_ShieldBase_Log");

// Piazzamento nel volume logico della Madre 
new G4PVPlacement(0, G4ThreeVector(0, 0, XXK_local_tube_z), 
                  XXK_shieldTube_log, "XXK_ShieldTube_Phys", 
                  XXK_outerMother_log, false, 0, true);

new G4PVPlacement(0, G4ThreeVector(0, 0, XXK_local_base_z), 
                  XXK_shieldBase_log, "XXK_ShieldBase_Phys", 
                  XXK_outerMother_log, false, 0, true);

ExternalRegion->AddRootLogicalVolume(XXK_shieldTube_log);
ExternalRegion->AddRootLogicalVolume(XXK_shieldBase_log);


// ----------------------------------------------------------------------------------
// -------------------- Piastra di Supporto Anulare (Support Plate) -----------------
// ----------------------------------------------------------------------------------

// --- 2. Definizione del Solido ---
G4Tubs* supportPlate_solid = new G4Tubs("SupportPlate_Solid",
                                            plate_Rin, plate_Rout,
                                            plate_H / 2.0, 
                                            0.0 * deg, 360.0 * deg);

// --- 3. Volume Logico ---
G4LogicalVolume* supportPlate_log = new G4LogicalVolume(supportPlate_solid, 
                                                            Al, 
                                                            "SupportPlate_Log");

// --- 4. Posizionamento ---

new G4PVPlacement(0, G4ThreeVector(0, 0, plate_z_pos),
                  supportPlate_log, "SupportPlate_Phys",
                  XXK_outerMother_log, false, 0, true);

ExternalRegion->AddRootLogicalVolume(supportPlate_log);

// ----------------------------------------------------------------------------------
// -------------------- Anello Esterno di Chiusura (Outer Rim/Flange) ---------------
// ----------------------------------------------------------------------------------

// --- 2. Definizione del Solido ---
G4Tubs* XXK_outerRim_solid = new G4Tubs("XXK_OuterRim_Solid",
                                        rim_Rin, rim_Rout,
                                        rim_H / 2.0, 
                                        0.0 * deg, 360.0 * deg);

// --- 3. Volume Logico ---
G4LogicalVolume* XXK_outerRim_log = new G4LogicalVolume(XXK_outerRim_solid, 
                                                        Al, 
                                                        "XXK_OuterRim_Log");

// --- 4. Posizionamento ---
new G4PVPlacement(0, G4ThreeVector(0, 0, rim_z_pos),
                  XXK_outerRim_log, "XXK_OuterRim_Phys",
                  XXK_outerMother_log, false, 0, true);

ExternalRegion->AddRootLogicalVolume(XXK_outerRim_log);

// ----------------------------------------------------------------------------------
// -------------------- Anello di Base (Inner Base Ring) ----------------------------
// ----------------------------------------------------------------------------------

// --- 2. Definizione del Solido ---
G4Tubs* XXK_baseRing_solid = new G4Tubs("XXK_BaseRing_Solid",
                                        baseRing_Rin, baseRing_Rout,
                                        baseRing_H / 2.0, // Mezza altezza (4.0 mm)
                                        0.0 * deg, 360.0 * deg);

// --- 3. Volume Logico ---
G4LogicalVolume* XXK_baseRing_log = new G4LogicalVolume(XXK_baseRing_solid, 
                                                        Al, 
                                                        "XXK_BaseRing_Log");

// --- 4. Posizionamento ---
new G4PVPlacement(0, G4ThreeVector(0, 0, XXK_baseRing_z_pos),
                  XXK_baseRing_log, "XXK_BaseRing_Phys",
                  XXK_outerMother_log, false, 0, true);

ExternalRegion->AddRootLogicalVolume(XXK_baseRing_log);

// ----------------------------------------------------------------------------------
// -------------------- Guscio Conico Superiore (XXK Outer Cone) --------------------
// ----------------------------------------------------------------------------------

// --- 2. Definizione del Solido ---
G4Cons* XXK_outerCone_solid = new G4Cons("XXK_OuterCone_Solid",
                                         XXK_cone_R1in, XXK_cone_R1out, // Base 1 (-dz)
                                         XXK_cone_R2in, XXK_cone_R2out, // Base 2 (+dz)
                                         XXK_cone_H / 2.0,              // Mezza altezza (196 mm)
                                         0.0 * deg, 360.0 * deg);

// --- 3. Volume Logico ---
G4LogicalVolume* XXK_outerCone_log = new G4LogicalVolume(XXK_outerCone_solid, 
                                                         Al, 
                                                         "XXK_OuterCone_Log");

// --- 4. Posizionamento ---

new G4PVPlacement(0, G4ThreeVector(0, 0, cone_z_pos),
                  XXK_outerCone_log, "XXK_OuterCone_Phys",
                  XXK_outerMother_log, false, 0, true);

ExternalRegion->AddRootLogicalVolume(XXK_outerCone_log);

// ----------------------------------------------------------------------------------
// -------------------- Coperchio Superiore (XXK Top Cap) ---------------------------
// ----------------------------------------------------------------------------------

// --- 2. Definizione del Solido ---
G4Tubs* XXK_topCap_solid = new G4Tubs("XXK_TopCap_Solid",
                                      XXK_topCap_Rin, XXK_topCap_Rout,
                                      XXK_topCap_H / 2.0, // Mezza altezza (0.5 mm)
                                      0.0 * deg, 360.0 * deg);

// --- 3. Volume Logico ---
G4LogicalVolume* XXK_topCap_log = new G4LogicalVolume(XXK_topCap_solid, 
                                                      Al, 
                                                      "XXK_TopCap_Log");

// --- 4. Posizionamento ---
new G4PVPlacement(0, G4ThreeVector(0, 0, topCap_z_pos),
                  XXK_topCap_log, "XXK_TopCap_Phys",
                  XXK_outerMother_log, false, 0, true);

ExternalRegion->AddRootLogicalVolume(XXK_topCap_log);

// ----------------------------------------------------------------------------------
// -------------------- YYK shield -------------------------
// ----------------------------------------------------------------------------------

// --- 2. Solidi ---
// Tubo Cilindrico Esterno
G4Tubs* vesselTube_solid = new G4Tubs("VesselTube_Solid", vessel_Rin, vessel_Rout, 
                                      vessel_H / 2.0, 0.*deg, 360.*deg);

// Coperchio Superiore
G4Tubs* vesselTopLid_solid = new G4Tubs("VesselTopLid_Solid", vessel_lid_Rin, vessel_Rout, 
                                        vessel_lid_H / 2.0, 0.*deg, 360.*deg);

// Coperchio Inferiore
G4Tubs* vesselBotLid_solid = new G4Tubs("VesselBotLid_Solid", 0.0, vessel_Rout, 
                                        vessel_lid_H / 2.0, 0.*deg, 360.*deg);

// --- 3. Volumi Logici ---
G4LogicalVolume* vesselTube_log   = new G4LogicalVolume(vesselTube_solid, Al, "VesselTube_Log");
G4LogicalVolume* vesselTopLid_log = new G4LogicalVolume(vesselTopLid_solid, Al, "VesselTopLid_Log");
G4LogicalVolume* vesselBotLid_log = new G4LogicalVolume(vesselBotLid_solid, Al, "VesselBotLid_Log");

// --- 4. Posizionamento ---
new G4PVPlacement(0, G4ThreeVector(0, 0, vesselTopLid_z), vesselTopLid_log, 
                  "VesselTopLid_Phys", cryoMother_log, false, 0, true);

new G4PVPlacement(0, G4ThreeVector(0, 0, vesselTube_z), vesselTube_log, 
                  "VesselTube_Phys", cryoMother_log, false, 0, true);

new G4PVPlacement(0, G4ThreeVector(0, 0, vesselBotLid_z), vesselBotLid_log, 
                  "VesselBotLid_Phys", cryoMother_log, false, 0, true);

// --- 5. Associazione alla Regione Esterna ---
ExternalRegion->AddRootLogicalVolume(vesselTopLid_log);
ExternalRegion->AddRootLogicalVolume(vesselTube_log);
ExternalRegion->AddRootLogicalVolume(vesselBotLid_log);


// ----------------------------------------------------------------------------------
// -------------------- ZZK Shield (Outer Radiation Shield) -------------------------
// ----------------------------------------------------------------------------------

// --- 2. Definizione dei Solidi ---
// Tubo principale
G4Tubs* ZZK_tube_solid = new G4Tubs("ZZK_Tube_Solid", ZZK_tube_Rin, ZZK_tube_Rout, 
                                    ZZK_tube_H / 2.0, 0.*deg, 360.*deg);

G4Tubs* ZZK_topLid_solid = new G4Tubs("ZZK_TopLid_Solid", ZZK_topLid_Rin, ZZK_tube_Rout, 
                                      ZZK_topLid_H / 2.0, 0.*deg, 360.*deg);

G4Tubs* ZZK_botLid_solid = new G4Tubs("ZZK_BotLid_Solid", 0.0, ZZK_tube_Rout, 
                                      ZZK_botLid_H / 2.0, 0.*deg, 360.*deg);

// --- 3. Volumi Logici ---
G4LogicalVolume* ZZK_tube_log   = new G4LogicalVolume(ZZK_tube_solid, Al, "ZZK_Tube_Log");
G4LogicalVolume* ZZK_topLid_log = new G4LogicalVolume(ZZK_topLid_solid, Al, "ZZK_TopLid_Log");
G4LogicalVolume* ZZK_botLid_log = new G4LogicalVolume(ZZK_botLid_solid, Al, "ZZK_BotLid_Log");

// --- 4. Posizionamento ---

new G4PVPlacement(0, G4ThreeVector(0, 0, ZZK_topLid_z), ZZK_topLid_log, 
                  "ZZK_TopLid_Phys", cryoMother_log, false, 0, true);

new G4PVPlacement(0, G4ThreeVector(0, 0, ZZK_tube_z), ZZK_tube_log, 
                  "ZZK_Tube_Phys", cryoMother_log, false, 0, true);

new G4PVPlacement(0, G4ThreeVector(0, 0, ZZK_botLid_z), ZZK_botLid_log, 
                  "ZZK_BotLid_Phys", cryoMother_log, false, 0, true);

// --- 5. Associazione alla Regione Esterna ---
ExternalRegion->AddRootLogicalVolume(ZZK_topLid_log);
ExternalRegion->AddRootLogicalVolume(ZZK_tube_log);
ExternalRegion->AddRootLogicalVolume(ZZK_botLid_log);


// ----------------------------------------------------------------------------------
// -------------------- Alloggiamento Filtri (Filter Housing) -------------------
// ----------------------------------------------------------------------------------

// --- 2. Materiale con Fattore di Riempimento ---
G4double filter1_density_ratio = 289822.1 / 846248.08;
G4Material* Filter_mat = new G4Material("Filter_Material", 
                                        Al->GetDensity() * filter1_density_ratio, 1);
Filter_mat->AddMaterial(Al, 100*perCent);

// --- 3. Definizione del Solido ---
G4Cons* filterHousing1_solid = new G4Cons("FilterHousing1_Solid",
                                          filter1_Rin, filter1_RoutBot, // Base inferiore
                                          filter1_Rin, filter1_RoutTop, // Base superiore
                                          filter1_H / 2.0,              // Mezza altezza (28 mm)
                                          0.0 * deg, 360.0 * deg);

// --- 4. Volume Logico ---
G4LogicalVolume* filterHousing1_log = new G4LogicalVolume(filterHousing1_solid, 
                                                          Filter_mat, 
                                                          "FilterHousing1_Log");

// --- 5. Posizionamento ---

new G4PVPlacement(0, G4ThreeVector(0, 0, filter1_z_pos),
                  filterHousing1_log, "FilterHousing1_Phys",
                  cryoMother_log, false, 0, true);

ExternalRegion->AddRootLogicalVolume(filterHousing1_log);

// ----------------------------------------------------------------------------------
// -------------------- Alloggiamento Filtri 2 (Filter Housing 2) -------------------
// ----------------------------------------------------------------------------------

// --- 2. Definizione del Solido ---
G4Tubs* filterHousing2_solid = new G4Tubs("FilterHousing2_Solid",
                                          filter2_Rin, filter2_Rout,
                                          filter2_H / 2.0,
                                          0.0 * deg, 360.0 * deg);

// --- 3. Volume Logico ---
// Usiamo lo stesso materiale Filter_mat (o Al pieno se preferisci)
G4LogicalVolume* filterHousing2_log = new G4LogicalVolume(filterHousing2_solid, 
                                                          Filter_mat, 
                                                          "FilterHousing2_Log");

// --- 4. Posizionamento ---
new G4PVPlacement(0, G4ThreeVector(0, 0, filter2_z_pos),
                  filterHousing2_log, "FilterHousing2_Phys",
                  cryoMother_log, false, 0, true);


// Aggiunta alla regione esterna
ExternalRegion->AddRootLogicalVolume(filterHousing2_log);







//------------------------------------------------------------------------------------------------------
//--------------------------  Sensitive Detectors  -------------------------------------------------
//------------------------------------------------------------------------------------------------------

// Get the pointer to the sensitive detector manager.
G4SDManager* SDman = G4SDManager::GetSDMpointer();

// Create and register sensitive detectors for various volumes.
G4String TESarraySDname = "/TESSD";
TESSD* aTESSD = new TESSD(TESarraySDname);
SDman->AddNewDetector(aTESSD);
// Set the sensitive detector for pixel volumes
Bi_log->SetSensitiveDetector(aTESSD);
Au1_log->SetSensitiveDetector(aTESSD);
Au2_log->SetSensitiveDetector(aTESSD);// Create ACD sensitive detector.
G4VSensitiveDetector* ACDarraySD = new ACDSD("ACDSD");
SDman->AddNewDetector(ACDarraySD);
ACDpxl_log->SetSensitiveDetector(ACDarraySD);
inACDpxl_log->SetSensitiveDetector(ACDarraySD);

  // Assign new DummySensitiveDetector to DummySystem
  
  G4VSensitiveDetector* DummySystemSD = new DummySD("DummySD");
  SDman->AddNewDetector(DummySystemSD);
  //logicDummySystem->SetSensitiveDetector(DummySystemSD); // superfici registrazione particelle


//------------------------------------------------------------------------------------------------------
  //---------------------    regions assignment: closer to the detector, lower the Ecut     --------------
  //------------------------------------------------------------------------------------------------------

    // InnerRegion->AddRootLogicalVolume(_log);
    InnerRegion->AddRootLogicalVolume(Au1_log);
    InnerRegion->AddRootLogicalVolume(Bi_log);
    InnerRegion->AddRootLogicalVolume(Au2_log);
    InnerRegion->AddRootLogicalVolume(ACDpxl_log);

    IntermediateRegion->AddRootLogicalVolume(inACDpxl_log);
    
//    ExternalRegion->AddRootLogicalVolume(logicVG3_pz2_Solid);   
   ColorizeByMaterial();
   PrintLogicalVolumesAndRegions();

  return WorldVol_phys;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
