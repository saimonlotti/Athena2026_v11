#include "G4LogicalVolumeStore.hh"
#include "G4RegionStore.hh"
#include "GDMLDetectorConstruction.hh"
#include "ACDSD.hh" //Sensitive Detector Class
#include "DummySD.hh" //DummySensitiveDetector
#include "TESSD.hh"
#include "BSCSD.hh"
#include "SHIELDSD.hh"
#include "G4SDManager.hh"
#include "G4Polycone.hh"
//#include "G4GDMLParser.hh"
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
#include <filesystem>
#include <system_error>

GDMLDetectorConstruction::GDMLDetectorConstruction(
    const std::filesystem::path& coordinatesFallbackDirectory)
: fCoordinatesFallbackDirectory(coordinatesFallbackDirectory), WorldLogVol(0)
{;}

namespace {
std::filesystem::path GetExecutableParentDirectory() {
  std::error_code ec;
  const std::filesystem::path exePath =
      std::filesystem::read_symlink("/proc/self/exe", ec);
  if (ec || exePath.empty()) {
    return {};
  }
  return exePath.parent_path().parent_path();
}
}  // namespace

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
}

// Real implementation: BuildMaterials (moved out of the commented block)
void GDMLDetectorConstruction::BuildMaterials()
{
    G4NistManager* nist = G4NistManager::Instance();

    // Elements
    G4Element* elH  = nist->FindOrBuildElement("H");
    G4Element* elC  = nist->FindOrBuildElement("C");
    G4Element* elN  = nist->FindOrBuildElement("N");
    G4Element* elO  = nist->FindOrBuildElement("O");
    G4Element* elMg = nist->FindOrBuildElement("Mg");
    G4Element* elAl = nist->FindOrBuildElement("Al");
    G4Element* elSi = nist->FindOrBuildElement("Si");
    G4Element* elP  = nist->FindOrBuildElement("P");
    G4Element* elS  = nist->FindOrBuildElement("S");
    G4Element* elCl = nist->FindOrBuildElement("Cl");
    G4Element* elCr = nist->FindOrBuildElement("Cr");
    G4Element* elMn = nist->FindOrBuildElement("Mn");
    G4Element* elFe = nist->FindOrBuildElement("Fe");
    G4Element* elNi = nist->FindOrBuildElement("Ni");
    G4Element* elCu = nist->FindOrBuildElement("Cu");
    G4Element* elZn = nist->FindOrBuildElement("Zn");
    G4Element* elMo = nist->FindOrBuildElement("Mo");

    (void)elP; (void)elS; (void)elZn; (void)elMo; // may be unused in some configurations

    // Aluminum Alloy 6061
    if(!G4Material::GetMaterial("Al6061", false)) {
        G4Material* Al6061 = new G4Material("Al6061", 2.70*g/cm3, 5);
        Al6061->AddElement(elAl, 97.9*perCent);
        Al6061->AddElement(elMg, 1.0*perCent);
        Al6061->AddElement(elSi, 0.6*perCent);
        Al6061->AddElement(elCu, 0.28*perCent);
        Al6061->AddElement(elCr, 0.22*perCent);
    }

    // Stainless Steel 304L
    if(!G4Material::GetMaterial("StainlessSteel304L", false)) {
        G4Material* SS304L = new G4Material("StainlessSteel304L", 8.00*g/cm3, 4);
        SS304L->AddElement(elFe, 69.0*perCent);
        SS304L->AddElement(elCr, 19.0*perCent);
        SS304L->AddElement(elNi, 10.0*perCent);
        SS304L->AddElement(elMn, 2.0*perCent);
    }

    // FR4
    if(!G4Material::GetMaterial("FR4", false)) {
        G4Material* FR4 = new G4Material("FR4", 1.85*g/cm3, 5);
        FR4->AddElement(elSi, 10);
        FR4->AddElement(elO, 25);
        FR4->AddElement(elC, 21);
        FR4->AddElement(elH, 25);
        FR4->AddElement(elCl, 1);
    }

    // Glass Polyimide
    if(!G4Material::GetMaterial("GlassPolyimide", false)) {
        G4Material* GlassPolyimide = new G4Material("GlassPolyimide", 1.95*g/cm3, 2);
        GlassPolyimide->AddElement(elC, 44*perCent);
        GlassPolyimide->AddElement(elO, 56*perCent);
    }

    // SiO2
    if(!G4Material::GetMaterial("SiO2", false)) {
        G4Material* SiO2 = new G4Material("SiO2", 2.32*g/cm3, 2);
        SiO2->AddElement(elSi, 1);
        SiO2->AddElement(elO, 2);
    }

    // Si3N4
    if(!G4Material::GetMaterial("SiliconNitride", false)) {
        G4Material* Si3N4 = new G4Material("SiliconNitride", 3.17*g/cm3, 2);
        Si3N4->AddElement(elSi, 3);
        Si3N4->AddElement(elN, 4);
    }

    // Kapton
    if(!G4Material::GetMaterial("Kapton", false)) {
        G4Material* Kapton = new G4Material("Kapton", 1.42*g/cm3, 4);
        Kapton->AddElement(elC, 22);
        Kapton->AddElement(elH, 10);
        Kapton->AddElement(elN, 2);
        Kapton->AddElement(elO, 5);
    }

    // PEEK
    if(!G4Material::GetMaterial("PEEK", false)) {
        G4Material* PEEK = new G4Material("PEEK", 1.30*g/cm3, 3);
        PEEK->AddElement(elC, 19);
        PEEK->AddElement(elH, 14);
        PEEK->AddElement(elO, 3);
    }

    // Cryophy
    if(!G4Material::GetMaterial("Cryophy", false)) {
        G4Material* cryophy = new G4Material("Cryophy", 8.72*g/cm3, 3);
        cryophy->AddElement(elNi, 81.0*perCent);
        cryophy->AddElement(elMo, 5.0*perCent);
        cryophy->AddElement(elFe, 14.0*perCent);
    }

    // Honeycomb
    if(!G4Material::GetMaterial("Honeycomb", false)) {
        G4double honeycomb_density = (2.70 * g/cm3) * 0.03; // 3% structural density
        G4Material* mat_Honeycomb = new G4Material("Honeycomb", honeycomb_density, 1);
        G4Material* Al6061 = G4Material::GetMaterial("Al6061", false);
        if(Al6061) mat_Honeycomb->AddMaterial(Al6061, 1.0);
    }

}

// --- Colorazione Automatica basata sul Materiale ---

void ColorizeByMaterial() {
    G4LogicalVolumeStore* lvStore = G4LogicalVolumeStore::GetInstance();
    G4NistManager* nist = G4NistManager::Instance();
    
    for (auto const& lv : *lvStore) {
        G4Material* mat = lv->GetMaterial();
        if (!mat) continue; 

        G4String matName = mat->GetName();
        G4double currentDensity = mat->GetDensity();
        G4VisAttributes* visAtt = new G4VisAttributes();

        G4Colour finalColor(1.0, 1.0, 1.0, 0.1); 
        G4bool isVisible = true;
        G4bool forceSolid = true;

        // --- Metalli Nobili e Schermi ---
        if (matName == "G4_Au" || matName == "Au") {
            G4double refDensity = nist->FindOrBuildMaterial("G4_Au")->GetDensity();
            G4double densityRatio = currentDensity / refDensity;
            G4double alpha = 0.8 * densityRatio;
            // Sostituito std::clamp con std::max/std::min per compatibilità C++11
            finalColor = G4Colour(1.0, 0.9, 0.0, std::max(0.05, std::min(alpha, 1.0)));
        }
        else if (matName == "G4_Nb" || matName == "Nb") {
            G4double refDensity = nist->FindOrBuildMaterial("G4_Nb")->GetDensity();
            G4double densityRatio = currentDensity / refDensity;
            G4double alpha = 0.6 * densityRatio;
            finalColor = G4Colour(0.4, 0.7, 1.0, std::max(0.05, std::min(alpha, 1.0)));
        }
        else if (matName == "Cryophy") {
            finalColor = G4Colour(0.3, 0.3, 0.3, 0.8);
        }
        
        // --- Rame e varianti ---
        else if (matName.contains("Cu") || matName.contains("Copper")) {
            G4double refDensity = nist->FindOrBuildMaterial("G4_Cu")->GetDensity();
            G4double densityRatio = currentDensity / refDensity;
            G4double alpha = 0.7 * densityRatio;
            finalColor = G4Colour(0.8, 0.4, 0.1, std::max(0.05, std::min(alpha, 1.0)));
        }

        // --- Alluminio e varianti (Incluso Honeycomb) ---
        else if (matName.contains("Al") || matName.contains("Honeycomb") || matName == "Honeycomb" || matName.contains("DEA") ){
            G4double refDensity = nist->FindOrBuildMaterial("G4_Al")->GetDensity();
            G4double densityRatio = currentDensity / refDensity;
            G4double alpha = 0.5 * densityRatio;
            finalColor = G4Colour(0.6, 0.6, 0.6, std::max(0.05, std::min(alpha, 1.0)));
        }

        // --- Materiali Plastici e Compositi ---
        else if (matName == "PEEK" || matName.contains("Polyimide") || matName == "Polyimide") {
            G4double alpha = 1.0 * (currentDensity / (1.3 * g/cm3));
            finalColor = G4Colour(0.9, 0.9, 0.8, std::max(0.1, std::min(alpha, 1.0)));
        }
        else if (matName == "ElectronicMix_Material" || matName == "DEA1_Material") {
            finalColor = G4Colour(0.2, 0.6, 0.2, 0.6);
        }

        // --- Semiconduttori e Membrane ---
        else if (matName == "G4_Si" || matName == "Si") {
            G4double refDensity = nist->FindOrBuildMaterial("G4_Si")->GetDensity();
            G4double densityRatio = currentDensity / refDensity;
            G4double alpha = 0.4 * densityRatio;
            finalColor = G4Colour(0.0, 0.4, 0.8, std::max(0.05, std::min(alpha, 1.0)));
        }
        else if (matName == "SiliconNitride" || matName == "Si3N4") {
            finalColor = G4Colour(0.0, 1.0, 1.0, 0.6);
        }

        // --- Volumi di supporto e Vuoto ---
        else if (matName == "G4_Galactic" || matName == "G4_AIR") {
            isVisible = false;
        }

        visAtt->SetColour(finalColor);
        visAtt->SetVisibility(isVisible);
        visAtt->SetForceSolid(forceSolid);
        
        lv->SetVisAttributes(visAtt);
    }
}


void BuildThermalFilter(std::string name,
                        G4double z_relative,     // coordinata Z relativa al centro del suo volume madre
                        G4double inner_diameter, // I.D. del filtro
                        G4double frame_OD,      // O.D. della cornice
                        G4double frame_H,       // Altezza della cornice
                        G4double thickness_PI,   // Spessore Polimmide (nm)
                        G4double thickness_Al,   // Spessore Alluminio (nm)
                        G4LogicalVolume* mother_log, // Il volume madre specifico per questo filtro
                        G4Region* region,
                        G4bool has_mesh,         // true se ha la griglia
                        G4double mesh_pitch,
                        G4double bar_width,
                        G4double mesh_H) 
{
    G4NistManager* nist = G4NistManager::Instance();
    G4Material* mat_Al = nist->FindOrBuildMaterial("G4_Al");
    G4Material* mat_Galactic = nist->FindOrBuildMaterial("G4_Galactic");
    (void)mat_Galactic;
    
    (void)mat_Galactic; // may be unused in some configurations
    // Definizione Polimide (PI): C22H10N2O4 (densità ~1.43 g/cm3)
    // Avoid creating duplicate materials when this function is called multiple times:
    G4Material* mat_PI = G4Material::GetMaterial("Polyimide", false);
    if(!mat_PI) {
        // Try common NIST names before creating a new material
        mat_PI = nist->FindOrBuildMaterial("G4_POLYIMIDE");
    }
    if(!mat_PI) {
        mat_PI = nist->FindOrBuildMaterial("G4_KAPTON");
    }
    if(!mat_PI) {
        G4Element* elC = nist->FindOrBuildElement("C");
        G4Element* elH = nist->FindOrBuildElement("H");
        G4Element* elN = nist->FindOrBuildElement("N");
        G4Element* elO = nist->FindOrBuildElement("O");
        mat_PI = new G4Material("Polyimide", 1.43*g/cm3, 4);
        mat_PI->AddElement(elC, 22); mat_PI->AddElement(elH, 10);
        mat_PI->AddElement(elN, 2);  mat_PI->AddElement(elO, 4);
    }

    // Dimensioni del frame
    G4double frame_Rin = inner_diameter / 2.0;
    G4double frame_Rext = frame_OD; // 

    // ------------------------------------------------------------
    // CORNICE DI ALLUMINIO
    // ------------------------------------------------------------
    G4Tubs* frame_solid = new G4Tubs(name + "_Frame_Solid", frame_Rin, frame_Rext, frame_H / 2.0, 0*deg, 360*deg);
    G4LogicalVolume* frame_log = new G4LogicalVolume(frame_solid, mat_Al, name + "_Frame_Log");
    new G4PVPlacement(0, G4ThreeVector(0, 0, z_relative), frame_log, name + "_Frame_Phys", mother_log, false, 0, true);
frame_log->SetRegion(region);
    // ------------------------------------------------------------
    // MEMBRANA (PI + Al) con Step Limiter
    // ------------------------------------------------------------
    G4double membrane_H = thickness_PI + thickness_Al;
    G4Tubs* memb_mother_solid = new G4Tubs(name + "_MembMother_Solid", 0.0, frame_Rin, membrane_H / 2.0, 0*deg, 360*deg);
    G4LogicalVolume* memb_mother_log = new G4LogicalVolume(memb_mother_solid, mat_Galactic, name + "_MembMother_Log");

    // Strato Polimmide
    G4Tubs* pi_solid = new G4Tubs(name + "_PI_Solid", 0.0, frame_Rin, thickness_PI / 2.0, 0*deg, 360*deg);
    G4LogicalVolume* pi_log = new G4LogicalVolume(pi_solid, mat_PI, name + "_PI_Log");
    G4UserLimits* userLimits_PI = new G4UserLimits(thickness_PI / 10.0);
    pi_log->SetUserLimits(userLimits_PI);
    pi_log->SetRegion(region);
    new G4PVPlacement(0, G4ThreeVector(0, 0, -membrane_H/2.0 + thickness_PI/2.0), pi_log, name + "_PI_Phys", memb_mother_log, false, 0, true);

    // Strato Alluminio
    G4Tubs* al_solid = new G4Tubs(name + "_Al_Solid", 0.0, frame_Rin, thickness_Al / 2.0, 0*deg, 360*deg);
    G4LogicalVolume* al_log = new G4LogicalVolume(al_solid, mat_Al, name + "_Al_Log");
    G4UserLimits* userLimits_Al = new G4UserLimits(thickness_Al / 10.0);
    al_log->SetUserLimits(userLimits_Al);
    new G4PVPlacement(0, G4ThreeVector(0, 0, membrane_H/2.0 - thickness_Al/2.0), al_log, name + "_Al_Phys", memb_mother_log, false, 0, true);
    al_log ->SetRegion(region);
    
    // Posizionamento membrana nella cornice
    new G4PVPlacement(0, G4ThreeVector(0, 0, z_relative), memb_mother_log, name + "_MembMother_Phys", mother_log, false, 0, true);

    // ------------------------------------------------------------
    // GRIGLIA DI SUPPORTO (Se presente)
    // ------------------------------------------------------------
    
    if (has_mesh) {

        G4Tubs* mesh_container_solid = new G4Tubs(name + "_MeshContainer_Solid", 0.0, frame_Rin, mesh_H / 2.0, 0*deg, 360*deg);
        G4LogicalVolume* mesh_container_log = new G4LogicalVolume(mesh_container_solid, mat_Galactic, name + "_MeshContainer_Log");
        mesh_container_log->SetRegion(region);

        G4int copyNo = 0;
        
        // Calcoliamo quanti passi servono dal centro al bordo per mantenere la mesh simmetrica rispetto a (0,0)
        G4int n_steps = std::floor(frame_Rin / mesh_pitch);

        for (G4int i = -n_steps; i <= n_steps; ++i) {
            G4double pos = i * mesh_pitch;
            
            // Evitiamo il millesimo di millimetro sul bordo per non avere problemi di tolleranza numerica
            if (std::abs(pos) >= frame_Rin - 0.01*mm) continue; 

            // Calcolo analitico della mezza lunghezza della sbarra in quella specifica posizione
            G4double half_len = std::sqrt(frame_Rin * frame_Rin - pos * pos);
            
            // Se la sbarra è più corta dello spessore del filo stesso (sui bordi estremi), saltala
            if (half_len <= bar_width / 2.0) continue;

            // --- BARRETTE VERTICALI ---
            // Creiamo un solido dedicato con la lunghezza corretta per questa posizione
            G4Box* v_bar_solid = new G4Box(name + "_MeshBar_V_Solid_" + std::to_string(copyNo), 
                                           bar_width / 2.0,  // Metà spessore filo
                                           half_len,         // TAGLIATO SU MISURA PER IL CERCHIO
                                           mesh_H / 2.0);
            
            G4LogicalVolume* v_bar_log = new G4LogicalVolume(v_bar_solid, mat_Al, name + "_MeshBar_V_Log_" + std::to_string(copyNo));
            v_bar_log->SetRegion(region);
            
            new G4PVPlacement(0, G4ThreeVector(pos, 0, 0), v_bar_log, name + "_MeshBar_V_Phys_" + std::to_string(copyNo), mesh_container_log, false, copyNo, false);

            // --- BARRETTE ORIZZONTALI ---
            // Invece di usare le matrici di rotazione (che consumano memoria), scambiamo le mezze lunghezze X e Y nel G4Box
            G4Box* h_bar_solid = new G4Box(name + "_MeshBar_H_Solid_" + std::to_string(copyNo), 
                                           half_len,         // TAGLIATO SU MISURA PER IL CERCHIO
                                           bar_width / 2.0,  // Metà spessore filo
                                           mesh_H / 2.0);
            
            G4LogicalVolume* h_bar_log = new G4LogicalVolume(h_bar_solid, mat_Al, name + "_MeshBar_H_Log_" + std::to_string(copyNo));
            h_bar_log->SetRegion(region);
            
            new G4PVPlacement(0, G4ThreeVector(0, pos, 0), h_bar_log, name + "_MeshBar_H_Phys_" + std::to_string(copyNo), mesh_container_log, false, copyNo, false);

            copyNo++;
        }

        // Posizionamento finale della griglia corretta
        G4double mesh_Z_offset = z_relative + (membrane_H / 2.0) + (mesh_H / 2.0);
        new G4PVPlacement(0, G4ThreeVector(0, 0, mesh_Z_offset), mesh_container_log, name + "_MeshGrid_Phys", mother_log, false, 0, true);
    }



}



// ===============================
// Costruisce un V-Groove completo
// ===============================


void BuildVGrooveStage(std::string name,
                       G4double floor_X, G4double floor_Y,     // Ingombri esterni pavimento
                       G4double hole_diameter,                 // Diametro del foro CIRCOLARE
                       G4double hole_offsetX,                  // Spostamento del foro lungo X (negativo se verso -X)
                       G4double wall_H,                        // Lunghezza della parete lungo la sua pendenza
                       G4double bottom_Y,                      // Base inferiore della parete (lato lungo Y)
                       G4double top_Y,                         // Base superiore della parete (lato lungo Y)
                       G4double z_position,                    // Quota Z assoluta del pavimento rispetto al sensore
                       G4LogicalVolume* mother_log,
                       G4Region* region)
{
    G4NistManager* nist = G4NistManager::Instance();
    G4Material* mat_Al = nist->FindOrBuildMaterial("G4_Al");
    
    G4Material* mat_Honeycomb = G4Material::GetMaterial("Honeycomb", false);
    if(!mat_Honeycomb) {
        G4double honeycomb_density = (2.70 * g/cm3) * 0.03; // 3% di densità strutturale
        mat_Honeycomb = new G4Material("Honeycomb", honeycomb_density, 1);
        mat_Honeycomb->AddMaterial(mat_Al, 1.0);
    }

    G4double t_sandwich = 20.0 * mm; // Spessore totale del pannello
    G4double t_core     = 19.4 * mm; // Spessore del core interno
    G4double tilt_angle = 7.0 * deg; // Angolo di svasatura da CAD

    // ====================================================================
    // 1. COSTRUZIONE E POSIZIONAMENTO DIRETTO DEL PAVIMENTO
    // ====================================================================

    // Creiamo il vettore di traslazione 
    G4ThreeVector hole_translation(hole_offsetX, 0.0, 0.0);

    G4Box* floor_outer = new G4Box("FloorOuter", floor_X/2.0, floor_Y/2.0, t_sandwich/2.0);
    G4Tubs* floor_hole  = new G4Tubs("FloorHole", 0.0, hole_diameter/2.0, t_sandwich/2.0 + 1*mm, 0*deg, 360*deg); // Foro cilindrico
    G4SubtractionSolid* floor_mother_solid = new G4SubtractionSolid(name + "_FloorM_Solid", floor_outer, floor_hole, 0, hole_translation);
    G4LogicalVolume* floor_log = new G4LogicalVolume(floor_mother_solid, mat_Al, name + "_Floor_Log");

    // Core Honeycomb del pavimento
    G4Box* c_floor_out = new G4Box("CF_Out", floor_X/2.0, floor_Y/2.0, t_core/2.0);
    G4Tubs* c_floor_hol = new G4Tubs("CF_Hol", 0.0, hole_diameter/2.0, t_core/2.0 + 1*mm, 0*deg, 360*deg);
    G4SubtractionSolid* core_floor_solid = new G4SubtractionSolid("CF_Solid", c_floor_out, c_floor_hol, 0, hole_translation);
    G4LogicalVolume* core_floor_log = new G4LogicalVolume(core_floor_solid, mat_Honeycomb, name + "_FloorCore_Log");

    if(region) { floor_log->SetRegion(region); core_floor_log->SetRegion(region); }
    
    // Incastro dell'honeycomb nel pavimento
    new G4PVPlacement(0, G4ThreeVector(0, 0, 0), core_floor_log, name + "_FloorCore_Phys", floor_log, false, 0, true);
    
    // Posizionamento del pavimento direttamente nel volume Mondiale (World) alla sua quota Z
    new G4PVPlacement(0, G4ThreeVector(0, 0, z_position), floor_log, name + "_Floor_Phys", mother_log, false, 0, true);

    // ====================================================================
    // 2. COSTRUZIONE E POSIZIONAMENTO DIRETTO DELLA PARETE VERTICALE
    // ====================================================================
    G4Trd* wall_out_solid = new G4Trd(name + "_W_Solid", 
                                      t_sandwich/2.0, t_sandwich/2.0, // Spessore su X
                                      bottom_Y/2.0, top_Y/2.0,         // Larghezze su Y
                                      wall_H/2.0);                     // Lunghezza pendenza
    G4LogicalVolume* wall_out_log = new G4LogicalVolume(wall_out_solid, mat_Al, name + "_Wall_Log");

    G4Trd* wall_core_solid = new G4Trd(name + "_WC_Solid", 
                                       t_core/2.0, t_core/2.0, 
                                       bottom_Y/2.0, top_Y/2.0, 
                                       wall_H/2.0);
    G4LogicalVolume* wall_core_log = new G4LogicalVolume(wall_core_solid, mat_Honeycomb, name + "_WallCore_Log");

    if(region) { wall_out_log->SetRegion(region); wall_core_log->SetRegion(region); }
    
    // Incastro dell'honeycomb nella parete
    new G4PVPlacement(0, G4ThreeVector(0,0,0), wall_core_log, name + "_WallCore_Phys", wall_out_log, false, 0, true);

    // Rotazione modificata: inclina su Y e poi capovolge a 180° su X
    G4RotationMatrix* wall_rot = new G4RotationMatrix();
    wall_rot->rotateY(tilt_angle); 
    wall_rot->rotateX(180.0 * deg);

    // Calcolo della posizione globale (ora specchiata verso il basso rispetto a z_position)
    G4double global_wall_X = - (floor_X / 2.0) + (wall_H / 2.0) * std::sin(tilt_angle);
    G4double global_wall_Z = z_position - (t_sandwich / 2.0) - (wall_H / 2.0) * std::cos(tilt_angle) - 5 * mm; // <--- MODIFICATO: Segni invertiti per andare in -Z

    // Posizionamento della parete direttamente nel volume Mondiale (World)
    new G4PVPlacement(wall_rot, G4ThreeVector(global_wall_X, 0, global_wall_Z), wall_out_log, name + "_Wall_Phys", mother_log, false, 0, true);
}









G4VPhysicalVolume* GDMLDetectorConstruction::Construct()
{
    // Basic NIST materials and elements needed throughout Construct()
    G4NistManager* nist = G4NistManager::Instance();
    G4Material* H   = nist->FindOrBuildMaterial("G4_H");
    G4Material* O   = nist->FindOrBuildMaterial("G4_O");
    G4Material* Si  = nist->FindOrBuildMaterial("G4_Si");
    G4Material* Cu  = nist->FindOrBuildMaterial("G4_Cu");
    G4Material* Bi  = nist->FindOrBuildMaterial("G4_Bi");
    G4Material* Al  = nist->FindOrBuildMaterial("G4_Al");
    G4Material* Ni  = nist->FindOrBuildMaterial("G4_Ni");
    G4Material* Au  = nist->FindOrBuildMaterial("G4_Au");
    G4Material* N   = nist->FindOrBuildMaterial("G4_N");
    G4Material* Fe  = nist->FindOrBuildMaterial("G4_Fe");
    G4Material* C   = nist->FindOrBuildMaterial("G4_C");
    G4Material* Mn  = nist->FindOrBuildMaterial("G4_Mn");
    G4Material* P   = nist->FindOrBuildMaterial("G4_P");
    G4Material* S   = nist->FindOrBuildMaterial("G4_S");
    G4Material* Cr  = nist->FindOrBuildMaterial("G4_Cr");
    G4Material* air = nist->FindOrBuildMaterial("G4_AIR");
    G4Material* Mo  = nist->FindOrBuildMaterial("G4_Mo");
    G4Material* Nb  = nist->FindOrBuildMaterial("G4_Nb");
    G4Material* Ti  = nist->FindOrBuildMaterial("G4_Ti");
    G4Material* BC  = nist->FindOrBuildMaterial("G4_BORON_CARBIDE");
    G4Material* Mg  = nist->FindOrBuildMaterial("G4_Mg");
    G4Material* Zn  = nist->FindOrBuildMaterial("G4_Zn");
    G4Material* W   = nist->FindOrBuildMaterial("G4_W");
    G4Material* Pa  = nist->FindOrBuildMaterial("G4_Pa");
    G4Material* Be  = nist->FindOrBuildMaterial("G4_Be");
    G4Material* G4_Galactic  = nist->FindOrBuildMaterial("G4_Galactic");

    G4Element* elH  = nist->FindOrBuildElement("H");
    G4Element* elC  = nist->FindOrBuildElement("C");
    G4Element* elN  = nist->FindOrBuildElement("N");
    G4Element* elO  = nist->FindOrBuildElement("O");
    G4Element* elMg = nist->FindOrBuildElement("Mg");
    G4Element* elAl = nist->FindOrBuildElement("Al");
    G4Element* elSi = nist->FindOrBuildElement("Si");
    G4Element* elP  = nist->FindOrBuildElement("P");
    G4Element* elS  = nist->FindOrBuildElement("S");
    G4Element* elCl = nist->FindOrBuildElement("Cl");
    G4Element* elCr = nist->FindOrBuildElement("Cr");
    G4Element* elMn = nist->FindOrBuildElement("Mn");
    G4Element* elFe = nist->FindOrBuildElement("Fe");
    G4Element* elNi = nist->FindOrBuildElement("Ni");
    G4Element* elTi = nist->FindOrBuildElement("Ti");
    G4Element* elCu = nist->FindOrBuildElement("Cu");
    G4Element* elZn = nist->FindOrBuildElement("Zn");
    G4Element* elMo = nist->FindOrBuildElement("Mo");

    // silence unused warnings where appropriate
    (void)H;(void)O;(void)Si;(void)Cu;(void)Bi;(void)Al;(void)Ni;(void)Au;
    (void)N;(void)Fe;(void)C;(void)Mn;(void)P;(void)S;(void)Cr;(void)air;(void)Mo;
    (void)Nb;(void)Ti;(void)BC;(void)Mg;(void)Zn;(void)W;(void)Pa;(void)Be;(void)G4_Galactic;
    (void)elH;(void)elC;(void)elN;(void)elO;(void)elMg;(void)elAl;(void)elSi;(void)elP;(void)elS;
    (void)elCl;(void)elCr;(void)elMn;(void)elFe;(void)elNi;(void)elTi;(void)elCu;(void)elZn;(void)elMo;
  // Build materials in helper to reduce Construct() size
  BuildMaterials();

  // Retrieve custom materials created by BuildMaterials() for local use
  G4Material* Al6061 = G4Material::GetMaterial("Al6061", false);
  G4Material* SS304L = G4Material::GetMaterial("StainlessSteel304L", false);
  G4Material* FR4 = G4Material::GetMaterial("FR4", false);
  G4Material* GlassPolyimide = G4Material::GetMaterial("GlassPolyimide", false);
  G4Material* SiO2 = G4Material::GetMaterial("SiO2", false);
  G4Material* Si3N4 = G4Material::GetMaterial("SiliconNitride", false);
  G4Material* Kapton = G4Material::GetMaterial("Kapton", false);
  G4Material* PEEK = G4Material::GetMaterial("PEEK", false);
  G4Material* cryophy = G4Material::GetMaterial("Cryophy", false);
  G4Material* mat_Honeycomb = G4Material::GetMaterial("Honeycomb", false);
    (void)SS304L; (void)GlassPolyimide; (void)cryophy; (void)mat_Honeycomb;




///////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////// regions declaration /////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////////////

  G4Region* InnerRegion =new G4Region("InnerRegion"); //everything directly seen by the detector
  G4Region* IntermediateRegion =new G4Region("IntermediateRegion"); //the FPA not directly seen by the detector
  G4Region* ExternalRegion =new G4Region("ExternalRegion"); //the external region



//////////////////////////////////////////////////////
  // Parameters

  
    G4double phiStart = 0;
    G4double phiTotal = 360;
    G4double XifuPos_x = 0.0*mm;
    G4double XifuPos_y = 0.0*mm;
    G4double Au1_thickness = 20 * nm;
    G4double Bi_thickness = 5.5 * um;
    G4double Au2_thickness = 1.1 * um;
    G4double SiMembrane_thickness = 0.5 * um;
    G4double AuCoating_thickness = 3.5 *um;
    G4double Si2_thickness = 300*um;
    G4double Si2_hole_size = 209 * um;
    G4double arrayelement_thickness = Au1_thickness + Bi_thickness + Au2_thickness + Si2_thickness + AuCoating_thickness;
    G4double array_HalfThickness = arrayelement_thickness * 0.5;
   // G4double XifuPos_z = -array_HalfThickness;
    G4double DetAssembly_H = 82.00 * mm; 
    G4double Wafer_thick = 0.32 * mm;
    G4double TopFlapsThickness = 1 * mm;
    G4double TopFlapsUpThickness = 0.52 * mm;
    G4double Wafer_z_pos = DetAssembly_H/2 - Wafer_thick/2.0 - TopFlapsUpThickness - TopFlapsThickness; 
    G4double Wafer_ACDframe_dist = 0.7*mm;
    G4double XifuPos_z = Wafer_z_pos - Wafer_thick/2.0 - Wafer_ACDframe_dist + 1 *mm;
    G4double bottom_z_absorbers_position = Au1_thickness+Au2_thickness+Bi_thickness;
    G4double ACDthickness = 500*um;
    G4double ACD_distance = 1*mm;
    G4double ACDarrayPos_z = XifuPos_z -1*(ACD_distance+bottom_z_absorbers_position+ACDthickness/2) + 0.16168*mm; //0.16168 mm per portare la superficie della cryoac a z=-1 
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
    G4double SupStructHexPlate_height = 3.70 * mm;
    G4double SupStructHexPlate_apo_in = 17.31 * mm;
    G4double SupStructHexPlate_thick = 25.86 * mm;
    G4double SupStructHexPlate_apo_out = SupStructHexPlate_apo_in + SupStructHexPlate_thick;
    G4double expHall_x = 10*m;
    G4double expHall_y = 10*m;
    G4double expHall_z = 10*m;
    G4double arrayelement_size = 317 * um;

    G4double absorber_size = 310.6 * um;
    G4double z_position = arrayelement_thickness * 0.5;
    G4double TES_z = z_position;
    (void)TES_z; // suppress unused-variable warning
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
    G4double Wafer_R_ext = 43.25 * mm;
    G4double V_simp_SidePanels = 36519 * mm3;//ridotto per sovrapposizione con nb  
    G4double SupStructHexPlate_z_center = ACDarrayPos_z - ACDthickness*0.5 - SupStructHexPlate_height*0.5;
    G4double SidePanels_height = 66.25 * mm;
    G4double SidePanels_z_center = SupStructHexPlate_z_center - SupStructHexPlate_height * 0.5 - SidePanels_height/2;
    G4double SupStructSidePanels_height = 60.45 * mm;
    G4double SupStructSidePanels_z_center = SupStructHexPlate_z_center - SupStructHexPlate_height * 0.5 - SupStructSidePanels_height/2 - 1.8 * mm;
    G4double SidePanels_apo_in = 42.7 * mm; //ridotto per sovrapposizione con nb
    G4double SidePanels_wall = 1.77 * mm;
    G4double SidePanels_apo_out = SidePanels_apo_in + SidePanels_wall;
    G4double V_true_SupStructSidePanels = 18732.909 * mm3;
    G4double V_simp_SupStructSidePanels = 34736.1619 * mm3;
    G4double densityratio3 = V_true_SupStructSidePanels / V_simp_SupStructSidePanels;
    G4double density_SupStructSidePanels_adj = Cu->GetDensity() * densityratio3;
    G4double SupStructSidePanels_apo_in = 40.47 * mm;
    G4double SupStructSidePanels_wall = 2.00 * mm;
    G4double SupStructSidePanels_apo_out = SupStructSidePanels_apo_in + SupStructSidePanels_wall;
    G4double V_true_SupStructRing = 3301.293 * mm3;
    G4double V_simp_SupStructRing = 6203.0697 * mm3;
    G4double density_SupStructRing_base = Cu->GetDensity();
    G4double density_SupStructRing_adj = density_SupStructRing_base * (V_true_SupStructRing / V_simp_SupStructRing);
    G4double SupStructRing_height = 13.35 * mm;
    G4double SupStructExtRing_height = 62.70 * mm;
    G4double SupStructExtRing_z_center = SidePanels_z_center + SidePanels_height/2 - SupStructExtRing_height/2 - 1.8 * mm;
    G4double SupStructSupRing_height = 6.10 * mm;
    G4double SupStructSupRing_z_center = SupStructExtRing_z_center + SupStructExtRing_height * 0.5 - SupStructSupRing_height * 0.5;
    G4double SupStructRing_z_center = SupStructSupRing_z_center - SupStructSupRing_height/2 - SupStructRing_height/2 - 2.7 * mm;
    G4double SupStructRing_R_in = 21.20 * mm;
    G4double SupStructRing_thick = 3.35 * mm;
    G4double SupStructRing_R_out = SupStructRing_R_in + SupStructRing_thick;
    G4double V_true_SupStructExtRing = 40384.998 * mm3;
    G4double V_simp_SupStructExtRing = 98687.845 * mm3;
    G4double density_SupStructExtRing_base = Cu->GetDensity();
    G4double density_SupStructExtRing_adj = density_SupStructExtRing_base * (V_true_SupStructExtRing / V_simp_SupStructExtRing);

    G4double SupStructExtRing_R_in = 33.50 * mm;
    G4double SupStructExtRing_thick = 6.79 * mm;
    G4double SupStructExtRing_R_out = SupStructExtRing_R_in + SupStructExtRing_thick;
    G4double SupStructSupRing_R_in = 29.10 * mm;
    G4double SupStructSupRing_thick = 4.40 * mm;
    G4double SupStructSupRing_R_out = SupStructSupRing_R_in + SupStructSupRing_thick;
    
    //G4double SupStructHexPlate_z_center = SupStructSupRing_z_center + (SupStructSupRing_height * 0.5) + (SupStructHexPlate_height * 0.5);
    G4double AuThick = 0.010 * mm; // 10 micron
    G4double V_true_SupStructHexPlate = 9794.5468 * mm3;
    G4double V_simp_SupStructHexPlate = 19692.9638 * mm3;
    G4double density_SupStructHexPlate_base = Cu->GetDensity();
    G4double density_SupStructHexPlate_adj = density_SupStructHexPlate_base * (V_true_SupStructHexPlate / V_simp_SupStructHexPlate);
    G4double eps = 0.01 * mm;
    G4double PEEK_mother_Rout = 49.00*mm + 2 * AuThick;
    G4double sub_R_bot = 42.77 * mm;
    G4double sub_R_top = 33.83 * mm;
    G4double sub_H = 2 * mm + eps;
    G4double PEEK_base_thick = 2.00 * mm;
    G4double cone_H = 4.5 * mm;
    G4double bevel_H = 0.81 * mm;
    G4double collar_H = 3* mm;
    G4double PEEK_total_height = PEEK_base_thick + cone_H + collar_H; 
    G4double z_PEEK_Mother;// = 2.6 * mm + PEEK_total_height / 2.0; //2.6 è la distanza dal wafer
    //G4double rel_z_base = -PEEK_total_height/2.0 + PEEK_base_thick/2.0;
    G4double extra_height = 1 * mm; // Extra height to accommodate the magnetic coil
    G4double z_base_bottom   = 0.0 * mm;
    G4double z_base_top      = PEEK_base_thick; 
    G4double z_cone_top      = z_base_top + cone_H;
    G4double z_collar_top    = z_cone_top + collar_H + extra_height;
    //G4double PEEK_total_height_poly = PEEK_total_height + extra_height; 
    G4double rel_z_base = z_base_bottom + PEEK_base_thick/2.0;
    G4double rel_z_cone = rel_z_base + PEEK_base_thick/2.0 + cone_H/2.0;
    G4double rel_z_bevel = rel_z_base + PEEK_base_thick/2.0 + cone_H + bevel_H/2.0;
    G4double rel_z_collar = rel_z_base + PEEK_base_thick/2.0 + cone_H + collar_H/2.0;
    G4double z_world = 10.0 * mm;
    (void)z_world; // suppress unused-variable warning
    G4double NbShieldPiece1_height = 24.00 * mm;
    G4double flare_height = 3.98 * mm;
    G4double Nb_Assembly_H = 220.0 * mm;
    G4double NbShieldPiece1_rel_z = -Nb_Assembly_H/2.0 + NbShieldPiece1_height/2.0;
    G4double NbShieldPiece1_R_in = 10.00 * mm;
    G4double NbShieldPiece1_R_out = 10.50 * mm;
    G4double flare_rel_z = NbShieldPiece1_rel_z + NbShieldPiece1_height/2.0 + flare_height/2.0;
    G4double fpa_z_shift = -150.0 * mm; // posizione mother criophy  rispetto a FPA
    (void)fpa_z_shift;
    G4double Nb_Assembly_z_world_shift = -118.9 * mm + (Nb_Assembly_H/2.0 - NbShieldPiece1_height/2.0);
    G4double Nb_Assembly_z_world = 0;
    G4double extMother_Z_world_shift = - 37 * mm; // -37 per allineare il cryophi con fpa shell
    G4double extMother_Z_world = -1 * mm + extMother_Z_world_shift; 
    G4double extMother_H    = 270.00 * mm + 30 * mm; 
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
    G4double Nb_Assembly_Rout = nbTube_seg3_Rout + eps;

    G4double V_true_T0SupportRing = 125800.54 * mm3; 
    G4double V_simp_T0SupportRing = 363262.99 * mm3; 
    G4double T0SupportRing_H    = 48.3 * mm;  //
    G4double T0SupportRing_Rin  = Nb_Assembly_Rout + eps;  //
    G4double T0SupportRing_Rout = 72.5 * mm;  //
    G4double supTube_H    = 64.5 * mm - 6 * mm; // accorciato per sovrapposizioni
    G4double supTube_Rin  = 12.0 * mm;
    G4double supTube_Rout = 13.3 * mm;
    G4double flare_bottom_world = Nb_Assembly_z_world + flare_rel_z - (flare_height * 0.5);
    G4double contact_Z_rel = flare_bottom_world - extMother_Z_world;
    G4double supTube_z_center = contact_Z_rel - (supTube_H * 0.5) - 5.4 *mm ;
    G4double arm_L = 58.2 * mm;
    G4double arm_W = 14.3 * mm;
    G4double arm_T = 2.9 * mm; 
    G4double arm_z_center = contact_Z_rel - (arm_T * 0.5) - 2.4 *mm ;
    G4double tube_ratio = 6987.4949 / 6485.116; //
    G4double arm_ratio = 2593.7789 / 2434.93758; //
    G4double T0ColdFingerBase_X = 10.0 * mm; //
    G4double T0ColdFingerBase_Y = 5.0 * mm;  //
    G4double T0ColdFingerBase_Z = 15.0 * mm; //
    G4double T0ColdFingerTube_H = 59.9 * mm; //
    G4double T0ColdFingerTube_Rin_bot = 0.9 * mm; //
    G4double T0ColdFingerTube_Rout_bot = 2.4 * mm; //
    G4double T0ColdFingerTube_Rin_top = 7.4 * mm; //
    G4double T0ColdFingerTube_Rout_top = 8.2 * mm; //
    G4double T0ColdFingerFunnel_H = 28.9 * mm; //
    G4double T0ColdFingerFunnel_Rin_bot = 7.4 * mm; //
    G4double T0ColdFingerFunnel_Rout_bot = 8.2 * mm; //
    G4double T0ColdFingerFunnel_Rin_top = 23.7 * mm; //
    G4double T0ColdFingerFunnel_Rout_top = 28.6 * mm; //
    G4double series_gap = 1.1 * mm;      
    G4double bottom_offset = 4.3 * mm;
    G4double T0ColdFingerBase_z_center = supTube_z_center - (supTube_H * 0.5) + bottom_offset + (T0ColdFingerBase_Z / 2.0);
    G4double T0ColdFingerTube_z_center = T0ColdFingerBase_z_center + T0ColdFingerBase_Z/2.0 + series_gap + (T0ColdFingerTube_H / 2.0);
    G4double T0ColdFingerFunnel_z_center = T0ColdFingerTube_z_center + T0ColdFingerTube_H/2.0 + series_gap + T0ColdFingerFunnel_H/2.0;
    (void)T0ColdFingerFunnel_z_center;
    //G4double fpaMother_H    = 683.00 * mm;

    G4double fpaMother_H    = 443.00 * mm - 110 * mm + 30 * mm;
    G4double fpaMother_Rout = 252.50 * mm; 
    (void)fpaMother_Rout;
    G4double z_shift_internal = 159.237 * mm; 
    G4double extMother_pos_z = z_shift_internal - (-39.507 * mm); // cryoMainTube_Phys è piazzato a z = -39.507 dentro extMother_log.
    (void)extMother_pos_z;
    G4double fpa_z_world = 0.0 * mm; // posizione mother FPA 
    G4double plateThick = 8.0 * mm;
    G4double T2StageHolder_z_rel   = - 175 * mm; // posizione della piastra di supporto FPA rispetto alla mother FPA 
    G4double V_true_fpaBase = 174844.84 * mm3; 
    G4double V_simp_fpaBase = 1321203.1 * mm3; 
    G4double fpaBase_H    = 22.0 * mm; 
    G4double fpaBase_Rin  = 22.0 * mm; 
    G4double fpaBase_Rout = 140.0 * mm; 
    G4double T2StagePlate_z_rel = T2StageHolder_z_rel + plateThick/2.0 + fpaBase_H/2.0; // Posizione Z relativa a extMother_log
    G4double triThick = 10.0 * mm; 
    G4double frame_radial_dist = 85.48 * mm; // Distanza dal centro per i telai
    G4double box_radial_dist   = - 99.13 * mm; // Distanza per le scatole
    //G4double frame_z_center = - 35.0 * mm; // Quota per i telai //allineato con shell
    G4double box_z_center   = - 24.5 * mm; // Quota per le scatole
    (void)box_z_center;
    G4double fpaBaseThick = 4.6 * mm;
    G4double fpaShellTopThick = 2.0 * mm;
    G4double topHoleRadius = 30.0 * mm;
    (void)topHoleRadius;
    G4double fpaHexBase_z_rel = T2StagePlate_z_rel + fpaBase_H /2.0 + fpaBaseThick/2.0; //Posizione Z relativa a extMother_log
    G4double shell_H = 194.4 * mm; 
    G4double fpaNeck_H    = 35.9 * mm; //
    G4double fpaNeck2_H    = 1.8 * mm; //
    G4double fpaNeck_RinTop  = 30.0 * mm; //
    G4double fpaNeck_Rin  = 37.5 * mm; //
    G4double fpaNeck_Rout = 39.0 * mm; //
    G4double shell_halfH = shell_H / 2.0;
    G4double T2Shelll_z_rel = fpaHexBase_z_rel + fpaBaseThick/2.0 + shell_halfH;
    G4double shell_R1in  = 138.4 * mm; // Raggio interno fondo
    G4double shell_R1out = 141.1 * mm; // Raggio esterno fondo
    G4double shell_R2in  = 108.9 * mm; // Raggio interno cima
    G4double shell_R2out = 111.7 * mm; // Raggio esterno cima
    G4double fpaShellTop_z_rel = T2Shelll_z_rel + shell_H/2.0 + fpaShellTopThick/2.0; //Posizione Z relativa a extMother_log
    G4double fpaNeck_z_rel = fpaShellTop_z_rel + fpaShellTopThick/2.0 + fpaNeck_H/2.0;
    G4double fpaNeck2_z_rel = fpaNeck_z_rel + fpaNeck_H/2.0 + fpaNeck2_H/2.0;
    G4double win_base = 195.7 * mm;
    G4double win_top  = 1.0 * mm; 
    G4double win_H    = (win_base /2. * pow(3,0.5)); 
    G4double radial_dist = 125.0 * mm; 
    G4double win_z_pos = -shell_H / 2.0 + 15.4 * mm + win_H / 2.0;
    G4double frame_z_center = win_z_pos + T2Shelll_z_rel; 
    G4double FPAframeBox_halfThick = 26.9 / 2.0 * mm;
//    G4double FPAframeBox_radial_dist = 158.85 * mm; 
    G4double FPAframeBox_radial_dist = 142 * mm; 
    G4double FPAframeBox_z_offset = frame_z_center;
    G4double EMC_ADR_H  = 244.0 * mm;
    G4double EMC_ADR_Rin    = 190.0 * mm;
    G4double EMC_ADR_Rout   = 191.0 * mm;
    G4double EMC_ADR_base_H        = 1.0 * mm;
    G4double EMC_ADR_base_Rout     = 191.0 * mm;
    G4double gap_cryo_to_EMC_ADR = 161.0 * mm;
    G4double cryoTube1_bottom = cryoTube1_z_rel - (cryoTube1_H / 2.0);
    G4double EMC_ADR_top = cryoTube1_bottom - gap_cryo_to_EMC_ADR;
    G4double EMC_ADRTube_z_pos = EMC_ADR_top - (EMC_ADR_H / 2.0);
    G4double EMC_ADRBase_z_pos = EMC_ADR_top - EMC_ADR_H - (EMC_ADR_base_H / 2.0);
    (void)EMC_ADRTube_z_pos; (void)EMC_ADRBase_z_pos;
    G4double EMC_ADR_outerMother_R = 262.5 * mm;
    G4double EMC_ADR_outerMother_H = 685.0 * mm + 30 * mm;
    G4double cryoBottom = cryoTube1_z_rel - (cryoTube1_H / 2.0);
    (void)cryoBottom;
    G4double EMC_ADR_outerMother_shift = 63.5 * mm;
    //G4double EMC_ADR_outerMother_z_pos = cryoBottom - EMC_ADR_outerMother_shift; // Il centro è a 63.5 mm sotto il fondo di cryoTube1
    G4double EMC_ADR_outerMother_z_pos = 0.0 * mm; // Il centro è a 63.5 mm sotto il fondo di cryoTube1
    G4double EMC_ADRTube_shift = 161.0 * mm; // La cima dello schermo è a 161 mm dal cryoBottom. 
    G4double local_shield_top = -(EMC_ADRTube_shift - EMC_ADR_outerMother_shift);
    G4double EMC_ADR_local_tube_z = local_shield_top - (EMC_ADR_H / 2.0);
    G4double EMC_ADR_local_base_z = local_shield_top - EMC_ADR_H - (EMC_ADR_base_H / 2.0);
    G4double plate_Rin  = 39.1 * mm;
    G4double plate_Rout = 165.0 * mm;
    G4double plate_H    = 12.0 * mm;
    G4double rim_Rin  = 249.0 * mm;
    G4double rim_Rout = 262.5 * mm;
    G4double rim_H    = 41.0 * mm;
    G4double baseRing_Rin  = 130.0 * mm;
    G4double baseRing_Rout = 262.5 * mm;
    G4double baseRing_H    = 8.0 * mm;
    G4double plate_z_pos = EMC_ADR_local_tube_z + EMC_ADR_H / 2.0 ; 

    G4double EMC_ADR_baseRing_z_pos = plate_z_pos + (plate_H / 2.0) + (rim_H / 2.0) + rim_H / 2.0 - baseRing_H / 2.0;
    G4double rim_z_pos = EMC_ADR_baseRing_z_pos - (baseRing_H / 2.0) - (rim_H / 2.0); 
    
    G4double EMC_ADR_cone_H     = 392.0 * mm;
    G4double EMC_ADR_cone_R1in  = 237.5 * mm; // Bottom
    G4double EMC_ADR_cone_R1out = 238.5 * mm; // Bottom
    G4double EMC_ADR_cone_R2in  = 172.5 * mm; // Top
    G4double EMC_ADR_cone_R2out = 173.2 * mm; // Top
    G4double cone_z_pos = EMC_ADR_baseRing_z_pos + baseRing_H/2.0 + EMC_ADR_cone_H/2.0;
    G4double EMC_ADR_topCap_Rin  = 40.0 * mm;
    G4double EMC_ADR_topCap_Rout = 173.2 * mm;
    G4double EMC_ADR_topCap_H    = 1.0 * mm;
    G4double topCap_z_pos = cone_z_pos + (EMC_ADR_cone_H / 2.0) + (EMC_ADR_topCap_H / 2.0);
    G4double topCap_upper_surface = topCap_z_pos + (EMC_ADR_topCap_H / 2.0);
    G4double gap_to_outer_lid = 36.6 * mm;
    G4double T4Stage20K_Rin      = 348.0 * mm;
    G4double T4Stage20K_Rout     = 349.0 * mm;
    G4double T4Stage20K_H        = 757.1 * mm; // Altezza del tubo cilindrico
    G4double T4Stage20K_lid_H    = 1.0 * mm;   // Spessore dei coperchi
    G4double T4Stage20K_lid_Rin  = 60.7 * mm;  // Foro nel coperchio superiore
    G4double outer_assembly_top_Z = topCap_upper_surface + gap_to_outer_lid + T4Stage20K_lid_H;
    G4double T4Stage20KTopLid_z = outer_assembly_top_Z - (T4Stage20K_lid_H / 2.0);
    G4double T4Stage20KTube_z   = outer_assembly_top_Z - T4Stage20K_lid_H - (T4Stage20K_H / 2.0);
    G4double T4Stage20KBotLid_z = outer_assembly_top_Z - T4Stage20K_lid_H - T4Stage20K_H - (T4Stage20K_lid_H / 2.0);
    G4double T4Stage20KTop_upper_surface = T4Stage20KTopLid_z + (T4Stage20K_lid_H / 2.0);
    G4double gap_to_T5Stage50K = 19.6 * mm; //
    G4double T5Stage50K_inner_ceiling_Z = T4Stage20KTop_upper_surface + gap_to_T5Stage50K;
    G4double T5Stage50K_tube_Rin    = 470.0 * mm;
    G4double T5Stage50K_tube_Rout   = 473.0 * mm;
    G4double T5Stage50K_tube_H      = 795.7 * mm;
    G4double T5Stage50K_topLid_H    = 4.0 * mm;
    G4double T5Stage50K_topLid_Rin  = 63.1 * mm;
    G4double T5Stage50K_botLid_H    = 3.0 * mm;
    G4double T5Stage50K_topLid_z = T5Stage50K_inner_ceiling_Z + (T5Stage50K_topLid_H / 2.0);
    G4double T5Stage50K_tube_z   = T5Stage50K_inner_ceiling_Z - (T5Stage50K_tube_H / 2.0);
    G4double T5Stage50K_botLid_z = T5Stage50K_inner_ceiling_Z - T5Stage50K_tube_H - (T5Stage50K_botLid_H / 2.0);
    G4double filter1_H       = 56.0 * mm;
    G4double filter1_Rin     = 73.5 * mm;
    G4double filter1_RoutTop = 105.0 * mm;
    G4double filter1_RoutBot = 94.5 * mm; 
    G4double filter1_z_pos = T5Stage50K_inner_ceiling_Z + T5Stage50K_topLid_H + filter1_H / 2.0;
    G4double filter2_H    = 217.0 * mm;
    G4double filter2_Rin  = 96.6 * mm;
    G4double filter2_Rout = 105.0 * mm;
    G4double filter2_z_pos = filter1_z_pos + (filter1_H / 2.0) + (filter2_H / 2.0);
    G4double cryoMother_R = 473.0 * mm;
    G4double cryoMother_H = 1075.7 * mm + 300 * mm; 
    G4double z_xifu_rel = 334.35 * mm;    //(Z superficie Xifu = 334.35 mm nel world senza shift)
    //G4double cryoMother_z_pos = topCap_z_pos + EMC_ADR_topCap_H / 2.0 + 333.2*mm - (cryoMother_H / 2.0) - z_xifu_rel; 
    G4double cryoMother_z_pos = topCap_z_pos + EMC_ADR_topCap_H / 2.0 + 333.2*mm - (cryoMother_H / 2.0) - z_xifu_rel + 139.357 * mm - 0.00205982 * mm; //superficie del detector in z=0
    G4double DetAssembly_Rout = nbTube_seg_Rin;// 51.50 * mm;
    G4double delta_lowpeek = 6.4*mm; // il gap tra il top del niobio e il top dello shielding di peek
    z_PEEK_Mother = cap_z_center - cap_height/2.0 - PEEK_total_height - delta_lowpeek;
    G4double WaferCoating_thick = 3 * um;
    G4double Wafer_PEEK_dist = 2.6*mm;
    (void)Wafer_PEEK_dist;
//    G4double DetAssembly_z_rel = Wafer_z_pos - Wafer_thick/2.0 - WaferCoating_thick/2.0 - 0.7 * mm  - ACD_Mother_Z_Half; 
    G4double DetAssembly_z_rel = z_PEEK_Mother - PEEK_total_height/2.0 - 2.6 * mm + TopFlapsThickness + TopFlapsUpThickness - DetAssembly_H/2.0 + 5 * mm; 
    G4double Wafer_inner_apothem = 6.8 * mm;
    G4double WaferCoating_z_pos = Wafer_z_pos - Wafer_thick * 0.5 - WaferCoating_thick * 0.5;
    G4double TopFlapsDensityratio = 0.7056;
    G4double TopFlapsPos_z = Wafer_z_pos + Wafer_thick*0.5 + TopFlapsThickness*0.5;
    //G4double VerticalGap = 1.27 * mm;
    G4double TopFlapsUpPos_z = TopFlapsPos_z + (TopFlapsThickness * 0.5) + (TopFlapsUpThickness * 0.5); 

    G4double t_Au = 2 * um;










  //------------------ Get WORLD Logical Volume ----------------------------------------

  //G4LogicalVolume* WorldLogVol = fParser.GetVolume("worldVOL");

    G4Box* WorldVol_box = new G4Box("WorldVol",expHall_x,expHall_y,expHall_z);
    WorldLogVol = new G4LogicalVolume(WorldVol_box, G4_Galactic,"WorldVol",0,0,0);
    WorldVol_phys = new G4PVPlacement(0,G4ThreeVector(),WorldLogVol,"WorldVol",0,false,0);

// ----------------------------------------------------------------------------------
// ---------------------------- Cryostat Mother Volume  -----------------------------
// ----------------------------------------------------------------------------------

// --- 2. Definizione del Solido e Logico ---
/*G4Tubs* cryoMother_solid = new G4Tubs("CryoMother_Solid",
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
*/

G4double cryoMother_R_narrow = filter2_Rout + 10.0 * mm; 

// --- 2. Definizione dei Piani Z e dei Raggi per il G4Polycone ---
const G4int numZPlanesCM = 4;

G4double zPlanesCM[numZPlanesCM] = {
    -cryoMother_H / 2.0,                             // 0: Base inferiore del cilindro grande
     cryoMother_H / 2.0 - filter2_H - filter1_H,                // 1: Fine del cilindro grande (inizio restringimento)
     cryoMother_H / 2.0 - filter2_H - filter1_H + 1.0 * mm,     // 2: Fine del biseau/rampa di transizione obliqua
     cryoMother_H / 2.0                              // 3: Estremità superiore (cima del collo stretto)
};

G4double rInnerCM[numZPlanesCM] = { 0.0, 0.0, 0.0, 0.0 }; // Solido pieno internamente

G4double rOuterCM[numZPlanesCM] = {
    cryoMother_R,         // 0: Raggio massimo originale
    cryoMother_R,         // 1: Mantiene il raggio massimo fino alla transizione
    cryoMother_R_narrow,  // 2: Raggio ridotto dopo la rampa obliqua
    cryoMother_R_narrow   // 3: Mantiene il raggio ridotto fino alla fine
};

// --- 3. Creazione del Solido e del Logico ---
G4Polycone* cryoMother_solid = new G4Polycone("CryoMother_Solid",
                                             0.0 * deg, 360.0 * deg,
                                             numZPlanesCM,
                                             zPlanesCM,
                                             rInnerCM,
                                             rOuterCM);

G4LogicalVolume* cryoMother_log = new G4LogicalVolume(cryoMother_solid, 
                                                      G4_Galactic, 
                                                      "CryoMother_Log");

// --- 4. Associazione alla Regione Esterna ---
ExternalRegion->AddRootLogicalVolume(cryoMother_log);

// --- 5. Posizionamento Z nel World ---

new G4PVPlacement(0, G4ThreeVector(0, 0, cryoMother_z_pos),
                  cryoMother_log, "CryoMother_Phys",
                  WorldLogVol, false, 0, true);


// ----------------------------------------------------------------------------------
// -------------------- Volume Madre dell'EMC_ADR --------------------------
// ----------------------------------------------------------------------------------

G4Tubs* EMC_ADR_outerMother_solid = new G4Tubs("EMC_ADR_OuterMother_Solid",
                                           0.0 * mm, EMC_ADR_outerMother_R,
                                           EMC_ADR_outerMother_H / 2.0,
                                           0.0 * deg, 360.0 * deg);

G4LogicalVolume* EMC_ADR_outerMother_log = new G4LogicalVolume(EMC_ADR_outerMother_solid, 
                                                           G4_Galactic, // Materiale di fondo
                                                           "EMC_ADR_outerMother_log");

EMC_ADR_outerMother_log->SetRegion(ExternalRegion);
ExternalRegion->AddRootLogicalVolume(EMC_ADR_outerMother_log);

new G4PVPlacement(0, G4ThreeVector(0, 0, EMC_ADR_outerMother_z_pos),
                  EMC_ADR_outerMother_log, "EMC_ADR_OuterMother_Phys",
                  cryoMother_log, false, 0, true);

// ----------------------------------------------------------------------------------
// ----------------------- FPA Assembly Mother Volume -------------------------------
// ----------------------------------------------------------------------------------

// 2. Definizione del Solido
/*
G4Tubs* fpaMother_solid = new G4Tubs("FPA_Mother_Solid",
                                      0.0 * mm,           // Raggio interno
                                      fpaMother_Rout,     // Raggio esterno (R262.5)
                                      fpaMother_H / 2.0,  // Metà altezza (341.5)
                                      0.0 * deg, 360.0 * deg);
*/

G4Cons* fpaMother_solid = new G4Cons("FPA_Mother_Solid",
                                         0.0 * mm, EMC_ADR_cone_R1in - 15 * mm, 
                                         0.0 * mm, EMC_ADR_cone_R2in - 10 * mm, 
                                         (fpaMother_H - 25. * mm)/ 2.0,              
                                         0.0 * deg, 360.0 * deg);



// 3. Volume Logico
G4LogicalVolume* fpaMother_log = new G4LogicalVolume(fpaMother_solid, 
                                                     G4_Galactic, 
                                                     "FPA_Mother_Log");

// 4.  Posizionamento
G4VPhysicalVolume* fpa_phys = new G4PVPlacement(0, 
                                                G4ThreeVector(0, 0, fpa_z_world + EMC_ADR_outerMother_shift + EMC_ADRTube_shift + 10 * mm - 65 * mm),
                                                fpaMother_log, 
                                                "FPA_Mother_Phys", 
                                                EMC_ADR_outerMother_log, 
                                                false, 
                                                0, 
                                                true);

    (void)fpa_phys; // suppress unused-variable warning

// 7. Regione
IntermediateRegion->AddRootLogicalVolume(fpaMother_log);

// ----------------------------------------------------------------------------------
// -----------------------  Cryophi Mother Volume -------------------------------
// ----------------------------------------------------------------------------------

// 2. Definizione del Solido (Cilindro pieno per contenere tutto)
/*
G4Tubs* extMother_solid = new G4Tubs("ExternalShield_Mother_Solid",
                                      0.0 * mm,           // Raggio interno
                                      extMother_Rout,     // 
                                      extMother_H / 2.0,  // 
                                      0.0 * deg, 360.0 * deg);*/

const G4int MnumZPlanes = 8;

G4double MzPlanes[MnumZPlanes] = {
    -extMother_H / 2.0,
    -extMother_H / 2.0 + 55 * mm,  
    -extMother_H / 2.0 + 55.1 * mm,  
    -extMother_H / 2.0 + 58 * mm,        
    -extMother_H / 2.0 + 58.1 * mm,   
    extMother_H / 2.0 - 64.1 * mm,   
    extMother_H / 2.0 - 64 * mm,   
    extMother_H / 2.0 - 23.75 * mm//,
    //extMother_H / 2.0 - 23.74 * mm,
    //extMother_H / 2.0 - 10 * mm //lo accorcio per evitare sovrapposizioni cn emcadrtopcap      
};

// 3. Raggio interno (rimane 0.0 perché il volume madre è un solido pieno)
G4double MrInner[MnumZPlanes] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};

// 4. Raggio esterno per ciascun piano Z
G4double MrOuter[MnumZPlanes] = {
    20.0 * mm,  
    20.0 * mm,          
    extMother_Rout + 0.1 * mm,         
    extMother_Rout + 0.1 * mm,         
    78.5 * mm,      
    78.5 * mm,      
    cryoTopTube_Rout + 0.1 * mm,
    cryoTopTube_Rout + 0.1 * mm//,
    //fpaNeck_RinTop - 0.1 * mm,
    //fpaNeck_RinTop - 0.1 * mm
};

// 5. Creazione del nuovo solido Polycone
G4Polycone* extMother_solid = new G4Polycone("ExternalShield_Mother_Solid",
                                             0.0 * deg, 360.0 * deg,
                                             MnumZPlanes,
                                             MzPlanes,
                                             MrInner,
                                             MrOuter);

// 3. Volume Logico
G4LogicalVolume* extMother_log = new G4LogicalVolume(extMother_solid, 
                                                     G4_Galactic, 
                                                     "ExternalShield_Mother_Log");


new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, extMother_Z_world + 64 * mm), 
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

const G4int numZPlanesNbAss = 6;
G4double zPlanesNbAss[] = {
    -Nb_Assembly_H / 2.0 - 20 * mm,       // Fondo, allungato per contenere coldfingertube 
    -Nb_Assembly_H / 2.0 + NbShieldPiece1_height - 1 * mm,
    -Nb_Assembly_H / 2.0 + NbShieldPiece1_height + 1 * mm,      // Centro
    Nb_Assembly_H / 2.0 - 83 * mm, //restringimento
    Nb_Assembly_H / 2.0 - 83 * mm + 18 * mm,      
    Nb_Assembly_H / 2.0         // Sommità
};

G4double rInnerNbAss[] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0}; 

G4double rOuterNbAss[] = {
    NbShieldPiece1_R_out+1*mm,    
    NbShieldPiece1_R_out+1*mm,   
    Nb_Assembly_Rout,
    Nb_Assembly_Rout,
    cryoTopTube_Rin - 1 * mm, // Aggiungo un piccolo margine per evitare problemi di coincidenza geometrica
    cryoTopTube_Rin - 1 * mm // Aggiungo un piccolo margine per evitare problemi di coincidenza geometrica       
};

// 2. Crea il nuovo solido per Nb_Assembly
G4Polycone* Nb_Assembly_solid = new G4Polycone("Nb_Assembly_Solid",
                                               0.0 * deg, 360.0 * deg, // Angoli
                                               numZPlanesNbAss,
                                               zPlanesNbAss,
                                               rInnerNbAss,
                                               rOuterNbAss);
                                                     
G4LogicalVolume* Nb_Assembly_log = new G4LogicalVolume(Nb_Assembly_solid, 
                                                     G4_Galactic, 
                                                     "Nb_Assembly_Log");

                                                     
// ----------------------------------------------------------------------------------
// -----------------------  Detector Assembly Mother Volume -------------------------------
// ----------------------------------------------------------------------------------

// 2. Definizione del Solido (Cilindro pieno per contenere tutto)
G4Tubs* DetAssembly_solid = new G4Tubs("DetectorAssembly_Mother_Solid",
                                      0.0 * mm,           // Raggio interno
                                      DetAssembly_Rout,   // Raggio esterno 
                                      DetAssembly_H / 2.0,  // Metà altezza
                                      0.0 * deg, 360.0 * deg);

// 3. Volume Logico
G4LogicalVolume* DetAssembly_log = new G4LogicalVolume(DetAssembly_solid, 
                                                     G4_Galactic, 
                                                     "DetectorAssembly_Mother_Log");


new G4PVPlacement(0, G4ThreeVector(0, 0, DetAssembly_z_rel), DetAssembly_log, "DetAssembly_Mother", Nb_Assembly_log, false, 0, false);



// ----------------------------------------------------------------------------------
    // ----------------------------------------------------------------------------------
    //------------------ Detector parameterisation --------------------------------------
    // ----------------------------------------------------------------------------------
    // ----------------------------------------------------------------------------------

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
    
    Xifu_phys=new G4PVPlacement(0, G4ThreeVector(XifuPos_x,XifuPos_y,XifuPos_z+0.0001*um  ),Xifu_log,"Xifu",DetAssembly_log, false, 0);

// La superficie top di Xifu coincide con z = 0 nel frame di Nb_Assembly, calcolo la posizione Z di questa superficie nel frame del mondo: //da aggiornare
    G4double z_surface =
    cryoMother_z_pos
  + EMC_ADR_outerMother_z_pos
  + (fpa_z_world + EMC_ADR_outerMother_shift + EMC_ADRTube_shift + 10 * mm)
  + extMother_Z_world;

        (void)z_surface; // suppress unused-variable warning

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


const std::filesystem::path exeParent = GetExecutableParentDirectory();
  if (!exeParent.empty()) {
    fCoordinatesFallbackDirectory = exeParent;
  }

  std::filesystem::path coordinatesFile =
      "/home/simone_lotti/simulazioni/Athena2026_SPLV10.4/Center_coordinates.txt";
  if (!std::filesystem::is_regular_file(coordinatesFile)) {
    coordinatesFile = fCoordinatesFallbackDirectory / "Center_coordinates.txt";
  }

  G4cout << "[GDMLDetectorConstruction] Using coordinatesFile: "
         << coordinatesFile << G4endl;


  XifuParameterisation* param = new XifuParameterisation(coordinatesFile.string());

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
new G4PVPlacement(0, G4ThreeVector(0, 0, ACDarrayPos_z ), ACD_Mother_Log, "ACD_Mother_Phys", DetAssembly_log, false, 0);
ACD_Mother_Log->SetVisAttributes(G4VisAttributes::GetInvisible());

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
			pxlshortside);   
            
G4SubtractionSolid* ACDsub=new G4SubtractionSolid("ACDsubtraction",ACDpxl, inACDpxl);

  ACDpxl_log =new G4LogicalVolume(ACDsub,Si,"ACDpxl");

//pxl1

   ACDpxl_phys=new G4PVPlacement(0, G4ThreeVector(ACDarrayPos1_x,ACDarrayPos1_y,0),ACDpxl_log,"1",ACD_Mother_Log, false, 0);

//pxl2

   ACDpxl_phys=new G4PVPlacement(transform2,ACDpxl_log,"2",ACD_Mother_Log, false, 0);

//pxl3

   ACDpxl_phys=new G4PVPlacement(transform3,ACDpxl_log,"3",ACD_Mother_Log, false, 0);

//pxl4

   ACDpxl_phys=new G4PVPlacement(transform4,ACDpxl_log,"4",ACD_Mother_Log, false, 0);

    // -------------------------------------------------------
    // ------------------ CryoAC frame -----------------------
    // -------------------------------------------------------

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

// -----------------------------------------------------------------
// ----------------------------- SM1 bracket -----------------------
// -----------------------------------------------------------------

G4double SM1bracket_r_ext[2] = {SM1bracket_apothem_ext, SM1bracket_apothem_ext};
G4double SM1bracket_r_int[2] = {0, 0};
G4double SM1bracket_z_p[2] = {-SM1bracket_thickness*0.5, SM1bracket_thickness*0.5};

G4Polyhedra* SM1bracket = new G4Polyhedra("SM1bracket", 0, 360*deg, 6, 2, SM1bracket_z_p, SM1bracket_r_int, SM1bracket_r_ext);

// Volume Logico
G4LogicalVolume* SM1bracket_log = new G4LogicalVolume(SM1bracket, Cu, "SM1bracket_Log");

// Volume fisico
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, ACDarrayPos_z - ACDthickness*0.5 - SM1bracket_cryoacdistance - SM1bracket_thickness*0.5 - 0.15 * mm ), 
                  SM1bracket_log, 
                  "SM1bracket_Phys1", 
                  DetAssembly_log, 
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
G4LogicalVolume* SM1bracket_2_log = new G4LogicalVolume(SM1bracket_2, Cu, "SM1bracket_2_Log");

// Volume fisico
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, ACDarrayPos_z - ACDthickness*0.5 - SM1bracket_2_thickness*0.5 - 0.15 * mm ), 
                  SM1bracket_2_log, 
                  "SM1bracket_Phys2", 
                  DetAssembly_log, 
                  false, 
                  0,
                  true);

InnerRegion->AddRootLogicalVolume(SM1bracket_2_log);// piece 3

G4double SM1bracket_3_r_ext[2] = {SM1bracket_3_apothem_ext, SM1bracket_3_apothem_ext};
G4double SM1bracket_3_r_int[2] = {SM1bracket_3_apothem_int, SM1bracket_3_apothem_int};
G4double SM1bracket_3_z_p[2] = {-SM1bracket_3_thickness*0.5, SM1bracket_3_thickness*0.5};

G4Polyhedra* SM1bracket_3 = new G4Polyhedra("SM1bracket_3", 0, 360*deg, 6, 2, SM1bracket_3_z_p, SM1bracket_3_r_int, SM1bracket_3_r_ext);

// Volume Logico
G4LogicalVolume* SM1bracket_3_log = new G4LogicalVolume(SM1bracket_3, Cu, "SM1bracket_3_Log");

// Volume fisico
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, ACDarrayPos_z - ACDthickness*0.5 - SM1bracket_2_thickness + SM1bracket_3_thickness * 0.5 - 0.15 * mm    ), 
                  SM1bracket_3_log, 
                  "SM1bracket_Phys3", 
                  DetAssembly_log, 
                  false, 
                  0,
                  true);

InnerRegion->AddRootLogicalVolume(SM1bracket_3_log);

//piece 4

G4Box* SM1bracket_box = new G4Box("SM1bracket_box", SM1bracket_box_x*0.5, SM1bracket_box_y*0.5, SM1bracket_box_z*0.5);
G4LogicalVolume* SM1bracket_4_log = new G4LogicalVolume(SM1bracket_box, Cu, "SM1bracket_Box_Log");

// Initial position of the first box
G4ThreeVector pos0(0, -SM1bracket_2_apothem_int + SM1bracket_box_y*0.5,   ACDarrayPos_z - ACDthickness*0.5 - SM1bracket_box_z*0.5 - 0.15 * mm    );

for (G4int i = 0; i < 3; i++) {
  // Calculate rotation angle: 0, 120, 240 degrees
  G4double localAngle = i * 120 * deg;

  // Create a rotation matrix
  G4RotationMatrix* rot = new G4RotationMatrix();
  rot->rotateZ(localAngle); // Rotate around Z axis

  // Rotate the position vector as well to maintain symmetry around the center
  G4ThreeVector movedPos = pos0;
  movedPos.rotateZ(-localAngle);

  // Placement
  new G4PVPlacement(rot,            // Rotation
            movedPos,       // Position
            SM1bracket_4_log, // Logical volume
            "SM1bracket_Phys4",       // Name
            DetAssembly_log,    // Mother volume
            false,          // No boolean operation
            i,              // Copy number
            false);          // Overlap check disabled fot mother volumes
}

InnerRegion->AddRootLogicalVolume(SM1bracket_4_log);

// --------------------------------------------------------
// ------- TES support wafer (gold coated below) ----------
// --------------------------------------------------------

// Matches Xifu_hex apothem
// --- 1. Create the outer circular plate ---
G4Tubs* outer_disk = new G4Tubs("Wafer", 
                                0.0,            // Inner radius
                                Wafer_R_ext,   // Outer radius
                                Wafer_thick/2, // Half-thickness
                                0.0*deg,        // Start angle
                                360.0*deg);     // Spanning angle

// --- 2. Create the hexagonal hole ---
G4double z_hole[2] = {-Wafer_thick, Wafer_thick}; // Slightly taller to ensure clean subtraction
G4double r_in_hole[2] = {0, 0};
G4double r_out_hole[2] = {Wafer_inner_apothem, Wafer_inner_apothem};

G4Polyhedra* hex_hole = new G4Polyhedra("Wafer_Hex_Hole", 0, 360*deg, 6, 2, 
                                        z_hole, r_in_hole, r_out_hole);

// --- 3. Subtract the hexagon from the disk ---
G4SubtractionSolid* Wafer_solid = new G4SubtractionSolid("TES_Surround_Wafer", 
                                                          outer_disk, 
                                                          hex_hole);

G4LogicalVolume* Wafer_log = new G4LogicalVolume(Wafer_solid, Si, "Wafer_Log");

// --- 4. Placement in World ---
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, Wafer_z_pos), 
                  Wafer_log, 
                  "Wafer_Phys", 
                  DetAssembly_log, 
                  false, 
                  0, 
                  true); // Overlap check enabled

InnerRegion->AddRootLogicalVolume(Wafer_log);

// wafer coating
// --- 1. Create the outer circular plate ---
G4Tubs* outer_disk2 = new G4Tubs("WaferCoating", 
                                0.0,            // Inner radius
                                Wafer_R_ext,   // Outer radius
                                WaferCoating_thick/2, // Half-thickness
                                0.0*deg,        // Start angle
                                360.0*deg);     // Spanning angle

// --- 3. Subtract the hexagon from the disk ---
G4SubtractionSolid* WaferCoating_solid = new G4SubtractionSolid("WaferCoating", 
                                                          outer_disk2, 
                                                          hex_hole);

G4LogicalVolume* WaferCoating_log = new G4LogicalVolume(WaferCoating_solid, Au, "WaferCoating_Log");

// --- 4. Placement in World ---
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, WaferCoating_z_pos), 
                  WaferCoating_log, 
                  "WaferCoating_Phys", 
                  DetAssembly_log, 
                  false, 
                  0, 
                  true); // Overlap check enabled

InnerRegion->AddRootLogicalVolume(WaferCoating_log);



// ----------------------------------------------------------------------------------
// ------------------------- Define  Irregular Solids --------------------------------
// ----------------------------------------------------------------------------------

// base material

 // Adjusted density ratio for the material to account for holes and gaps in the TopFlaps structure
G4Material* Al_adjusted  = new G4Material("Al_adjusted", Al6061->GetDensity() * TopFlapsDensityratio, 5);;
Al_adjusted->AddElement(elAl, 97.9*perCent);
Al_adjusted->AddElement(elMg, 1.0*perCent);
Al_adjusted->AddElement(elSi, 0.6*perCent);
Al_adjusted->AddElement(elCu, 0.28*perCent);
Al_adjusted->AddElement(elCr, 0.22*perCent);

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
zSections.push_back(G4ExtrudedSolid::ZSection(-TopFlapsThickness*0.5, G4TwoVector(0,0), 1.0));
zSections.push_back(G4ExtrudedSolid::ZSection( TopFlapsThickness*0.5, G4TwoVector(0,0), 1.0));

// --- 3. Create the Extruded Solid ---
G4ExtrudedSolid* TopFlaps_Solid = new G4ExtrudedSolid("TopFlaps_Solid",
                                                       polygonVertices,
                                                       zSections);

// --- 4. Create the Logical Volume  ---
G4LogicalVolume* TopFlaps_Log = new G4LogicalVolume(TopFlaps_Solid,
                                                     Al_adjusted, 
                                                     "TopFlaps_log");

// --- 5. Place the copies with specific rotations  --- // Position just above the TES support

G4double angles[] = {0*deg, 60*deg, 180*deg, 240*deg};

for (G4int i = 0; i < 4; i++) {    
    // Create a unique rotation matrix for each copy
    G4RotationMatrix* rot = new G4RotationMatrix();
  rot->rotateZ(angles[i]); // Rotate the solid on its axis
    
    // Create a unique physical volume name
    G4String physName = "TopFlaps_Phys";
    
    // Placement
    new G4PVPlacement(rot,                // Rotation
                      G4ThreeVector(0,0, TopFlapsPos_z), // Position remains at center
                      TopFlaps_Log,      // Logical volume
                      physName,           // Name
                      DetAssembly_log,        // Mother volume
                      false,              // No boolean operation
                      i,                  // Copy number
                      true);              // Geometric overlap check ENABLED
}

InnerRegion->AddRootLogicalVolume(TopFlaps_Log);

// ----------------------------------------------------------------------------------
// -------------------- Define Upper TopFlaps Solids (0.52 mm) ---------------------------
// ----------------------------------------------------------------------------------

// Offset relative to the bottom TopFlapss

std::vector<G4ExtrudedSolid::ZSection> topZSections;
topZSections.push_back(G4ExtrudedSolid::ZSection(-TopFlapsUpThickness*0.5, G4TwoVector(0,0), 1.0));
topZSections.push_back(G4ExtrudedSolid::ZSection( TopFlapsUpThickness*0.5, G4TwoVector(0,0), 1.0));

// --- 7. Create the Top Extruded Solid ---
G4ExtrudedSolid* TopFlapsUp_Solid = new G4ExtrudedSolid("TopFlapsUp_Solid",
                                                       polygonVertices, 
                                                       topZSections);

G4LogicalVolume* TopFlapsUp_Log = new G4LogicalVolume(TopFlapsUp_Solid,
                                                     Al_adjusted, 
                                                     "TopFlapsUp_log");

// --- 8. Place the Top copies rotated and shifted along Z ---

for (G4int i = 0; i < 4; i++) {    
    G4RotationMatrix* rotTop = new G4RotationMatrix();
  rotTop->rotateZ(angles[i]);
    
    G4String physNameTop = "TopFlapsUp_Phys";
    
    // Placement with Z offset
    new G4PVPlacement(rotTop,
                      G4ThreeVector(0, 0, TopFlapsUpPos_z), // Shifted along Z), 
                      TopFlapsUp_Log,
                      physNameTop,
                      DetAssembly_log,
                      false,
                      i,
                      true); // Geometric overlap check ENABLED
}
InnerRegion->AddRootLogicalVolume(TopFlapsUp_Log);

// ----------------------------------------------------------------------------------
// -------------------- Define Hexagonal solid with Density Adjustment -------------
// ----------------------------------------------------------------------------------

// --- 1. Material definition with density adjustment ---
G4double d_SiO2   = SiO2->GetDensity();   // ~2.20 g/cm3
G4double d_Kapton = Kapton->GetDensity(); // ~1.42 g/cm3
G4double d_FR4    = FR4->GetDensity();    // ~1.85 g/cm3

// Volumi reali 
G4double v_SiO2   = 1089.22491 * mm3;
G4double v_Kapton = 3794.92594 * mm3;
G4double v_FR4    = 13506.0759 * mm3;

// Masse reali
G4double m_SiO2   = d_SiO2   * v_SiO2;
G4double m_Kapton = d_Kapton * v_Kapton;
G4double m_FR4    = d_FR4    * v_FR4;
G4double total_mass = m_SiO2 + m_Kapton + m_FR4;

// DENSITÀ EFFICACE
G4double effective_density = total_mass / V_simp_SidePanels;

// Creazione del materiale misto
G4Material* MixedMaterial = new G4Material("ElectronicMix_Material", 
                                            effective_density, 
                                            3); // 3 componenti

MixedMaterial->AddMaterial(SiO2,   m_SiO2   / total_mass);
MixedMaterial->AddMaterial(Kapton, m_Kapton / total_mass);
MixedMaterial->AddMaterial(FR4,    m_FR4    / total_mass);

G4double zPlanes_SidePanels[2] = {-SidePanels_height/2, SidePanels_height/2}; // Z-planes positions relative to the center of the solid

// Define internal and external apothems 
G4double rInner_SidePanels[2] = {SidePanels_apo_in, SidePanels_apo_in};
G4double rOuter_SidePanels[2] = {SidePanels_apo_out, SidePanels_apo_out};

// --- 3. Solid and Logical Volume ---
G4Polyhedra* SidePanels_solid = new G4Polyhedra("SidePanels_Hex_Solid",
                                            0*deg, 360*deg, // Full rotation
                                            6,              // 6 sides (Hexagon)
                                            2,              // 2 Z-planes
                                            zPlanes_SidePanels,
                                            rInner_SidePanels,
                                            rOuter_SidePanels);

G4LogicalVolume* SidePanels_log = new G4LogicalVolume(SidePanels_solid, MixedMaterial, "SidePanels_Hex_Log");

// --- 4. Physical Placement ---
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, SidePanels_z_center    ), 
                  SidePanels_log, 
                  "SidePanels_Hex_Phys", 
                  DetAssembly_log, 
                  false, 
                  0, 
                  true); // Overlap check ENABLED



InnerRegion->AddRootLogicalVolume(SidePanels_log);


// ----------------------------------------------------------------------------------
// -------------------- Define and Place SQ-Mux SQUIDs ------------------------------
// ----------------------------------------------------------------------------------

// --- 2. Dimensioni dello SQUID MUX  ---
G4double squid_thick  = 300.0 * nm;             // Spessore medio concordato (300 nm)
G4double squid_area   = 45.8112 * mm2;          // Area sensibile totale per pannello
G4double squid_side   = std::sqrt(squid_area);  // Forma quadrata (~6.7684 mm)

G4double squid_half_dx = squid_thick / 2.0; 
G4double squid_half_dy = squid_side / 2.0;  
G4double squid_half_dz = squid_side / 2.0;  

// --- 3. Creazione del Solido e del Volume Logico dello SQUID ---
G4Box* squid_solid = new G4Box("Squid_Mux_Solid", squid_half_dx, squid_half_dy, squid_half_dz);
G4LogicalVolume* squid_log = new G4LogicalVolume(squid_solid, Nb, "Squid_Mux_Log");

// --- 4. Posizionamento Fisico su 4 delle 6 facce esterne ---
G4double R_face = SidePanels_apo_out + 0.1 * mm;       // Distanza dal centro alla superficie piana esterna più un margine di 0.1 mm per evitare contatti
G4double R_center = R_face + squid_half_dx; // Il centro dello SQUID viene spostato in fuori di metà del suo spessore per non intersecare il pannello

for (G4int i = 0; i < 4; ++i) {
    // Calcolo dell'angolo centrale della i-esima faccia
    G4double phi = 30.0 * deg + i * 60.0 * deg; 
    
    // Coordinate del centro dello SQUID
    G4double x_pos = R_center * std::cos(phi);
    G4double y_pos = R_center * std::sin(phi);
    G4double z_pos = SidePanels_z_center; 
    
    // Matrice di rotazione attorno a Z 
    G4RotationMatrix* rotSQUID = new G4RotationMatrix();
    rotSQUID->rotateZ(-phi);
    
    // Piazzamento del volume fisico 
    new G4PVPlacement(rotSQUID,
                      G4ThreeVector(x_pos, y_pos, z_pos),
                      squid_log,
                      "Squid_Mux_Phys_" + std::to_string(i), // Nome univoco progressivo
                      DetAssembly_log,
                      false,
                      i,                                     // Copy number (0-3)
                      true);                                 // Overlap check abilitato
}

// --- 5. Registrazione del volume logico nella regione ---
InnerRegion->AddRootLogicalVolume(squid_log);


// ----------------------------------------------------------------------------------
// -------------------- Define Hexagonal Shield 2 with Density Adjustment -----------
// ----------------------------------------------------------------------------------

// --- 1. Material definition with density adjustment ---
 // Adjusted density to keep mass constant

//density_SupStructSidePanels_adj
G4Material* Copper_SidePanels = new G4Material("SidePanels_Copper_Adj", 
                                                density_SupStructSidePanels_adj, 
                                                1); // 1 solo componente

Copper_SidePanels->AddMaterial(Cu, 100*perCent);

// --- 2. Geometry Parameters ---

G4double zPlanes_SupStructSidePanels[2] = {-SupStructSidePanels_height/2, SupStructSidePanels_height/2}; // Z-planes relative to the center

// Define internal and external apothems (Polyhedra uses apothem directly)
G4double rInner_SupStructSidePanels[2] = {SupStructSidePanels_apo_in, SupStructSidePanels_apo_in};
G4double rOuter_SupStructSidePanels[2] = {SupStructSidePanels_apo_out, SupStructSidePanels_apo_out};

// --- 3. Solid and Logical Volume ---
G4Polyhedra* SupStructSidePanels_solid = new G4Polyhedra("SupStructSidePanels_Hex_Solid",
                                          0*deg, 360*deg, // Full rotation
                                          6,              // 6 sides (Hexagon)
                                          2,              // 2 Z-planes
                                          zPlanes_SupStructSidePanels,
                                          rInner_SupStructSidePanels,
                                          rOuter_SupStructSidePanels);

G4LogicalVolume* SupStructSidePanels_log = new G4LogicalVolume(SupStructSidePanels_solid, Copper_SidePanels, "SupStructSidePanels_Hex_Log");

// --- 4. Physical Placement ---
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, SupStructSidePanels_z_center    ), 
                  SupStructSidePanels_log, 
                  "SupStructSidePanels_Hex_Phys", 
                  DetAssembly_log, 
                  false, 
                  0, 
                  true); // Overlap check ENABLED

IntermediateRegion->AddRootLogicalVolume(SupStructSidePanels_log);

// ----------------------------------------------------------------------------------
// -------------------- Define Ring with Density Adjustment -------------------------
// ----------------------------------------------------------------------------------

// --- 1. Material definition with density adjustment for the Ring ---

//density_ring_adj
G4Material* Copper_Ring = new G4Material("Ring_Copper_Adj", 
                                         density_SupStructRing_adj, 
                                         1); // 1 solo componente

Copper_Ring->AddMaterial(Cu, 100*perCent);

// --- 2. Geometry Parameters (G4Tubs) ---// --- 3. Solid and Logical Volume ---
// G4Tubs: name, inner radius, outer radius, half-z, start angle, spanning angle
G4Tubs* SupStructRing_solid = new G4Tubs("SupStructRing_Solid",
                               SupStructRing_R_in,
                               SupStructRing_R_out,
                               SupStructRing_height / 2.0,
                               0.0 * deg,
                               360.0 * deg);

G4LogicalVolume* SupStructRing_log = new G4LogicalVolume(SupStructRing_solid, Copper_Ring, "SupStructRing_Log");

// --- 4. Physical Placement ---
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, SupStructRing_z_center    ), 
                  SupStructRing_log, 
                  "SupStructRing_Phys", 
                  DetAssembly_log, 
                  false, 
                  0, 
                  true); // Overlap check ENABLED


IntermediateRegion->AddRootLogicalVolume(SupStructRing_log);

// ----------------------------------------------------------------------------------
// ---------------- Define External Ring with Density Adjustment (very simplified) --------------------
// ----------------------------------------------------------------------------------

// --- 1. Material definition with density adjustment for the External Ring ---
//density_SupStructExtRing_adj
G4Material* Copper_SupStructExtRing = new G4Material("ExternalRing_Cu_Adj", 
                                         density_SupStructExtRing_adj, 
                                         1); // 1 solo componente

Copper_SupStructExtRing->AddMaterial(Cu, 100*perCent);

// --- 2. Geometry Parameters ---

// --- 3. Solid and Logical Volume ---
// G4Tubs: name, inner radius, outer radius, half-z, start angle, spanning angle
G4Tubs* SupStructExtRing_solid = new G4Tubs("ExternalRing_Solid",
                                   SupStructExtRing_R_in,
                                   SupStructExtRing_R_out,
                                   SupStructExtRing_height / 2.0,
                                   0.0 * deg,
                                   360.0 * deg);

G4LogicalVolume* SupStructExtRing_log = new G4LogicalVolume(SupStructExtRing_solid, Copper_SupStructExtRing, "ExternalRing_Log");

// --- 4. Physical Placement ---
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, SupStructExtRing_z_center    ), 
                  SupStructExtRing_log, 
                  "ExternalRing_Phys", 
                  DetAssembly_log, 
                  false, 
                  0, 
                  true); // Overlap check ENABLED

// --- 5. Region Assignment ---
IntermediateRegion->AddRootLogicalVolume(SupStructExtRing_log);

// ----------------------------------------------------------------------------------
// -------------------- Define Support Ring ------------------------------------
// ----------------------------------------------------------------------------------

// --- 3. Solid and Logical Volume ---
G4Tubs* SupStructSupRing_solid = new G4Tubs("SupportRing_Solid",
                                   SupStructSupRing_R_in,
                                   SupStructSupRing_R_out,
                                   SupStructSupRing_height / 2.0,
                                   0.0 * deg,
                                   360.0 * deg);

G4LogicalVolume* SupStructSupRing_log = new G4LogicalVolume(SupStructSupRing_solid, Cu, "SupportRing_Log"); //volumi molto simili densità inalterata

// --- 4. Physical Placement ---
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, SupStructSupRing_z_center    ), 
                  SupStructSupRing_log, 
                  "SupStructSupRing_Phys", 
                  DetAssembly_log, 
                  false, 
                  0, 
                  true); // Overlap check ENABLED

// --- 5. Region Assignment ---
IntermediateRegion->AddRootLogicalVolume(SupStructSupRing_log);

// ----------------------------------------------------------------------------------
// ---------------- Define Hexagonal Plate with Density Adjustment ------------------
// ----------------------------------------------------------------------------------

// --- 1. Material definition with density adjustment ---
 //density_SupStructHexPlate_adj

G4Material* Copper_SupStructHexPlate = new G4Material("SupStructHexPlate_Cu_Adj", 
                                         density_SupStructHexPlate_adj, 
                                         1); // 1 solo componente

Copper_SupStructHexPlate->AddMaterial(Cu, 100*perCent);

G4double zPlanes_SupStructHexPlate[2] = {-SupStructHexPlate_height * 0.5, SupStructHexPlate_height * 0.5};
G4double rInner_SupStructHexPlate[2]  = {SupStructHexPlate_apo_in, SupStructHexPlate_apo_in};
G4double rOuter_SupStructHexPlate[2]  = {SupStructHexPlate_apo_out, SupStructHexPlate_apo_out};

// --- 3. Solid and Logical Volume ---
G4Polyhedra* SupStructHexPlate_solid = new G4Polyhedra("SupStructHexPlate_Solid",
                                              0*deg, 360*deg,
                                              6,              // 6 sides
                                              2,              // 2 Z-planes
                                              zPlanes_SupStructHexPlate,
                                              rInner_SupStructHexPlate,
                                              rOuter_SupStructHexPlate);

G4LogicalVolume* SupStructHexPlate_log = new G4LogicalVolume(SupStructHexPlate_solid, Copper_SupStructHexPlate, "SupStructHexPlate_Log");

// --- 4. Physical Placement ---
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, SupStructHexPlate_z_center    ), 
                  SupStructHexPlate_log, 
                  "SupStructHexPlate_Phys", 
                  DetAssembly_log, 
                  false, 
                  0, 
                  true); // Overlap check ENABLED

// --- 5. Region Assignment ---
IntermediateRegion->AddRootLogicalVolume(SupStructHexPlate_log);

// ----------------------------------------------------------------------------------
// -------------------- Define PEEKlowShield  --------------------------
// ----------------------------------------------------------------------------------

/*
G4Tubs* PEEK_mother_solid = new G4Tubs("PEEK_Mother_Solid", 
                                        0, PEEK_mother_Rout, 
                                        PEEK_total_height/2.0 + extra_height, // aggiungo l'altezza extra per contenere anche la magnetic coil, che è più alta del PEEK totale 
                                        0*deg, 360*deg);

G4LogicalVolume* PEEK_mother_log = new G4LogicalVolume(PEEK_mother_solid, 
                                                       G4_Galactic, 
                                                       "PEEK_Mother_Log");
*/



// 2. Definiamo i raggi nei vari punti di transizione
G4double R_max_base   = PEEK_mother_Rout; // Il raggio largo inferiore (~49 mm + 2*AuThick)
G4double R_max_collar = 25 * mm; // 

// Numero di piani di transizione (Z-planes)
const G4int numPlanes = 4;

G4double zPlanes[numPlanes] = {
    z_base_bottom,  // 0: Base inferiore
    z_base_top + 5 * mm,     // 1: Fine della base dritta / Sopra inizio cono
    z_cone_top + 1.3 * mm,     // 2: Fine del cono / Inizio collo stretto
    z_collar_top + 0.3 * mm  // 3: Fine del collo (inclusa estensione Coil)
};

G4double rInnerPEEKmother[numPlanes] = { 0.0, 0.0, 0.0, 0.0 }; // Madre piena all'interno

G4double rOuterPEEKmother[numPlanes] = {
    R_max_base,     // 0: Raggio base largo
    R_max_base,     // 1: Mantiene raggio largo fino a inizio restringimento
    R_max_collar + 5 * mm,   // 2: Il raggio si è stretto fino al valore del collo
    R_max_collar    // 3: Mantiene il raggio stretto fino in cima
};

// 3. Creazione del Solido Polycone
G4Polycone* PEEK_mother_solid = new G4Polycone("PEEK_Mother_Poly_Solid",
                                               0.0 * deg, 360.0 * deg, // Giro completo
                                               numPlanes,
                                               zPlanes,
                                               rInnerPEEKmother,
                                               rOuterPEEKmother);

G4LogicalVolume* PEEK_mother_log = new G4LogicalVolume(PEEK_mother_solid, 
                                                       G4_Galactic, // Vuoto materiale madre
                                                       "PEEK_Mother_Log");




// --- 2. base disk  --- ok
 G4Cons* hole_for_sub_base = new G4Cons("HoleForSub", 0, sub_R_bot, 0, sub_R_top, sub_H/2.0, 0, 360*deg);

// Base Plate
G4Tubs* PEEK_base_raw = new G4Tubs("PEEK_BaseRaw", 33.83*mm, 49.00*mm, PEEK_base_thick/2., 0, 360*deg);

G4SubtractionSolid* PEEK_base_sub = new G4SubtractionSolid("PEEK_Base_Sub", PEEK_base_raw, hole_for_sub_base, 0, G4ThreeVector(0,0,0));
G4LogicalVolume* PEEK_base_log = new G4LogicalVolume(PEEK_base_sub, PEEK, "PEEK_Base_Log");

// Conical Section -- ok
 
G4Cons* PEEK_cone_raw = new G4Cons("PEEK_ConeRaw", 0, 38.28*mm, 0, 17.68*mm, cone_H/2., 0, 360*deg);
G4Cons* hole_for_sub = new G4Cons("HoleForSub", 0, 33.61 * mm, 0, 13 * mm, (cone_H + eps) / 2.0, 0, 360*deg);
G4SubtractionSolid* PEEK_cone_sub = new G4SubtractionSolid("PEEK_Cone_Sub", PEEK_cone_raw, hole_for_sub, 0, G4ThreeVector(0,0, 0));
G4LogicalVolume* PEEK_cone_log = new G4LogicalVolume(PEEK_cone_sub, PEEK, "PEEK_Cone_Log");

// bevel -- ok
 G4Cons* PEEK_bevel = new G4Cons("PEEK_BevelRaw", 14.* mm, 17.68*mm, 14.* mm, 14.* mm, bevel_H/2., 0, 360*deg);
G4LogicalVolume* PEEK_bevel_log = new G4LogicalVolume(PEEK_bevel, PEEK, "PEEK_Bevel_Log");

// Top Collar -- ok

G4Tubs* collar_raw = new G4Tubs("CollarRaw", 13.00*mm, 14.00*mm, collar_H/2., 0, 360*deg);
G4LogicalVolume* PEEK_collar_log = new G4LogicalVolume(collar_raw, PEEK, "PEEK_Collar_Log");

// --- 3. Relative Placements inside Mother Volume ---
// The center of the mother volume is Z=0.

new G4PVPlacement(0, G4ThreeVector(0,0, rel_z_base),   PEEK_base_log,   "PEEK_Base_Phys",   PEEK_mother_log, false, 0, true);
new G4PVPlacement(0, G4ThreeVector(0,0, rel_z_cone),   PEEK_cone_log,   "PEEK_Cone_Phys",   PEEK_mother_log, false, 0, true);
new G4PVPlacement(0, G4ThreeVector(0,0, rel_z_bevel), PEEK_bevel_log, "PEEK_bevel_Phys", PEEK_mother_log, false, 0, true);
new G4PVPlacement(0, G4ThreeVector(0,0, rel_z_collar), PEEK_collar_log, "PEEK_Collar_Phys", PEEK_mother_log, false, 0, true);

// --- 4. Placement of the Mother Volume in World ---

 // modificato z per compensare l'altezza extra della magnetic coil
//new G4PVPlacement(0, G4ThreeVector(0,0, z_PEEK_Mother + extra_height/2.), PEEK_mother_log, "PEEK_Mother_Phys", Nb_Assembly_log, false, 0, false); // Overlap check disabled for mother volume, enabled for daughters 


new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, z_PEEK_Mother ), 
                  PEEK_mother_log, 
                  "PEEK_Mother_Phys", 
                  Nb_Assembly_log, 
                  false, 
                  0, 
                  false); // Overlap check disabilitato per la madre, abilitato per i figli

// --- 5. Region Assignment ---
InnerRegion->AddRootLogicalVolume(PEEK_base_log);
InnerRegion->AddRootLogicalVolume(PEEK_cone_log);
InnerRegion->AddRootLogicalVolume(PEEK_bevel_log);
InnerRegion->AddRootLogicalVolume(PEEK_collar_log);


// ------------------ Layer di oro -----------------

// --- A. Coating per la Base ---
G4Tubs* Au_base_raw = new G4Tubs("Gold_Base_Raw", 
                                  49.00*mm, 49.00*mm + AuThick, 
                                  PEEK_base_thick/2., 0, 360*deg); // Il raggio interno è quello esterno del PEEK base, e lo spessore è AuThick    

G4LogicalVolume* Au_base_log = new G4LogicalVolume(Au_base_raw, Au, "Au_Base_Log");

// --- B. Coating per il Cono ---
G4Cons* Au_cone_raw = new G4Cons("Au_Cone_Raw", 
                                  38.28*mm, 38.28*mm + AuThick, 
                                  17.68*mm, 17.68*mm + AuThick, 
                                  cone_H/2., 0, 360*deg); //
                                  
G4LogicalVolume* Au_cone_log = new G4LogicalVolume(Au_cone_raw, Au, "Au_Cone_Log");

// --- C. Coating per il Bevel ---
G4Cons* Au_bevel_raw = new G4Cons("Au_Bevel_Raw", 
                                   17.68*mm, 17.68*mm + AuThick, 
                                   14.*mm, 14.*mm + AuThick, 
                                   bevel_H /2., 0, 360*deg);//

G4SubtractionSolid* Au_bevel_solid = new G4SubtractionSolid("Au_Bevel_Solid", Au_bevel_raw, PEEK_bevel, 0, G4ThreeVector(0,0,0));
G4LogicalVolume* Au_bevel_log = new G4LogicalVolume(Au_bevel_solid, Au, "Au_Bevel_Log");

// --- D. Coating per il Collar ---
G4Tubs* Au_collar_raw = new G4Tubs("Au_Collar_Raw", 
                                    14.00*mm, 14.00*mm + AuThick, 
                                    (collar_H - bevel_H)/2., 0, 360*deg);
                                    
G4SubtractionSolid* Au_collar_solid = new G4SubtractionSolid("Au_Collar_Solid", Au_collar_raw, collar_raw, 0, G4ThreeVector(0,0,0));
G4LogicalVolume* Au_collar_log = new G4LogicalVolume(Au_collar_solid, Au, "Au_Collar_Log");

/*
// Commentato l'ore perchè non è più nei requirement
new G4PVPlacement(0, G4ThreeVector(0,0, rel_z_base),   Au_base_log,   "Au_Base_Phys",   PEEK_mother_log, false, 0, true);
new G4PVPlacement(0, G4ThreeVector(0,0, rel_z_cone),   Au_cone_log,   "Au_Cone_Phys",   PEEK_mother_log, false, 0, true);
new G4PVPlacement(0, G4ThreeVector(0,0, rel_z_bevel),  Au_bevel_log,  "Au_Bevel_Phys",  PEEK_mother_log, false, 0, true);
new G4PVPlacement(0, G4ThreeVector(0,0, rel_z_collar + bevel_H/2.), Au_collar_log, "Au_Collar_Phys", PEEK_mother_log, false, 0, true);
*/


InnerRegion->AddRootLogicalVolume(Au_base_log);
InnerRegion->AddRootLogicalVolume(Au_cone_log);
InnerRegion->AddRootLogicalVolume(Au_bevel_log);
InnerRegion->AddRootLogicalVolume(Au_collar_log);



// ----------------------------------------------------------------------------------
// -------------------- Define and Place Simplified Coil Support --------------------
// ----------------------------------------------------------------------------------

// --- 2. Geometric Parameters ---
// Central Hub Ring
G4double ring_Rmin_s   = 19.00 * mm;
G4double ring_Rmin   = 20.80 * mm;
G4double ring_Rmax   = 23.00 * mm;
G4double ring_height = 4.81 * mm - 0.7 * mm; 
G4double lower_ring_height = 0.72 * mm;

// 6 Arms (Spokes)
G4double arm_width   = 6.00 * mm;
G4double arm_length  = 25.85 * mm; 
G4double arm_thick   = 2.00 * mm;   

// --- 3. Construct Components ---
// Base Ring Solid
G4Tubs* ring_solid = new G4Tubs("CoilSupport_Ring_Solid", 
                                ring_Rmin, ring_Rmax, 
                                ring_height / 2.0, 
                                0.0 * deg, 360.0 * deg);

G4Tubs* lower_ring_solid = new G4Tubs("CoilSupport_LowerRing_Solid", 
                                      ring_Rmin_s, ring_Rmin, 
                                      lower_ring_height / 2.0, 
                                      0.0 * deg, 360.0 * deg);


G4double lower_ring_z_trans = -(ring_height / 2.0) + (lower_ring_height / 2.0);
G4VSolid* combined_ring_solid = new G4UnionSolid("CoilSupport_CombinedRing_Solid",
                                                 ring_solid,
                                                 lower_ring_solid,
                                                 0, // Nessuna rotazione
                                                 G4ThreeVector(0, 0, lower_ring_z_trans));


// Single Arm Solid (oriented along local X-axis)
G4Box* arm_box = new G4Box("CoilSupport_Arm_Box", 
                            arm_length / 2.0, 
                            arm_width / 2.0, 
                            arm_thick / 2.0);

// --- 4. Boolean Union Loop to create the 6-legged Star ---
G4VSolid* coilSupport_solid = combined_ring_solid;

G4double arm_tilt_angle = 7.5 * deg; // Angolo di inclinazione dei bracci rispetto al piano orizzontale


// Calcolo trigonometrico esatto per fare in modo che lo spigolo interno-superiore 
// del braccio inclinato tocchi esattamente lo spigolo esterno-superiore dell'anello.
G4double cos_tilt = std::cos(arm_tilt_angle);
G4double sin_tilt = std::sin(arm_tilt_angle);

G4double arm_X_trans = ring_Rmax + (arm_length / 2.0) * cos_tilt + (arm_thick / 2.0) * sin_tilt - 1 * mm; //lo faccio rientrare di più per fonderlo
G4double arm_Z_trans = (-ring_height / 2.0) - (arm_length / 2.0) * sin_tilt + (arm_thick / 2.0) * cos_tilt;

for (G4int i = 0; i < 6; ++i) {
    G4double azimuth_angle = i * 60.0 * deg; // Spaziatura a 60° attorno all'anello
    
    // 1. Definiamo la posizione del centro del braccio nel piano X-Z locale (prima della rotazione attorno a Z)
    G4ThreeVector local_translation(arm_X_trans, 0.0, arm_Z_trans);
    
    // 2. Concateniamo le trasformazioni (L'ordine di moltiplicazione in Geant4 va da destra a sinistra):
    //    A) Ruota attorno a Y di 'arm_tilt_angle' (inclina il braccio in basso)
    //    B) Trasla il braccio nella sua posizione radiale/verticale corretta
    //    C) Ruota tutto attorno a Z dell'angolo azimutale della zampa
    G4Transform3D transform = G4RotateZ3D(azimuth_angle) * G4Translate3D(local_translation) * G4RotateY3D(arm_tilt_angle);
    
    // Unione progressiva del solido utilizzando la trasformazione combinata
    coilSupport_solid = new G4UnionSolid("CoilSupport_Solid", 
                                         coilSupport_solid, 
                                         arm_box, 
                                         transform);
}

// --- 5. Logical Volume ---
G4LogicalVolume* coilSupport_log = new G4LogicalVolume(coilSupport_solid, 
                                                       Cu, 
                                                       "CoilSupport_Log");

// --- 6. Physical Placement ---
lower_ring_z_trans = -(ring_height / 2.0) + (lower_ring_height / 2.0);
G4double coilSupport_Z_pos = rel_z_collar + 0.7 * mm; 

new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, coilSupport_Z_pos), 
                  coilSupport_log, 
                  "CoilSupport_Phys", 
                  PEEK_mother_log, 
                  false, 
                  0, 
                  true); // Overlap check ENABLED
// --- 7. Aggiunta alla regione di tracciamento o tracking root ---
InnerRegion->AddRootLogicalVolume(coilSupport_log);


// ----------------------------------------------------------------------------------
// -------------------- Define and Place Magnetic Coil (NiTi) -----------------------
// ----------------------------------------------------------------------------------

// --- 1. Definizione del Materiale NiTi (Nitinol) ---
G4Material* NiTiMaterial = nist->FindOrBuildMaterial("Nitinol");

if (!NiTiMaterial) {
    // Se non è presente nel tuo database personalizzato, lo creiamo dagli elementi NIST
    G4double d_NiTi = 6.45 * g/cm3; // Densità tipica del Nitinol
    
    NiTiMaterial = new G4Material("Nitinol_Material", d_NiTi, 2);
    NiTiMaterial->AddElement(elNi, 0.55); // ~55% Nichel in peso
    NiTiMaterial->AddElement(elTi, 0.45); // ~45% Titanio in peso
}

// --- 2. Parametri Geometrici della Coil (Dati da CAD) ---
G4double coil_Rmin   = ring_Rmin_s; // 19.00 * mm
G4double coil_Rmax   = ring_Rmin;   // 20.80 * mm
G4double coil_height = 3.32 * mm;   // Quota verticale dal disegno

// --- 3. Creazione del Solido e del Volume Logico ---
G4Tubs* coil_solid = new G4Tubs("MagneticCoil_Solid", 
                                coil_Rmin, coil_Rmax, 
                                coil_height / 2.0, 
                                0.0 * deg, 360.0 * deg);

G4double coil_au_thick = 5.0 * um;

G4Tubs* coil_au_solid = new G4Tubs("MagneticCoil_Au_Solid",
                                   coil_Rmin,
                                   coil_Rmax,
                                   coil_height / 2.0,
                                   0.0 * deg, 360.0 * deg);
G4LogicalVolume* coil_au_log = new G4LogicalVolume(coil_au_solid,
                                                   Au,
                                                   "MagneticCoil_Au_Log");

G4Tubs* coil_solid_inner = new G4Tubs("MagneticCoil_NiTi_Solid",
                                      coil_Rmin + coil_au_thick,
                                      coil_Rmax - coil_au_thick,
                                      (coil_height - 2.0 * coil_au_thick) / 2.0,
                                      0.0 * deg, 360.0 * deg);
G4LogicalVolume* coil_log = new G4LogicalVolume(coil_solid_inner,
                                                NiTiMaterial,
                                                "MagneticCoil_Log");
new G4PVPlacement(0, G4ThreeVector(0, 0, 0),
                  coil_log, "MagneticCoil_NiTi_Phys",
                  coil_au_log, false, 0, true);

// --- 4. Calcolo della Posizione Z e Posizionamento Fisico ---
G4double coil_local_z = -(ring_height / 2.0) + lower_ring_height + (coil_height / 2.0);
G4double coil_Z_pos = coilSupport_Z_pos + coil_local_z;

new G4PVPlacement(0,
                  G4ThreeVector(0, 0, coil_Z_pos),
                  coil_au_log,
                  "MagneticCoil_Phys",
                  PEEK_mother_log,
                  false,
                  0,
                  true);

// --- 5. Aggiunta alla regione di tracciamento o tracking root ---
InnerRegion->AddRootLogicalVolume(coil_au_log);



// ----------------------------------------------------------------------------------
// ------------------ PEEK CONNECTION SOLID (SPLIT APPROACH) ------------------------
// ----------------------------------------------------------------------------------

// 1. Calcolo delle altezze e delle quote nel frame di Nb_Assembly_log
G4double z_collar_top_abs   = z_PEEK_Mother + PEEK_base_thick + cone_H + collar_H; // Top del PEEK_collar
G4double z_triple_bot_abs   = triple_z_center - triple_H / 2.0;                    // Bottom del PEEK_triple_layer
G4double transition_total_H = z_triple_bot_abs - z_collar_top_abs;                // Altezza totale del vuoto (7.4 mm)

// Definizione delle altezze dei due sub-segmenti
G4double h1_inside_mother   = extra_height + 0.3 * mm;                             // Spazio dentro PEEK_mother (1.3 mm)
G4double h2_inside_nb       = transition_total_H - h1_inside_mother;               // Spazio residuo dentro Nb_Assembly (6.1 mm)

// 2. Definizione dei raggi di accoppiamento (estratti dal tuo codice e CAD)
G4double rMin_start = 13.00 * mm; // Raggio interno del PEEK_collar
G4double rMax_start = 14.00 * mm; // Raggio esterno del PEEK_collar

G4double rMin_end   = nb_Rin_bot - au_thickness - peek_thickness; // Raggio interno PEEK_triple_layer (~13.79 mm)
G4double rMax_end   = nb_Rin_bot - au_thickness;                  // Raggio esterno PEEK_triple_layer (~14.04 mm)

// Interpolazione lineare per trovare i raggi al confine tra i due volumi madre
G4double fraction_mid = h1_inside_mother / transition_total_H;
G4double rMin_mid     = rMin_start + fraction_mid * (rMin_end - rMin_start);
G4double rMax_mid     = rMax_start + fraction_mid * (rMax_end - rMax_start);


// ----------------------------------------------------------------------------------
// PARTE 1: Posizionata dentro PEEK_mother_log
// ----------------------------------------------------------------------------------
G4Cons* connector_part1_solid = new G4Cons("PEEK_connector_part1_Solid",
                                            rMin_start, rMax_start, // Base inferiore (colletto)
                                            rMin_mid, rMax_mid,     // Base superiore (confine madre)
                                            h1_inside_mother / 2.0,
                                            0.0 * deg, 360.0 * deg);

G4LogicalVolume* connector_part1_log = new G4LogicalVolume(connector_part1_solid, PEEK, "PEEK_connector_part1_log");
InnerRegion->AddRootLogicalVolume(connector_part1_log);

// Posizionamento locale (Z=0 è la base inferiore del Polycone PEEK_mother)
G4double part1_local_z = (PEEK_base_thick + cone_H + collar_H) + (h1_inside_mother / 2.0);

new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, part1_local_z),
                  connector_part1_log, 
                  "PEEK_connector_part1_Phys",
                  PEEK_mother_log, 
                  false, 0, true);

InnerRegion->AddRootLogicalVolume(connector_part1_log);

// ----------------------------------------------------------------------------------
// PARTE 2: Posizionata direttamente dentro Nb_Assembly_log
// ----------------------------------------------------------------------------------
G4Cons* connector_part2_solid = new G4Cons("PEEK_connector_part2_Solid",
                                            rMin_mid, rMax_mid,     // Base inferiore (confine madre)
                                            rMin_end, rMax_end,     // Base superiore (triple layer)
                                            h2_inside_nb / 2.0,
                                            0.0 * deg, 360.0 * deg);

G4LogicalVolume* connector_part2_log = new G4LogicalVolume(connector_part2_solid, PEEK, "PEEK_connector_part2_Log");
InnerRegion->AddRootLogicalVolume(connector_part2_log);

// Posizionamento globale dentro Nb_Assembly_log
G4double part2_nb_z = z_PEEK_Mother + (PEEK_base_thick + cone_H + collar_H) + h1_inside_mother + (h2_inside_nb / 2.0);

new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, part2_nb_z),
                  connector_part2_log, 
                  "PEEK_connector_part2_Phys",
                  Nb_Assembly_log, 
                  false, 0, true);

InnerRegion->AddRootLogicalVolume(connector_part2_log);











// ----------------------------------------------------------------------------------
// -------------------- Niobium Screen Assembly (Mother Volume) --------------------
// ----------------------------------------------------------------------------------

// --- 2. Piece 1: Niobium Tube ---
// Positioned at the bottom of the mother volume

G4Tubs* NbShieldPiece1_solid = new G4Tubs("Nb_Screen_1_Solid",
                                   NbShieldPiece1_R_in, NbShieldPiece1_R_out,
                                   NbShieldPiece1_height / 2.0,
                                   0.0 * deg, 360.0 * deg);

G4LogicalVolume* NbShieldPiece1_log = new G4LogicalVolume(NbShieldPiece1_solid, Nb, "Nb_Screen_1_Log");

new G4PVPlacement(0, G4ThreeVector(0, 0, NbShieldPiece1_rel_z), 
                  NbShieldPiece1_log, "Nb_Screen_1_Phys", 
                  Nb_Assembly_log, false, 0, false); // Overlap check disabled for mother volume, enabled for daughters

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

G4Polycone* NbShieldPiece2_solid = new G4Polycone("FlaredRing_Solid",
                                         0.0*deg, 360.0*deg,
                                         numZPlanesFlare, zPlanesFlare,
                                         rInnerFlare, rOuterFlare);

G4LogicalVolume* NbShieldPiece2_log = new G4LogicalVolume(NbShieldPiece2_solid, Nb, "NbShieldPiece2_Log");

new G4PVPlacement(0, G4ThreeVector(0, 0, flare_rel_z), 
                  NbShieldPiece2_log, "NbShieldPiece2_Phys", 
                  Nb_Assembly_log, false, 0, false); // Overlap check disabled for mother volume, enabled for daughters

// --- 4. Assembly Placement in World ---
new G4PVPlacement(0, G4ThreeVector(0, 0, Nb_Assembly_z_world), 
                  Nb_Assembly_log, "Nb_Assembly_Phys", 
                  extMother_log, false, 0, false); // Overlap check disabled for mother volume, enabled for daughters

// --- 5. Region Assignment ---
InnerRegion->AddRootLogicalVolume(NbShieldPiece1_log);
InnerRegion->AddRootLogicalVolume(NbShieldPiece2_log);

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

G4Polycone* NbShieldPiece3_solid = new G4Polycone("NbShieldPiece3_Solid", 
                                         0*deg, 360*deg, 
                                         nZ_funnel, 
                                         zFunnel, 
                                         rInFunnel, 
                                         rOutFunnel);

G4LogicalVolume* NbShieldPiece3_log = new G4LogicalVolume(NbShieldPiece3_solid, Nb, "NbShieldPiece3_Log");

// Placement: Sits on top of the flared ring 
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, funnel_z_center), 
                  NbShieldPiece3_log, 
                  "NbShieldPiece3_Phys", 
                  Nb_Assembly_log, 
                  false, 
                  0, 
                  true);

// Region Assignment
InnerRegion->AddRootLogicalVolume(NbShieldPiece3_log);

// ----------------------------------------------------------------------------------
// -------------------- Define Outer Flanged Ring (Polycone) ------------------------
// ----------------------------------------------------------------------------------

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

G4Polycone* NbShieldPiece4_solid = new G4Polycone("NbShieldPiece4_Solid", 
                                         0*deg, 360*deg, 
                                         nZ_joint, 
                                         zJoint, 
                                         rInJoint, 
                                         rOutJoint);

G4LogicalVolume* NbShieldPiece4_log = new G4LogicalVolume(NbShieldPiece4_solid, Nb, "NbShieldPiece4_Log");

// Posizionamento sopra lo scudo a imbuto



new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, joint_z_center), 
                  NbShieldPiece4_log, 
                  "NbShieldPiece4_Phys", 
                  Nb_Assembly_log, 
                  false, 
                  0, 
                  true);

InnerRegion->AddRootLogicalVolume(NbShieldPiece4_log);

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

G4Polycone* NbShieldPiece5_solid = new G4Polycone("NbShieldPiece5_Solid", 
                                              0*deg, 360*deg, 
                                              nZ_upperJoint, 
                                              zUpperJoint, 
                                              rInUpperJoint, 
                                              rOutUpperJoint);

G4LogicalVolume* NbShieldPiece5_log = new G4LogicalVolume(NbShieldPiece5_solid, Nb, "NbShieldPiece5_Log");

// Posizionamento 
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, upperJoint_z_center), 
                  NbShieldPiece5_log, 
                  "NbShieldPiece5_Phys", 
                  Nb_Assembly_log, 
                  false, 
                  0, 
                  true);

InnerRegion->AddRootLogicalVolume(NbShieldPiece5_log);

// ----------------------------------------------------------------------------------
// -------------------- Define Niobium Tube Segment (G4Tubs) ------------------------
// ----------------------------------------------------------------------------------

// Parametri 

// Creazione del solido cilindrico
G4Tubs* NbShieldPiece6_solid = new G4Tubs("NbShieldPiece6_Solid",
                                     nbTube_seg_Rin,
                                     nbTube_seg_Rout,
                                     nbTube_seg_height / 2.0,
                                     0.0 * deg, 360.0 * deg);

G4LogicalVolume* NbShieldPiece6_log = new G4LogicalVolume(NbShieldPiece6_solid, Nb, "NbShieldPiece6_Log");

// Posizionamento sopra l'anello svasato precedente (UpperJointRing)
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, nbTube_seg_z_center), 
                  NbShieldPiece6_log, 
                  "NbShieldPiece6_Phys", 
                  Nb_Assembly_log, 
                  false, 
                  0, 
                  true);

// Assegnazione alla regione interna
InnerRegion->AddRootLogicalVolume(NbShieldPiece6_log);

// --- Segment 2 ---

 

G4Tubs* NbShieldPiece7_solid = new G4Tubs("NbShieldPiece7_Solid",
                                       nbTube_seg2_Rin, nbTube_seg2_Rout,
                                       nbTube_seg2_height / 2.0,
                                       0.0 * deg, 360.0 * deg);

G4LogicalVolume* NbShieldPiece7_log = new G4LogicalVolume(NbShieldPiece7_solid, Nb, "NbShieldPiece7_Log");

// Posizionamento sopra il segmento precedente (nbTube_seg)
new G4PVPlacement(0, G4ThreeVector(0, 0, nbTube_seg2_z_center), 
                  NbShieldPiece7_log, "NbShieldPiece7_Phys", 
                  Nb_Assembly_log, false, 0, true);

// --- Segment 3 ---
 

G4Tubs* NbShieldPiece8_solid = new G4Tubs("NbShieldPiece8_Solid",
                                       nbTube_seg3_Rin, nbTube_seg3_Rout,
                                       nbTube_seg3_height / 2.0,
                                       0.0 * deg, 360.0 * deg);

G4LogicalVolume* NbShieldPiece8_log = new G4LogicalVolume(NbShieldPiece8_solid, Nb, "NbShieldPiece8_Log");

// Posizionamento sopra il segmento appena creato (nbTube_seg2)
new G4PVPlacement(0, G4ThreeVector(0, 0, nbTube_seg3_z_center), 
                  NbShieldPiece8_log, "NbShieldPiece8_Phys", 
                  Nb_Assembly_log, false, 0, true);

// Assegnazione alla regione interna
InnerRegion->AddRootLogicalVolume(NbShieldPiece7_log);
InnerRegion->AddRootLogicalVolume(NbShieldPiece8_log);// segment 4


G4Tubs* NbShieldPiece9_solid = new G4Tubs("NbShieldPiece9_Solid",
                                       nbTube_seg4_Rin, nbTube_seg4_Rout,
                                       nbTube_seg4_height / 2.0,
                                       0.0 * deg, 360.0 * deg);

G4LogicalVolume* NbShieldPiece9_log = new G4LogicalVolume(NbShieldPiece9_solid, Nb, "NbShieldPiece9_Log");

// Posizionamento sopra il segmento nbTube_seg3

new G4PVPlacement(0, G4ThreeVector(0, 0, nbTube_seg4_z_center), 
                  NbShieldPiece9_log, "NbShieldPiece9_Phys", 
                  Nb_Assembly_log, false, 0, true);// --- 2. Second Flared Ring ---

const G4int nZ_flare2 = 2;
G4double zFlare2[nZ_flare2] = {-flare2_height/2.0, flare2_height/2.0};
G4double rInFlare2[nZ_flare2] = {flare2_Rin_bot, flare2_Rin_top};
G4double rOutFlare2[nZ_flare2] = {flare2_Rout_bot, flare2_Rout_top};

G4Polycone* NbShieldPiece10_solid = new G4Polycone("NbShieldPiece10_Solid", 
                                          0*deg, 360*deg, 
                                          nZ_flare2, zFlare2, 
                                          rInFlare2, rOutFlare2);

G4LogicalVolume* NbShieldPiece10_log = new G4LogicalVolume(NbShieldPiece10_solid, Nb, "NbShieldPiece10_Log");

// Posizionamento sopra il tubo appena creato (nbTube_seg4)
new G4PVPlacement(0, G4ThreeVector(0, 0, flare2_z_center), 
                  NbShieldPiece10_log, "NbShieldPiece10_Phys", 
                  Nb_Assembly_log, false, 0, true);

// Assegnazione Region
InnerRegion->AddRootLogicalVolume(NbShieldPiece9_log);
InnerRegion->AddRootLogicalVolume(NbShieldPiece10_log);

// segment 5

const G4int nZ_flare3 = 2;
G4double zFlare3[nZ_flare3]    = {-flare3_height/2.0, flare3_height/2.0};
G4double rInFlare3[nZ_flare3]  = {flare3_Rin_bot, flare3_Rin_top};
G4double rOutFlare3[nZ_flare3] = {flare3_Rout_bot, flare3_Rout_top};

G4Polycone* NbShieldPiece11_solid = new G4Polycone("NbShieldPiece11_Solid", 
                                          0*deg, 360*deg, 
                                          nZ_flare3, zFlare3, 
                                          rInFlare3, rOutFlare3);

G4LogicalVolume* NbShieldPiece11_log = new G4LogicalVolume(NbShieldPiece11_solid, Nb, "NbShieldPiece11_Log");

// Posizionamento sopra flare2

new G4PVPlacement(0, G4ThreeVector(0, 0, flare3_z_center), 
                  NbShieldPiece11_log, "NbShieldPiece11_Phys", 
                  Nb_Assembly_log, false, 0, true);
                  
                  
// --- 2. Beveled Closing Disk  ---
 
const G4int nZ_cap = 2;
G4double zCap[nZ_cap]    = {-cap_height/2.0, cap_height/2.0};
G4double rInCap[nZ_cap]  = {cap_Rin, cap_Rin};
G4double rOutCap[nZ_cap] = {cap_Rout_bot, cap_Rout_top};

G4Polycone* NbShieldPiece12_solid = new G4Polycone("NbShieldPiece12_Solid", 
                                       0*deg, 360*deg, 
                                       nZ_cap, zCap, 
                                       rInCap, rOutCap);

G4LogicalVolume* NbShieldPiece12_log = new G4LogicalVolume(NbShieldPiece12_solid, Nb, "NbShieldPiece12_Log");

// Posizionamento sopra flare3

new G4PVPlacement(0, G4ThreeVector(0, 0, cap_z_center), 
                  NbShieldPiece12_log, "NbShieldPiece12_Phys", 
                  Nb_Assembly_log, false, 0, true);

// Registrazione nelle Region
InnerRegion->AddRootLogicalVolume(NbShieldPiece11_log);
InnerRegion->AddRootLogicalVolume(NbShieldPiece12_log);

// ----------------------------------------------------------------------------------
// -------------------- Niobium / Gold / PEEK Triple Segment -----------------------
// ----------------------------------------------------------------------------------

// segment 6: Triple Layer (Niobium + Gold + PEEK)
G4double zPlanes_triple[2] = {-triple_H/2.0, triple_H/2.0};

// --- 1. Niobium Shell (Esterno) ---
G4double rIn_Nb[2] = {nb_Rin_bot, nb_Rin_top};
G4double rOut_Nb[2] = {nb_Rout_bot, nb_Rout_top};
G4Polycone* Nb_triple_layer_solid = new G4Polycone("Nb_Triple_Solid", 0*deg, 360*deg, 2, zPlanes_triple, rIn_Nb, rOut_Nb);
G4LogicalVolume* Nb_triple_layer_log = new G4LogicalVolume(Nb_triple_layer_solid, Nb, "Nb_Triple_layer_Log");

// --- 2. Gold Layer (Intermedio) ---
G4double rIn_Au[2] = {nb_Rin_bot - au_thickness, nb_Rin_top - au_thickness};
G4double rOut_Au[2] = {nb_Rin_bot, nb_Rin_top};
G4Polycone* Au_triple_layer_solid = new G4Polycone("Au_Triple_Solid", 0*deg, 360*deg, 2, zPlanes_triple, rIn_Au, rOut_Au);
G4LogicalVolume* Au_triple_layer_log = new G4LogicalVolume(Au_triple_layer_solid, Au, "Au_Triple_layer_Log");

// --- 3. PEEK Layer (Interno) ---
G4double rIn_peek[2] = {nb_Rin_bot - au_thickness - peek_thickness, nb_Rin_top - au_thickness - peek_thickness};
G4double rOut_peek[2] = {nb_Rin_bot - au_thickness, nb_Rin_top - au_thickness};
G4Polycone* PEEK_triple_layer_solid = new G4Polycone("PEEK_Triple_layer_Solid", 0*deg, 360*deg, 2, zPlanes_triple, rIn_peek, rOut_peek);
G4LogicalVolume* PEEK_triple_layer_log = new G4LogicalVolume(PEEK_triple_layer_solid, PEEK, "PEEK_Triple_layer_Log");

// --- Posizionamento ---
// Sopra il disco di chiusura 

new G4PVPlacement(0, G4ThreeVector(0, 0, triple_z_center), Nb_triple_layer_log, "Nb_Triple_layer_Phys", Nb_Assembly_log, false, 0, true);
// commmentato perchè non fa più parte dei requirements
//new G4PVPlacement(0, G4ThreeVector(0, 0, triple_z_center), Au_triple_layer_log, "Au_Triple_layer_Phys", Nb_Assembly_log, false, 0, true);
new G4PVPlacement(0, G4ThreeVector(0, 0, triple_z_center), PEEK_triple_layer_log, "PEEK_Triple_layer_Phys", Nb_Assembly_log, false, 0, true);

// Region Assignment
InnerRegion->AddRootLogicalVolume(Nb_triple_layer_log);
InnerRegion->AddRootLogicalVolume(Au_triple_layer_log);
InnerRegion->AddRootLogicalVolume(PEEK_triple_layer_log);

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
G4LogicalVolume* NbFin_log = new G4LogicalVolume(fin_solid, Nb, "Nb_Fin_Log");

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
            NbFin_log, 
            "Nb_Fin_Phys", 
            Nb_Assembly_log, 
            false, 
            i, 
            true);
}
// Assegnazione alla regione
InnerRegion->AddRootLogicalVolume(NbFin_log);


// ----------------------------------------------------------------------------------
// -------------------- Cryoperm Shield Segment 1 (G4Tubs) --------------------------
// ----------------------------------------------------------------------------------

// 2. Definizione del Solido Esterno (Oro - Madre)
G4Tubs* CMM_Shield1_solid = new G4Tubs("CMM_Shield1_Solid",
                                      cryoTube1_Rin, 
                                      cryoTube1_Rout,
                                      cryoTube1_H / 2.0, 
                                      0.0 * deg, 
                                      360.0 * deg);

G4LogicalVolume* CMM_Shield1_log = new G4LogicalVolume(CMM_Shield1_solid, 
                                                      Au, 
                                                      "CMM_Shield1_Log");

// Solido Interno (Al6061 - Figlio)
G4Tubs* CMM_Shield1_Al_solid = new G4Tubs("CMM_Shield1_Al_Solid",
                                         cryoTube1_Rin + t_Au, 
                                         cryoTube1_Rout - t_Au,
                                         (cryoTube1_H - 2.0 * t_Au) / 2.0, 
                                         0.0 * deg, 
                                         360.0 * deg);

G4LogicalVolume* CMM_Shield1_Al_log = new G4LogicalVolume(CMM_Shield1_Al_solid, Al6061, "CMM_Shield1_Al_Log");
new G4PVPlacement(0, G4ThreeVector(0,0,0), CMM_Shield1_Al_log, "CMM_Shield1_Al_Phys", CMM_Shield1_log, false, 0, true);

// 4. Posizionamento 
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, cryoTube1_z_rel), 
                  CMM_Shield1_log, 
                  "CMM_Shield1_Phys", 
                  extMother_log, 
                  false, 
                  0, 
                  true);

// 5. Assegnazione alla Regione Esterna 
IntermediateRegion->AddRootLogicalVolume(CMM_Shield1_log);


// ----------------------------------------------------------------------------------
// -------------------- Cryoperm Shield: Flange 1 (G4Tubs) --------------------------
// ----------------------------------------------------------------------------------

// 2. Definizione del Solido Esterno (Oro - Madre)
G4Tubs* CMM_Shield2_solid = new G4Tubs("CMM_Shield2_Solid",
                                       cryoFlange1_Rin, 
                                       cryoFlange1_Rout,
                                       cryoFlange1_H / 2.0,
                                       0.0 * deg, 
                                       360.0 * deg);

G4LogicalVolume* CMM_Shield2_log = new G4LogicalVolume(CMM_Shield2_solid, 
                                                       Au, 
                                                       "CMM_Shield2_Log");

// Solido Interno (Al6061 - Figlio)
G4Tubs* CMM_Shield2_Al_solid = new G4Tubs("CMM_Shield2_Al_Solid",
                                          cryoFlange1_Rin + t_Au, 
                                          cryoFlange1_Rout - t_Au,
                                          (cryoFlange1_H - 2.0 * t_Au) / 2.0,
                                          0.0 * deg, 
                                          360.0 * deg);

G4LogicalVolume* CMM_Shield2_Al_log = new G4LogicalVolume(CMM_Shield2_Al_solid, Al6061, "CMM_Shield2_Al_Log");
new G4PVPlacement(0, G4ThreeVector(0,0,0), CMM_Shield2_Al_log, "CMM_Shield2_Al_Phys", CMM_Shield2_log, false, 0, true);

// 4. Posizionamento 
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, cryoFlange1_z_rel), 
                  CMM_Shield2_log, 
                  "CMM_Shield2_Phys", 
                  extMother_log, 
                  false, 
                  0, 
                  true);

// 5. Assegnazione alla Regione Esterna 
IntermediateRegion->AddRootLogicalVolume(CMM_Shield2_log);


// ----------------------------------------------------------------------------------
// -------------------- Cryoperm Shield: Ring (G4Tubs) -------------------------
// ----------------------------------------------------------------------------------

// 2. Definizione del Solido Esterno (Oro - Madre)
G4Tubs* CMM_Shield3_solid = new G4Tubs("CMM_Shield3_Solid",
                                        cryoRing_Rin, 
                                        cryoRing_Rout,
                                        cryoRing_H / 2.0,
                                        0.0 * deg, 
                                        360.0 * deg);

G4LogicalVolume* CMM_Shield3_log = new G4LogicalVolume(CMM_Shield3_solid, 
                                                        Au, 
                                                        "CMM_Shield3_Log");

// Solido Interno (Al6061 - Figlio)
G4Tubs* CMM_Shield3_Al_solid = new G4Tubs("CMM_Shield3_Al_Solid",
                                         cryoRing_Rin + t_Au, 
                                         cryoRing_Rout - t_Au,
                                         (cryoRing_H - 2.0 * t_Au) / 2.0,
                                         0.0 * deg, 
                                         360.0 * deg);

G4LogicalVolume* CMM_Shield3_Al_log = new G4LogicalVolume(CMM_Shield3_Al_solid, Al6061, "CMM_Shield3_Al_Log");
new G4PVPlacement(0, G4ThreeVector(0,0,0), CMM_Shield3_Al_log, "CMM_Shield3_Al_Phys", CMM_Shield3_log, false, 0, true);

// 4. Posizionamento 
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, cryoRing_z_rel), 
                  CMM_Shield3_log, 
                  "CMM_Shield3_Phys", 
                  extMother_log, 
                  false, 
                  0, 
                  true);

// 5. Assegnazione alla Regione Esterna 
IntermediateRegion->AddRootLogicalVolume(CMM_Shield3_log);


// ----------------------------------------------------------------------------------
// -------------------- Cryoperm Shield: Main Cylinder (G4Tubs) ---------------------
// ----------------------------------------------------------------------------------

// 2. Definizione del Solido Esterno (Oro - Madre)
G4Tubs* CMM_Shield4_solid = new G4Tubs("CMM_Shield4_Solid",
                                        cryoMainTube_Rin, 
                                        cryoMainTube_Rout,
                                        cryoMainTube_H / 2.0,
                                        0.0 * deg, 
                                        360.0 * deg);

G4LogicalVolume* CMM_Shield4_log = new G4LogicalVolume(CMM_Shield4_solid, 
                                                       Au, 
                                                       "CMM_Shield4_Log");

// Solido Interno (Al6061 - Figlio)
G4Tubs* CMM_Shield4_Al_solid = new G4Tubs("CMM_Shield4_Al_Solid",
                                         cryoMainTube_Rin + t_Au, 
                                         cryoMainTube_Rout - t_Au,
                                         (cryoMainTube_H - 2.0 * t_Au) / 2.0,
                                         0.0 * deg, 
                                         360.0 * deg);

G4LogicalVolume* CMM_Shield4_Al_log = new G4LogicalVolume(CMM_Shield4_Al_solid, Al6061, "CMM_Shield4_Al_Log");
new G4PVPlacement(0, G4ThreeVector(0,0,0), CMM_Shield4_Al_log, "CMM_Shield4_Al_Phys", CMM_Shield4_log, false, 0, true);

// 4. Posizionamento 
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, cryoMainTube_z_rel), 
                  CMM_Shield4_log, 
                  "CMM_Shield4_Phys", 
                  extMother_log, 
                  false, 
                  0, 
                  true);

// 5. Assegnazione alla Regione Intermedia 
IntermediateRegion->AddRootLogicalVolume(CMM_Shield4_log);


// ----------------------------------------------------------------------------------
// -------------------- Cryoperm Shield: Flared Transition (G4Polycone) -------------
// ----------------------------------------------------------------------------------

// 2. Definizione del solido esterno (Oro - Madre)
const G4int nZ_cryoCone = 2;
G4double zPlanes_cryoCone[nZ_cryoCone]    = {-cryoCone_H/2.0, cryoCone_H/2.0};
G4double rInPlanes_cryoCone[nZ_cryoCone]  = {cryoCone_Rin_bot, cryoCone_Rin_top};
G4double rOutPlanes_cryoCone[nZ_cryoCone] = {cryoCone_Rout_bot, cryoCone_Rout_top};

G4Polycone* CMM_Shield5_solid = new G4Polycone("CMM_Shield5_Solid",
                                                0.0 * deg, 360.0 * deg,
                                                nZ_cryoCone,
                                                zPlanes_cryoCone,
                                                rInPlanes_cryoCone,
                                                rOutPlanes_cryoCone);

G4LogicalVolume* CMM_Shield5_log = new G4LogicalVolume(CMM_Shield5_solid, Au, "CMM_Shield5_Log"); 

// Vettori riscalati per il solido interno (Al6061 - Figlio)
G4double zPlanes_cryoCone_Al[nZ_cryoCone]    = {-cryoCone_H/2.0, cryoCone_H/2.0}; 
G4double rInPlanes_cryoCone_Al[nZ_cryoCone]  = {cryoCone_Rin_bot + t_Au, cryoCone_Rin_top + t_Au};
G4double rOutPlanes_cryoCone_Al[nZ_cryoCone] = {cryoCone_Rout_bot - t_Au, cryoCone_Rout_top - t_Au};

G4Polycone* CMM_Shield5_Al_solid = new G4Polycone("CMM_Shield5_Al_Solid",
                                                   0.0 * deg, 360.0 * deg,
                                                   nZ_cryoCone,
                                                   zPlanes_cryoCone_Al,
                                                   rInPlanes_cryoCone_Al,
                                                   rOutPlanes_cryoCone_Al);

G4LogicalVolume* CMM_Shield5_Al_log = new G4LogicalVolume(CMM_Shield5_Al_solid, Al6061, "CMM_Shield5_Al_Log");
new G4PVPlacement(0, G4ThreeVector(0,0,0), CMM_Shield5_Al_log, "CMM_Shield5_Al_Phys", CMM_Shield5_log, false, 0, true);

// 4. Posizionamento 
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, cryoCone_z_rel), 
                  CMM_Shield5_log, 
                  "CMM_Shield5_Phys", 
                  extMother_log, 
                  false, 
                  0, 
                  true);

// 5. Assegnazione alla Regione Intermedia 
IntermediateRegion->AddRootLogicalVolume(CMM_Shield5_log);


// ----------------------------------------------------------------------------------
// -------------------- Cryoperm Shield: Top Cylinder (G4Tubs) ----------------------
// ----------------------------------------------------------------------------------

// 2. Definizione del Solido Esterno (Oro - Madre)
G4Tubs* CMM_Shield6_solid = new G4Tubs("CMM_Shield6_Solid",
                                       cryoTopTube_Rin, 
                                       cryoTopTube_Rout,
                                       cryoTopTube_H / 2.0,
                                       0.0 * deg, 
                                       360.0 * deg);

G4LogicalVolume* CMM_Shield6_log = new G4LogicalVolume(CMM_Shield6_solid, 
                                                       Au, 
                                                       "CMM_Shield6_Log");

// Solido Interno (Al6061 - Figlio)
G4Tubs* CMM_Shield6_Al_solid = new G4Tubs("CMM_Shield6_Al_Solid",
                                          cryoTopTube_Rin + t_Au, 
                                          cryoTopTube_Rout - t_Au,
                                          (cryoTopTube_H - 2.0 * t_Au) / 2.0,
                                          0.0 * deg, 
                                          360.0 * deg);

G4LogicalVolume* CMM_Shield6_Al_log = new G4LogicalVolume(CMM_Shield6_Al_solid, Al6061, "CMM_Shield6_Al_Log");
new G4PVPlacement(0, G4ThreeVector(0,0,0), CMM_Shield6_Al_log, "CMM_Shield6_Al_Phys", CMM_Shield6_log, false, 0, true);

// 4. Posizionamento 
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, cryoTopTube_z_rel), 
                  CMM_Shield6_log, 
                  "CMM_Shield6_Phys", 
                  extMother_log, 
                  false, 
                  0, 
                  true);

// 5. Assegnazione alla Regione Intermedia 
IntermediateRegion->AddRootLogicalVolume(CMM_Shield6_log);


// ----------------------------------------------------------------------------------
// -------------------- T0SupportRing  -----------------------
// ----------------------------------------------------------------------------------

// --- 1. Definizione Materiale con densità corretta ---
// Rapporto tra volume reale e semplificato 
G4double density_T0SupportRing = Cu->GetDensity() * (V_true_T0SupportRing / V_simp_T0SupportRing);

G4Material* Cu_T0SupportRing = new G4Material("Cu_T0SupportRing", density_T0SupportRing, 1);
Cu_T0SupportRing->AddElement(elCu, 100*perCent);

// Il solido esterno mantiene le dimensioni originali, ma diventa d'ORO (Madre)
G4Tubs* T0SupportRing_solid = new G4Tubs("T0SupportRing_Solid",
                                      T0SupportRing_Rin, T0SupportRing_Rout,
                                      T0SupportRing_H / 2.0,
                                      0.0 * deg, 360.0 * deg);
G4LogicalVolume* T0SupportRing_log = new G4LogicalVolume(T0SupportRing_solid, Au, "T0SupportRing_Log");

// Solido interno di RAME (Figlio) rimpicciolito di t_Au su tutte le facce
G4Tubs* T0SupportRing_Cu_solid = new G4Tubs("T0SupportRing_Cu_Solid",
                                         T0SupportRing_Rin + t_Au, T0SupportRing_Rout - t_Au,
                                         (T0SupportRing_H - 2.0 * t_Au) / 2.0,
                                         0.0 * deg, 360.0 * deg);
G4LogicalVolume* T0SupportRing_Cu_log = new G4LogicalVolume(T0SupportRing_Cu_solid, Cu_T0SupportRing, "T0SupportRing_Cu_Log");

// Posizionamento del Rame dentro l'Oro (al centro locale)
new G4PVPlacement(0, G4ThreeVector(0,0,0), T0SupportRing_Cu_log, "T0SupportRing_Cu_Phys", T0SupportRing_log, false, 0, true);

// --- 3. Posizionamento ---
G4double nb_bottom_in_extMother = -118.9 * mm - extMother_Z_world; 
G4double T0SupportRing_z_rel = nb_bottom_in_extMother + 59.4 * mm;

new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, T0SupportRing_z_rel), 
                  T0SupportRing_log, 
                  "T0SupportRing_Phys", 
                  extMother_log, 
                  false, 
                  0, 
                  true);

// --- 4. Assegnazione Regione ---
IntermediateRegion->AddRootLogicalVolume(T0SupportRing_log);

// ----------------------------------------------------------------------------------
// -------------------- Bottom Support Structure (Tube + 3 Arms) --------------------
// ----------------------------------------------------------------------------------

// --- 1. Definizione Materiali (Cu_T0SupportTube e Cu_SupportArm) ---
G4Material* Cu_T0SupportTube = new G4Material("Cu_T0SupportTube", Cu->GetDensity() * tube_ratio, 1);
Cu_T0SupportTube->AddElement(elCu, 100*perCent);

G4Material* Cu_SupportArm = new G4Material("Cu_SupportArm", Cu->GetDensity() * arm_ratio, 1);
Cu_SupportArm->AddElement(elCu, 100*perCent);

// --- 2. Central Support Tube ---

// Madre (Oro)
G4Tubs* T0SupportTube_solid = new G4Tubs("T0SupportTube_Solid", supTube_Rin, supTube_Rout, 
                                      supTube_H/2.0, 0*deg, 360*deg);
G4LogicalVolume* T0SupportTube_log = new G4LogicalVolume(T0SupportTube_solid, Au, "T0SupportTube_Log");

// Figlio (Rame)
G4Tubs* T0SupportTube_Cu_solid = new G4Tubs("T0SupportTube_Cu_Solid", supTube_Rin + t_Au, supTube_Rout - t_Au, 
                                         (supTube_H - 2.0*t_Au)/2.0, 0*deg, 360*deg);
G4LogicalVolume* T0SupportTube_Cu_log = new G4LogicalVolume(T0SupportTube_Cu_solid, Cu_T0SupportTube, "T0SupportTube_Cu_Log");
new G4PVPlacement(0, G4ThreeVector(0,0,0), T0SupportTube_Cu_log, "T0SupportTube_Cu_Phys", T0SupportTube_log, false, 0, true);

new G4PVPlacement(0, G4ThreeVector(0, 0, supTube_z_center - 35 * mm), T0SupportTube_log, 
                  "T0SupportTube_Phys", extMother_log, false, 0, true);


// --- 3. Radial Arms (Fins) ---
// Madre (Oro)
G4Box* T0SupportArm_solid = new G4Box("T0SupportArm_Solid", arm_L/2.0, arm_W/2.0, arm_T/2.0);
G4LogicalVolume* T0SupportArm_log = new G4LogicalVolume(T0SupportArm_solid, Au, "T0SupportArm_Log");

// Figlio (Rame)
G4Box* T0SupportArm_Cu_solid = new G4Box("T0SupportArm_Cu_Solid", (arm_L - 2.0*t_Au)/2.0, (arm_W - 2.0*t_Au)/2.0, (arm_T - 2.0*t_Au)/2.0);
G4LogicalVolume* T0SupportArm_Cu_log = new G4LogicalVolume(T0SupportArm_Cu_solid, Cu_SupportArm, "T0SupportArm_Cu_Log");
new G4PVPlacement(0, G4ThreeVector(0,0,0), T0SupportArm_Cu_log, "T0SupportArm_Cu_Phys", T0SupportArm_log, false, 0, true);

// Posizionamento dei 3 bracci a 120 gradi
// Allineati con la sommità del tubo centrale
for (G4int i = 0; i < 3; i++) {
    G4double angle = i * 120.0 * deg;
    
    G4RotationMatrix rot;
    rot.rotateZ(angle);
    
    // Distanza radiale del centro del braccio: R_out_tubo + L/2
    G4double arm_dist = supTube_Rout + arm_L/2.0;
    G4ThreeVector pos(arm_dist, 0, arm_z_center - 37 * mm);
    pos.rotateZ(angle);
    
    new G4PVPlacement(G4Transform3D(rot, pos), T0SupportArm_log, "T0SupportArm_Phys", 
                      extMother_log, false, i, true);
}

// Assegnazione Region
IntermediateRegion->AddRootLogicalVolume(T0SupportTube_log);
IntermediateRegion->AddRootLogicalVolume(T0SupportArm_log);


// ----------------------------------------------------------------------------------
// -------------------- Inner Series: Tapered Assembly with Gaps --------------------
// ----------------------------------------------------------------------------------

// Materiale base per i calcoli di densità
G4double rho_Cu = Cu->GetDensity();

// Imbuto superiore
G4double funnel_ratio = 3844.3131 / 10056.271; //
G4Material* Cu_T0ColdFingerFunnel = new G4Material("Cu_T0ColdFingerFunnel", rho_Cu * funnel_ratio, 1);
Cu_T0ColdFingerFunnel->AddElement(elCu, 100*perCent);

// Tubo conico centrale
G4double midTube_ratio = 2653.4093 / 3154.6423; //
G4Material* Cu_T0ColdFingerTube = new G4Material("Cu_T0ColdFingerTube", rho_Cu * midTube_ratio, 1);
Cu_T0ColdFingerTube->AddElement(elCu, 100*perCent);

// Blocco di base
G4double baseBlock_ratio = 750.0 / 700.0; //
G4Material* Cu_BaseBlock = new G4Material("Cu_BaseBlock", rho_Cu * baseBlock_ratio, 1);
Cu_BaseBlock->AddElement(elCu, 100*perCent);

// --- 1. Blocco di Base (G4Box) ---
// Madre (Oro)
G4Box* T0ColdFingerBase_solid = new G4Box("T0ColdFingerBase_Solid", T0ColdFingerBase_X/2.0, T0ColdFingerBase_Y/2.0, T0ColdFingerBase_Z/2.0);
G4LogicalVolume* T0ColdFingerBase_log = new G4LogicalVolume(T0ColdFingerBase_solid, Au, "T0ColdFingerBase_Log");

// Figlio (Rame)
G4Box* T0ColdFingerBase_Cu_solid = new G4Box("T0ColdFingerBase_Cu_Solid", (T0ColdFingerBase_X - 2.0*t_Au)/2.0, (T0ColdFingerBase_Y - 2.0*t_Au)/2.0, (T0ColdFingerBase_Z - 2.0*t_Au)/2.0);
G4LogicalVolume* T0ColdFingerBase_Cu_log = new G4LogicalVolume(T0ColdFingerBase_Cu_solid, Cu_BaseBlock, "T0ColdFingerBase_Cu_Log");
new G4PVPlacement(0, G4ThreeVector(0,0,0), T0ColdFingerBase_Cu_log, "T0ColdFingerBase_Cu_Phys", T0ColdFingerBase_log, false, 0, true);

// Posizionamento 
new G4PVPlacement(0, G4ThreeVector(0,0, T0ColdFingerBase_z_center + extMother_Z_world_shift-1 * mm), T0ColdFingerBase_log, "T0ColdFingerBase_Phys", extMother_log, false, 0, true);

// --- 2. Tubo Conico Centrale (G4Polycone) ---
const G4int nZ_T0ColdFingerTube = 2;
G4double zT0ColdFingerTube[nZ_T0ColdFingerTube] = {-T0ColdFingerTube_H/2.0, T0ColdFingerTube_H/2.0};
G4double rInT0ColdFingerTube[nZ_T0ColdFingerTube] = {T0ColdFingerTube_Rin_bot, T0ColdFingerTube_Rin_top};
G4double rOutT0ColdFingerTube[nZ_T0ColdFingerTube] = {T0ColdFingerTube_Rout_bot, T0ColdFingerTube_Rout_top};

// Madre (Oro)
G4Polycone* T0ColdFingerTube_solid = new G4Polycone("T0ColdFingerTube_Solid", 0*deg, 360*deg, nZ_T0ColdFingerTube, zT0ColdFingerTube, rInT0ColdFingerTube, rOutT0ColdFingerTube);
G4LogicalVolume* T0ColdFingerTube_log = new G4LogicalVolume(T0ColdFingerTube_solid, Au, "T0ColdFingerTube_Log");

// Figlio (Rame) - Scaliamo i vettori per l'interno del Polycone
G4double zT0ColdFingerTube_Cu[nZ_T0ColdFingerTube] = {-T0ColdFingerTube_H/2.0 + t_Au, T0ColdFingerTube_H/2.0 - t_Au};
G4double rInT0ColdFingerTube_Cu[nZ_T0ColdFingerTube] = {T0ColdFingerTube_Rin_bot + t_Au, T0ColdFingerTube_Rin_top + t_Au};
G4double rOutT0ColdFingerTube_Cu[nZ_T0ColdFingerTube] = {T0ColdFingerTube_Rout_bot - t_Au, T0ColdFingerTube_Rout_top - t_Au};

G4Polycone* T0ColdFingerTube_Cu_solid = new G4Polycone("T0ColdFingerTube_Cu_Solid", 0*deg, 360*deg, nZ_T0ColdFingerTube, zT0ColdFingerTube_Cu, rInT0ColdFingerTube_Cu, rOutT0ColdFingerTube_Cu);
G4LogicalVolume* T0ColdFingerTube_Cu_log = new G4LogicalVolume(T0ColdFingerTube_Cu_solid, Cu_T0ColdFingerTube, "T0ColdFingerTube_Cu_Log");
new G4PVPlacement(0, G4ThreeVector(0,0,0), T0ColdFingerTube_Cu_log, "T0ColdFingerTube_Cu_Phys", T0ColdFingerTube_log, false, 0, true);

//new G4PVPlacement(0, G4ThreeVector(0,0, T0ColdFingerTube_z_center + extMother_Z_world_shift), T0ColdFingerTube_log, "T0ColdFingerTube_Phys", extMother_log, false, 0, true);
new G4PVPlacement(0, G4ThreeVector(0,0, T0ColdFingerTube_z_center + extMother_Z_world_shift + Nb_Assembly_z_world_shift + 20 * mm), T0ColdFingerTube_log, "T0ColdFingerTube_Phys", Nb_Assembly_log, false, 0, true);

// --- 3. Imbuto Superiore (G4Polycone) ---
const G4int nZ_T0ColdFingerFunnel = 2;
G4double zT0ColdFingerFunnel[nZ_T0ColdFingerFunnel] = {-T0ColdFingerFunnel_H/2.0, T0ColdFingerFunnel_H/2.0};
G4double rInT0ColdFingerFunnel[nZ_T0ColdFingerFunnel] = {T0ColdFingerFunnel_Rin_bot, T0ColdFingerFunnel_Rin_top};
G4double rOutT0ColdFingerFunnel[nZ_T0ColdFingerFunnel] = {T0ColdFingerFunnel_Rout_bot, T0ColdFingerFunnel_Rout_top};

// Madre (Oro)
G4Polycone* T0ColdFingerFunnel_solid = new G4Polycone("T0ColdFingerFunnel_Solid", 0*deg, 360*deg, nZ_T0ColdFingerFunnel, zT0ColdFingerFunnel, rInT0ColdFingerFunnel, rOutT0ColdFingerFunnel);
G4LogicalVolume* T0ColdFingerFunnel_log = new G4LogicalVolume(T0ColdFingerFunnel_solid, Au, "T0ColdFingerFunnel_Log");

// Figlio (Rame) - Scaliamo i vettori per l'interno del Polycone
G4double zT0ColdFingerFunnel_Cu[nZ_T0ColdFingerFunnel] = {-T0ColdFingerFunnel_H/2.0 + t_Au, T0ColdFingerFunnel_H/2.0 - t_Au};
G4double rInT0ColdFingerFunnel_Cu[nZ_T0ColdFingerFunnel] = {T0ColdFingerFunnel_Rin_bot + t_Au, T0ColdFingerFunnel_Rin_top + t_Au};
G4double rOutT0ColdFingerFunnel_Cu[nZ_T0ColdFingerFunnel] = {T0ColdFingerFunnel_Rout_bot - t_Au, T0ColdFingerFunnel_Rout_top - t_Au};

G4Polycone* T0ColdFingerFunnel_Cu_solid = new G4Polycone("T0ColdFingerFunnel_Cu_Solid", 0*deg, 360*deg, nZ_T0ColdFingerFunnel, zT0ColdFingerFunnel_Cu, rInT0ColdFingerFunnel_Cu, rOutT0ColdFingerFunnel_Cu);
G4LogicalVolume* T0ColdFingerFunnel_Cu_log = new G4LogicalVolume(T0ColdFingerFunnel_Cu_solid, Cu_T0ColdFingerFunnel, "T0ColdFingerFunnel_Cu_Log");
new G4PVPlacement(0, G4ThreeVector(0,0,0), T0ColdFingerFunnel_Cu_log, "T0ColdFingerFunnel_Cu_Phys", T0ColdFingerFunnel_log, false, 0, true);

//new G4PVPlacement(0, G4ThreeVector(0,0, T0ColdFingerFunnel_z_center + extMother_Z_world_shift), T0ColdFingerFunnel_log, "T0ColdFingerFunnel_Phys", extMother_log, false, 0, true);
new G4PVPlacement(0, G4ThreeVector(0,0, -DetAssembly_H / 2.0 + T0ColdFingerFunnel_H/2.), T0ColdFingerFunnel_log, "T0ColdFingerFunnel_Phys", DetAssembly_log, false, 0, true);

// Assegnazione Region
IntermediateRegion->AddRootLogicalVolume(T0ColdFingerBase_log);
IntermediateRegion->AddRootLogicalVolume(T0ColdFingerTube_log);
IntermediateRegion->AddRootLogicalVolume(T0ColdFingerFunnel_log);

// ----------------------------------------------------------------------------------
// -------------------- T2 Irregular Plate (IntermediateRegion) --------------------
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
G4LogicalVolume* T2StageHolder_log = new G4LogicalVolume(finalPlate_solid, Al6061, "T2StageHolder_Log");

new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, T2StageHolder_z_rel + 65 * mm), 
                  T2StageHolder_log, 
                  "T2StageHolder_Phys", 
                  fpaMother_log, 
                  false, 
                  0, 
                  true);

// Assegnazione Regione
IntermediateRegion->AddRootLogicalVolume(T2StageHolder_log);


// ----------------------------------------------------------------------------------
// -------------------- T2 Circular Base Plate ----------------
// ----------------------------------------------------------------------------------

// 1. Definizione Materiale con densità corretta

G4double density_T2StagePlate = Al6061->GetDensity() * (V_true_fpaBase / V_simp_fpaBase);

G4Material* Al_T2StagePlate = new G4Material("Al_T2StagePlate", density_T2StagePlate, 5);
Al_T2StagePlate->AddElement(elAl, 97.9*perCent);
Al_T2StagePlate->AddElement(elMg, 1.0*perCent);
Al_T2StagePlate->AddElement(elSi, 0.6*perCent);
Al_T2StagePlate->AddElement(elCu, 0.28*perCent);
Al_T2StagePlate->AddElement(elCr, 0.22*perCent);

// 2. Definizione Geometria (G4Tubs)
G4Tubs* T2StagePlate_solid = new G4Tubs("T2StagePlate_Solid",
                                   fpaBase_Rin, fpaBase_Rout,
                                   fpaBase_H / 2.0,
                                   0.0 * deg, 360.0 * deg);

G4LogicalVolume* T2StagePlate_log = new G4LogicalVolume(T2StagePlate_solid, Al_T2StagePlate, "T2StagePlate_Log");

// 3. Posizionamento: Poggiata sulla piastra irregolare 
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, T2StagePlate_z_rel + 65 * mm), 
                  T2StagePlate_log, 
                  "T2StagePlate_Phys", 
                  fpaMother_log, 
                  false, 
                  0, 
                  true);

// 4. Assegnazione Regione
IntermediateRegion->AddRootLogicalVolume(T2StagePlate_log);

// ----------------------------------------------------------------------------------
// -------------------- T2 Simplified Tapered Shell (G4Cons) -----------------------
// ----------------------------------------------------------------------------------

// 2. Creazione del guscio conico cavo (Solido unico, senza sottrazioni interne)
G4Cons* T2Shell_cone_solid = new G4Cons("T2ShellCone_Solid",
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

G4VSolid* T2Shell_final = T2Shell_cone_solid;

    for (G4int i = 0; i < 3; i++) {
        G4double angle = i * 120.0 * deg;

        G4RotationMatrix rotW; 
        rotW.rotateZ(angle + 90.0 * deg); 

        G4ThreeVector posW(radial_dist, 0, win_z_pos);
        posW.rotateZ(angle); 

        T2Shell_final = new G4SubtractionSolid("T2Shell_With_Window", 
                                         T2Shell_final, 
                                         window_cut, 
                                         G4Transform3D(rotW, posW));


    }

// 5. Volume Logico e Piazzamento
G4LogicalVolume* T2Shell_log = new G4LogicalVolume(T2Shell_final, Al6061, "T2Shell_Log");

new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, T2Shelll_z_rel + 65 * mm), 
                  T2Shell_log, 
                  "T2Shell_Phys", 
                  fpaMother_log, 
                  false, 0, true);

IntermediateRegion->AddRootLogicalVolume(T2Shell_log);


// ----------------------------------------------------------------------------------
// ----------------------------- FPA Triangular Frame -------------------------------
// ----------------------------------------------------------------------------------

// --- 1. Definizione Materiali ---
G4double box_ratio = 31468.0375 / 28579.8824; //
G4Material* Al_FPABoxMat = new G4Material("Al_FPABoxMat", Al6061->GetDensity() * box_ratio, 5);
Al_FPABoxMat->AddElement(elAl, 97.9*perCent);
Al_FPABoxMat->AddElement(elMg, 1.0*perCent);
Al_FPABoxMat->AddElement(elSi, 0.6*perCent);
Al_FPABoxMat->AddElement(elCu, 0.28*perCent);
Al_FPABoxMat->AddElement(elCr, 0.22*perCent);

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

G4LogicalVolume* T2Frame_log = new G4LogicalVolume(fpaFrame_solid, Al6061, "T2Frame_Log");

// --- 3. Scatola Rettangolare ---
G4double boxW = 60.6*mm; G4double boxT = 10.2*mm; G4double boxH = 46.0*mm; //
G4Box* T2Box_solid = new G4Box("T2Box_Solid", boxW/2., boxT/2., boxH/2.);
G4LogicalVolume* T2Box_log = new G4LogicalVolume(T2Box_solid, Al_FPABoxMat, "T2Box_Log");

// --- 4. Posizionamento con simmetria a 120 gradi ---

for (G4int i = 0; i < 3; i++) {
    G4double localAngle = i * 120.0 * deg; //

    // --- A. Posizionamento Telai ---
    G4RotationMatrix rotF; 
    rotF.rotateY(-90.0 * deg);    // Alza il telaio dal piano XY al piano XZ
    rotF.rotateZ(localAngle);     // Ruota per l'orientamento radiale

    //G4ThreeVector posF(frame_radial_dist, 0, frame_z_center);
    G4ThreeVector posF(frame_radial_dist, 0, frame_z_center - 24 * mm + 65 * mm); // Allineato con la finestra

    posF.rotateZ(localAngle);     // Ruota il punto di piazzamento

    new G4PVPlacement(G4Transform3D(rotF, posF), 
                      T2Frame_log, "T2Frame_Phys", 
                      fpaMother_log, false, i, true);

    // --- B. Posizionamento Scatole (Boxes) ---
    // Le scatole sono sfasate di 60 gradi rispetto ai telai
    G4double boxAngle = - localAngle; // la box è dal lato opposto al telaio, quindi non serve offset di 60 gradi

    G4RotationMatrix rotB;

    rotB.rotateZ(boxAngle + 90.0 * deg); // Orientamento tangenziale/radiale della scatola


    G4ThreeVector posB(box_radial_dist, 0, frame_z_center + 65 * mm); // Allineato con la finestra
    posB.rotateZ(boxAngle);       // Ruota il punto di piazzamento

    new G4PVPlacement(G4Transform3D(rotB, posB), 
                      T2Box_log, "T2Box_Phys", 
                      fpaMother_log, false, i, true);
}

// Assegnazione Region
IntermediateRegion->AddRootLogicalVolume(T2Frame_log);
IntermediateRegion->AddRootLogicalVolume(T2Box_log);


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
G4Tubs* T2ShellBase_solid = new G4Tubs("T2ShellBase_Solid", 
                                   20 * mm,   //
                                   shell_R1out,  
                                   fpaBaseThick/2., 
                                   0.0*deg, 360.0*deg);

G4LogicalVolume* T2ShellBase_log = new G4LogicalVolume(T2ShellBase_solid, Al6061, "T2ShellBase_Log");

new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, fpaHexBase_z_rel + 65 * mm), 
                  T2ShellBase_log, 
                  "T2ShellBase_Phys", 
                  fpaMother_log, 
                  false, 0, true);

IntermediateRegion->AddRootLogicalVolume(T2ShellBase_log);

// ----------------------------------------------------------------------------------
// -------------------- T2 Circular Top Plate (Sostituisce Hex) --------------------
// ----------------------------------------------------------------------------------

// Usiamo il raggio del cono alla sommità (R2)
G4Tubs* T2ShellTop_solid = new G4Tubs("T2ShellTop_Solid", 
                                  fpaNeck_Rin, // Raggio interno (per il collo)
                                  shell_R2out,   // Raggio esterno (combacia col cono)
                                  fpaShellTopThick/2., 
                                  0.0*deg, 360.0*deg);

G4LogicalVolume* T2ShellTop_log = new G4LogicalVolume(T2ShellTop_solid, Al6061, "T2ShellTop_Log");

new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, fpaShellTop_z_rel + 65 * mm), 
                  T2ShellTop_log, 
                  "T2ShellTop_Phys", 
                  fpaMother_log, 
                  false, 0, true);

IntermediateRegion->AddRootLogicalVolume(T2ShellTop_log);


// ----------------------------------------------------------------------------------
// -------------------- T2 Top Neck Cylinder ------------------
// ----------------------------------------------------------------------------------

// 2. Definizione del Solido (G4Tubs)
G4Tubs* T2Neck_solid = new G4Tubs("T2Neck_Solid",
                                   fpaNeck_Rin, fpaNeck_Rout,
                                   fpaNeck_H / 2.0,
                                   0.0 * deg, 360.0 * deg);

// 3. Volume Logico (Alluminio per visibilità)
G4LogicalVolume* T2Neck_log = new G4LogicalVolume(T2Neck_solid, Al6061, "T2Neck_Log");

// 4. Posizionamento relativo: Appoggiato su fpaShellTop_z_rel
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, fpaNeck_z_rel + 65 * mm), 
                  T2Neck_log, 
                  "T2Neck_Phys", 
                  fpaMother_log, 
                  false, 0, true);

// 5. Assegnazione Regione
IntermediateRegion->AddRootLogicalVolume(T2Neck_log);

// secondo pezzo cilindrico
G4Tubs* T2Neck2_solid = new G4Tubs("T2Neck2_Solid",
                                   fpaNeck_RinTop, fpaNeck_Rout,
                                   fpaNeck2_H / 2.0,
                                   0.0 * deg, 360.0 * deg);

G4LogicalVolume* T2Neck2_log = new G4LogicalVolume(T2Neck2_solid, Al6061, "T2Neck2_Log");

new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, fpaNeck2_z_rel + 65 * mm), 
                  T2Neck2_log, 
                  "T2Neck2_Phys", 
                  fpaMother_log, 
                  false, 0, true);

IntermediateRegion->AddRootLogicalVolume(T2Neck2_log);


// ----------------------------------------------------------------------------------   
// -------------------- T2 Stage PCB  ------------------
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
G4ExtrudedSolid* T2StagePCB_solid = new G4ExtrudedSolid("T2StagePCB_Solid", polygon, FPAframeBox_halfThick, 
                                                    G4TwoVector(0,0), 1.0, G4TwoVector(0,0), 1.0);

// --- 3. Materiale (con fattore di riempimento Vtrue/Vsimp) ---
G4double total_Vtrue = 52460.80 + 114594.85;
G4double total_Vsimp = 241159.13 + 583131.01;
G4double box_density = Al6061->GetDensity() * (total_Vtrue / total_Vsimp);

G4Material* T2StagePCB_Al = new G4Material("T2StagePCB_Material", box_density, 1);
T2StagePCB_Al->AddMaterial(Al6061, 100*perCent);

G4LogicalVolume* T2StagePCB_log = new G4LogicalVolume(T2StagePCB_solid, T2StagePCB_Al, "T2StagePCB_Log");

for (G4int i = 0; i < 3; i++) {
    G4double angle = i * 120.0 * deg ; 

    // --- ROTAZIONE ---
    G4RotationMatrix rotB;
    rotB.rotateX(80.0 * deg );
    rotB.rotateZ(angle + 90 * deg);

    // --- POSIZIONE ---
    G4ThreeVector posB(FPAframeBox_radial_dist, 0, FPAframeBox_z_offset + 65 * mm);
    posB.rotateZ(angle);

    new G4PVPlacement(G4Transform3D(rotB, posB), 
                      T2StagePCB_log, "T2StagePCB_Phys", 
                      fpaMother_log, false, i, true);
}

IntermediateRegion->AddRootLogicalVolume(T2StagePCB_log);


// ----------------------------------------------------------------------------------   
// -------------------- Componenti AMP SQUID  ----------------------
// ----------------------------------------------------------------------------------   

// --- 1. Substrato di Silicio (Si) ---
G4double si_side  = 4.0 * mm;
G4double si_thick = 725.0 * um;

G4Box* si_solid = new G4Box("AmpSquid_Si_Solid", si_side/2.0, si_side/2.0, si_thick/2.0);
G4LogicalVolume* si_log = new G4LogicalVolume(si_solid, Si, "AmpSquid_Si_Log"); 

// --- 2. Strato di Niobio NB1 ---
G4double nb1_thick = 150.0 * nm;
G4double nb1_area  = 2.75 * mm2;
G4double nb1_side  = std::sqrt(nb1_area); // Approssimazione quadrata (~1.658 mm)

G4Box* nb1_solid = new G4Box("AmpSquid_NB1_Solid", nb1_side/2.0, nb1_side/2.0, nb1_thick/2.0);
G4LogicalVolume* nb1_log = new G4LogicalVolume(nb1_solid, Nb, "AmpSquid_NB1_Log");

// --- 3. Strato di Niobio NB2 ---
G4double nb2_thick = 250.0 * nm;
G4double nb2_area  = 0.45 * mm2;
G4double nb2_side  = std::sqrt(nb2_area); // Approssimazione quadrata (~0.671 mm)

G4Box* nb2_solid = new G4Box("AmpSquid_NB2_Solid", nb2_side/2.0, nb2_side/2.0, nb2_thick/2.0);
G4LogicalVolume* nb2_log = new G4LogicalVolume(nb2_solid, Nb, "AmpSquid_NB2_Log");

G4double AmpSquid_z_surface = 0.0; // Centro del PCB come riferimento Z=0

// --- 4. posizioni dei chip sul piano del PCB (X, Y locali) ---
// Essendo coordinate locali, lo zero (0,0) corrisponde al centro geometrico del poligono.
std::vector<G4TwoVector> ampSquid_positions = {
    {-30.0 * mm,  40.0 * mm },  // Esempio Chip 1 
    {-30.0 * mm,  -40.0 * mm },  // Esempio Chip 2 
    { 30.0 * mm,   40.0 * mm },   // Esempio Chip 3
    { 30.0 * mm,  -40.0 * mm }   // Esempio Chip 4 
};


// ----------------------------------------------------------------------------------
// -------------------- Schermo CMM AMP SQUID --------------------------------------
// ----------------------------------------------------------------------------------
// Fonte: mail "Some details on AMP SQ shielding" (Cucchetti/van Weers/Dercksen/Jackson,
// 12-18/05/2026). Materiale e topologia qualitativa confermati via mail + CAD SRON;
// NESSUNO spessore numerico fornito in mail -> PLACEHOLDER sotto, da verificare sul CAD
// (owncloud2.sron.nl/index.php/s/gz3b3xtJPvXmYDN, pwd NXB_Lining) prima di pubblicare risultati.

G4double cmm_shield_thick = 0.5 * mm;   // PLACEHOLDER - non specificato in mail, verificare su CAD
G4double cmm_shield_gap   = 0.2 * mm;   // PLACEHOLDER - margine di assemblaggio, non specificato
G4double cmm_au_thick = t_Au;

// Materiale CMM (Cryophy/Cryoperm): lega Ni-Fe tipica ~80% Ni, 15% Fe, 5% Mo/Cu.
// Composizione esatta non fornita dalle mail: verificare con SRON se serve precisione.
G4Material* CMM_base = new G4Material("CMM_Cryophy", 8.7*g/cm3, 3);
CMM_base->AddMaterial(Ni, 80.0*perCent);
CMM_base->AddMaterial(Fe, 15.0*perCent);
CMM_base->AddMaterial(Mo, 5.0*perCent);
G4double ampSquid_stack_thick = si_thick + nb1_thick + nb2_thick;
G4double ampSquid_stack_center_z = AmpSquid_z_surface - ampSquid_stack_thick/2.0;
G4double cmm_inner_half_xy = si_side/2.0 + cmm_shield_gap;
G4double cmm_box_dx = 2.0 * (cmm_inner_half_xy + cmm_shield_thick);
G4double cmm_box_dy = cmm_box_dx;
G4double cmm_box_dz = ampSquid_stack_thick + 2.0*cmm_shield_gap + 2.0*cmm_shield_thick;

G4double cmm_inner_dx = si_side + 2.0*cmm_shield_gap;
G4double cmm_inner_dy = cmm_inner_dx;
G4double cmm_inner_dz = ampSquid_stack_thick + 2.0*cmm_shield_gap;

G4double local_margin = 2.0 * mm;
G4double local_pcb_dx = cmm_box_dx + 2.0*local_margin;
G4double local_pcb_dy = cmm_box_dy + 2.0*local_margin;
G4double local_pcb_dz = cmm_box_dz + 2.0*local_margin;

G4Box* ampLocalPCB_solid = new G4Box("AmpSquid_LocalPCB_Solid",
                                     local_pcb_dx/2.0,
                                     local_pcb_dy/2.0,
                                     local_pcb_dz/2.0);
G4LogicalVolume* ampLocalPCB_log = new G4LogicalVolume(ampLocalPCB_solid,
                                                       T2StagePCB_Al,
                                                       "AmpSquid_LocalPCB_Log");

G4Box* cmm_outer_au_solid = new G4Box("AmpSquid_CMM_OuterAu_Solid",
                                      cmm_box_dx/2.0,
                                      cmm_box_dy/2.0,
                                      cmm_box_dz/2.0);
G4LogicalVolume* cmm_outer_au_log = new G4LogicalVolume(cmm_outer_au_solid,
                                                        Au,
                                                        "AmpSquid_CMM_OuterAu_Log");

G4Box* cmm_solid = new G4Box("AmpSquid_CMM_Solid",
                             cmm_box_dx/2.0 - cmm_au_thick,
                             cmm_box_dy/2.0 - cmm_au_thick,
                             cmm_box_dz/2.0 - cmm_au_thick);
G4LogicalVolume* cmm_shell_log = new G4LogicalVolume(cmm_solid,
                                                     CMM_base,
                                                     "AmpSquid_CMM_Log");
new G4PVPlacement(0, G4ThreeVector(0,0,0),
                  cmm_shell_log, "AmpSquid_CMM_Phys",
                  cmm_outer_au_log, false, 0, true);

G4Box* cmm_inner_au_solid = new G4Box("AmpSquid_CMM_InnerAu_Solid",
                                      (cmm_inner_dx + 2.0*cmm_au_thick)/2.0,
                                      (cmm_inner_dy + 2.0*cmm_au_thick)/2.0,
                                      (cmm_inner_dz + 2.0*cmm_au_thick)/2.0);
G4LogicalVolume* cmm_inner_au_log = new G4LogicalVolume(cmm_inner_au_solid,
                                                        Au,
                                                        "AmpSquid_CMM_InnerAu_Log");
new G4PVPlacement(0, G4ThreeVector(0,0,0),
                  cmm_inner_au_log, "AmpSquid_CMM_InnerAu_Phys",
                  cmm_shell_log, false, 0, true);

G4Box* ampCavity_solid = new G4Box("AmpSquid_Cavity_Solid",
                                   cmm_inner_dx/2.0,
                                   cmm_inner_dy/2.0,
                                   cmm_inner_dz/2.0);
G4LogicalVolume* ampCavity_log = new G4LogicalVolume(ampCavity_solid,
                                                     G4_Galactic,
                                                     "AmpSquid_Cavity_Log");
new G4PVPlacement(0, G4ThreeVector(0,0,0),
                  ampCavity_log, "AmpSquid_Cavity_Phys",
                  cmm_inner_au_log, false, 0, true);

G4double si_z = -ampSquid_stack_thick/2.0 + si_thick/2.0;
G4double nb1_z = -ampSquid_stack_thick/2.0 + si_thick + nb1_thick/2.0;
G4double nb2_z = -ampSquid_stack_thick/2.0 + si_thick + nb1_thick + nb2_thick/2.0;

for (size_t j = 0; j < ampSquid_positions.size(); ++j) {
    G4double x_local = ampSquid_positions[j].x();
    G4double y_local = ampSquid_positions[j].y();
    G4int chip_id = j;

    new G4PVPlacement(nullptr,
                      G4ThreeVector(x_local, y_local, ampSquid_stack_center_z),
                      ampLocalPCB_log,
                      "AmpSquid_LocalPCB_Phys_" + std::to_string(chip_id),
                      T2StagePCB_log,
                      false,
                      chip_id,
                      true);
    new G4PVPlacement(nullptr,
                      G4ThreeVector(0,0,0),
                      cmm_outer_au_log,
                      "AmpSquid_CMM_OuterAu_Phys_" + std::to_string(chip_id),
                      ampLocalPCB_log,
                      false,
                      chip_id,
                      true);

    new G4PVPlacement(nullptr,
                      G4ThreeVector(0,0,si_z),
                      si_log,
                      "AmpSquid_Si_Phys_" + std::to_string(chip_id),
                      ampCavity_log,
                      false,
                      chip_id,
                      true);
    new G4PVPlacement(nullptr,
                      G4ThreeVector(0,0,nb1_z),
                      nb1_log,
                      "AmpSquid_NB1_Phys_" + std::to_string(chip_id),
                      ampCavity_log,
                      false,
                      chip_id,
                      true);
    new G4PVPlacement(nullptr,
                      G4ThreeVector(0,0,nb2_z),
                      nb2_log,
                      "AmpSquid_NB2_Phys_" + std::to_string(chip_id),
                      ampCavity_log,
                      false,
                      chip_id,
                      true);
}

InnerRegion->AddRootLogicalVolume(ampLocalPCB_log);


// ----------------------------------------------------------------------------------
// -------------------------------- Schermo ADR -------------------------------------
// ----------------------------------------------------------------------------------

// --- 2. Definizione dei Solidi ---
// Cilindro (Tubo)
G4Tubs* EMC_ADRTube_solid = new G4Tubs("EMC_ADRTube_Solid", 
                                      EMC_ADR_Rin, EMC_ADR_Rout, 
                                      EMC_ADR_H / 2.0, 
                                      0.0*deg, 360.0*deg);

// Base (Disco pieno)
G4Tubs* EMC_ADRBase_solid = new G4Tubs("EMC_ADRBase_Solid", 
                                      0.0 * mm, EMC_ADR_base_Rout, 
                                      EMC_ADR_base_H / 2.0, 
                                      0.0*deg, 360.0*deg);

// --- 3. Volumi Logici ---
G4LogicalVolume* EMC_ADRTube_log = new G4LogicalVolume(EMC_ADRTube_solid, Al6061, "EMC_ADRTube_Log");
G4LogicalVolume* EMC_ADRBase_log = new G4LogicalVolume(EMC_ADRBase_solid, Al6061, "EMC_ADRBase_Log");

// Piazzamento nel volume logico della Madre 
new G4PVPlacement(0, G4ThreeVector(0, 0, EMC_ADR_local_tube_z), 
                  EMC_ADRTube_log, "EMC_ADRTube_Phys", 
                  EMC_ADR_outerMother_log, false, 0, true);

new G4PVPlacement(0, G4ThreeVector(0, 0, EMC_ADR_local_base_z), 
                  EMC_ADRBase_log, "EMC_ADRBase_Phys", 
                  EMC_ADR_outerMother_log, false, 0, true);

ExternalRegion->AddRootLogicalVolume(EMC_ADRTube_log);
ExternalRegion->AddRootLogicalVolume(EMC_ADRBase_log);


// ----------------------------------------------------------------------------------
// -------------------- Piastra di Supporto Anulare (Support Plate) -----------------
// ----------------------------------------------------------------------------------

// --- 2. Definizione del Solido ---
G4Tubs* EMC_ADR_plate_solid = new G4Tubs("EMC_ADR_plate_Solid",
                                            plate_Rin, plate_Rout,
                                            plate_H / 2.0, 
                                            0.0 * deg, 360.0 * deg);

// --- 3. Volume Logico ---
G4LogicalVolume* EMC_ADR_plate_log = new G4LogicalVolume(EMC_ADR_plate_solid, 
                                                            Al6061, 
                                                            "EMC_ADR_plate_Log");

// --- 4. Posizionamento ---

new G4PVPlacement(0, G4ThreeVector(0, 0, plate_z_pos),
                  EMC_ADR_plate_log, "EMC_ADR_plate_Phys",
                  EMC_ADR_outerMother_log, false, 0, true);

ExternalRegion->AddRootLogicalVolume(EMC_ADR_plate_log);

// ----------------------------------------------------------------------------------
// -------------------- Anello Esterno di Chiusura (Outer Rim/Flange) ---------------
// ----------------------------------------------------------------------------------

// --- 2. Definizione del Solido ---
G4Tubs* EMC_ADR_outerRim_solid = new G4Tubs("EMC_ADR_OuterRim_Solid",
                                        rim_Rin, rim_Rout,
                                        rim_H / 2.0, 
                                        0.0 * deg, 360.0 * deg);

// --- 3. Volume Logico ---
G4LogicalVolume* EMC_ADR_outerRim_log = new G4LogicalVolume(EMC_ADR_outerRim_solid, 
                                                            Al6061, 
                                                            "EMC_ADR_OuterRim_Log");

// --- 4. Posizionamento ---
new G4PVPlacement(0, G4ThreeVector(0, 0, rim_z_pos),
                  EMC_ADR_outerRim_log, "EMC_ADR_OuterRim_Phys",
                  EMC_ADR_outerMother_log, false, 0, true);

ExternalRegion->AddRootLogicalVolume(EMC_ADR_outerRim_log);

// ----------------------------------------------------------------------------------
// -------------------- Anello di Base (Inner Base Ring) ----------------------------
// ----------------------------------------------------------------------------------

// --- 2. Definizione del Solido ---
G4Tubs* EMC_ADR_baseRing_solid = new G4Tubs("EMC_ADR_BaseRing_Solid",
                                        baseRing_Rin, baseRing_Rout,
                                        baseRing_H / 2.0, // Mezza altezza (4.0 mm)
                                        0.0 * deg, 360.0 * deg);

// --- 3. Volume Logico ---
G4LogicalVolume* EMC_ADR_baseRing_log = new G4LogicalVolume(EMC_ADR_baseRing_solid, 
                                                        Al6061, 
                                                        "EMC_ADR_BaseRing_Log");

// --- 4. Posizionamento ---
new G4PVPlacement(0, G4ThreeVector(0, 0, EMC_ADR_baseRing_z_pos),
                  EMC_ADR_baseRing_log, "EMC_ADR_BaseRing_Phys",
                  EMC_ADR_outerMother_log, false, 0, true);

ExternalRegion->AddRootLogicalVolume(EMC_ADR_baseRing_log);

// ----------------------------------------------------------------------------------
// -------------------- Guscio Conico Superiore (EMC_ADR Outer Cone) --------------------
// ----------------------------------------------------------------------------------

// --- 2. Definizione del Solido ---
G4Cons* EMC_ADR_outerCone_solid = new G4Cons("EMC_ADR_OuterCone_Solid",
                                         EMC_ADR_cone_R1in, EMC_ADR_cone_R1out, // Base 1 (-dz)
                                         EMC_ADR_cone_R2in, EMC_ADR_cone_R2out, // Base 2 (+dz)
                                         EMC_ADR_cone_H / 2.0,              // Mezza altezza (196 mm)
                                         0.0 * deg, 360.0 * deg);

// --- 3. Volume Logico ---
G4LogicalVolume* EMC_ADR_outerCone_log = new G4LogicalVolume(EMC_ADR_outerCone_solid, 
                                                            Al6061, 
                                                            "EMC_ADR_OuterCone_Log");

// --- 4. Posizionamento ---

new G4PVPlacement(0, G4ThreeVector(0, 0, cone_z_pos),
                  EMC_ADR_outerCone_log, "EMC_ADR_OuterCone_Phys",
                  EMC_ADR_outerMother_log, false, 0, true);

ExternalRegion->AddRootLogicalVolume(EMC_ADR_outerCone_log);

// ----------------------------------------------------------------------------------
// -------------------- Coperchio Superiore (EMC_ADR Top Cap) ---------------------------
// ----------------------------------------------------------------------------------

// --- 2. Definizione del Solido ---
G4Tubs* EMC_ADR_topCap_solid = new G4Tubs("EMC_ADR_TopCap_Solid",
                                      EMC_ADR_topCap_Rin, EMC_ADR_topCap_Rout,
                                      EMC_ADR_topCap_H / 2.0, // Mezza altezza (0.5 mm)
                                      0.0 * deg, 360.0 * deg);

// --- 3. Volume Logico ---
G4LogicalVolume* EMC_ADR_topCap_log = new G4LogicalVolume(EMC_ADR_topCap_solid, 
                                                      Al6061, 
                                                      "EMC_ADR_TopCap_Log");

// --- 4. Posizionamento ---
new G4PVPlacement(0, G4ThreeVector(0, 0, topCap_z_pos),
                  EMC_ADR_topCap_log, "EMC_ADR_TopCap_Phys",
                  EMC_ADR_outerMother_log, false, 0, true);

ExternalRegion->AddRootLogicalVolume(EMC_ADR_topCap_log);

// ----------------------------------------------------------------------------------
// -------------------- T4Stage20K shield -------------------------
// ----------------------------------------------------------------------------------

// --- 2. Solidi ---
// Tubo Cilindrico Esterno
G4Tubs* T4Stage20KTube_solid = new G4Tubs("T4Stage20KTube_Solid", T4Stage20K_Rin, T4Stage20K_Rout, 
                                      T4Stage20K_H / 2.0, 0.*deg, 360.*deg);

// Coperchio Superiore
G4Tubs* T4Stage20KTopLid_solid = new G4Tubs("T4Stage20KTopLid_Solid", T4Stage20K_lid_Rin, T4Stage20K_Rout, 
                                        T4Stage20K_lid_H / 2.0, 0.*deg, 360.*deg);

// Coperchio Inferiore
G4Tubs* T4Stage20KBotLid_solid = new G4Tubs("T4Stage20KBotLid_Solid", 0.0, T4Stage20K_Rout, 
                                        T4Stage20K_lid_H / 2.0, 0.*deg, 360.*deg);

// --- 3. Volumi Logici ---
G4LogicalVolume* T4Stage20KTube_log   = new G4LogicalVolume(T4Stage20KTube_solid, Al6061, "T4Stage20KTube_Log");
G4LogicalVolume* T4Stage20KTopLid_log = new G4LogicalVolume(T4Stage20KTopLid_solid, Al6061, "T4Stage20KTopLid_Log");
G4LogicalVolume* T4Stage20KBotLid_log = new G4LogicalVolume(T4Stage20KBotLid_solid, Al6061, "T4Stage20KBotLid_Log");

// --- 4. Posizionamento ---
new G4PVPlacement(0, G4ThreeVector(0, 0, T4Stage20KTopLid_z), T4Stage20KTopLid_log, 
                  "T4Stage20KTopLid_Phys", cryoMother_log, false, 0, true);

new G4PVPlacement(0, G4ThreeVector(0, 0, T4Stage20KTube_z), T4Stage20KTube_log, 
                  "T4Stage20KTube_Phys", cryoMother_log, false, 0, true);

new G4PVPlacement(0, G4ThreeVector(0, 0, T4Stage20KBotLid_z), T4Stage20KBotLid_log, 
                  "T4Stage20KBotLid_Phys", cryoMother_log, false, 0, true);

// --- 5. Associazione alla Regione Esterna ---
ExternalRegion->AddRootLogicalVolume(T4Stage20KTopLid_log);
ExternalRegion->AddRootLogicalVolume(T4Stage20KTube_log);
ExternalRegion->AddRootLogicalVolume(T4Stage20KBotLid_log);


// ----------------------------------------------------------------------------------
// -------------------- T5Stage50K Shield (Outer Radiation Shield) -------------------------
// ----------------------------------------------------------------------------------

// --- 2. Definizione dei Solidi ---
// Tubo principale
G4Tubs* T5Stage50K_tube_solid = new G4Tubs("T5Stage50K_Tube_Solid", T5Stage50K_tube_Rin, T5Stage50K_tube_Rout, 
                                    T5Stage50K_tube_H / 2.0, 0.*deg, 360.*deg);

G4Tubs* T5Stage50K_topLid_solid = new G4Tubs("T5Stage50K_TopLid_Solid", T5Stage50K_topLid_Rin, T5Stage50K_tube_Rout, 
                                      T5Stage50K_topLid_H / 2.0, 0.*deg, 360.*deg);

G4Tubs* T5Stage50K_botLid_solid = new G4Tubs("T5Stage50K_BotLid_Solid", 0.0, T5Stage50K_tube_Rout, 
                                      T5Stage50K_botLid_H / 2.0, 0.*deg, 360.*deg);

// --- 3. Volumi Logici ---
G4LogicalVolume* T5Stage50K_tube_log   = new G4LogicalVolume(T5Stage50K_tube_solid, Al6061, "T5Stage50K_Tube_Log");
G4LogicalVolume* T5Stage50K_topLid_log = new G4LogicalVolume(T5Stage50K_topLid_solid, Al6061, "T5Stage50K_TopLid_Log");
G4LogicalVolume* T5Stage50K_botLid_log = new G4LogicalVolume(T5Stage50K_botLid_solid, Al6061, "T5Stage50K_BotLid_Log");

// --- 4. Posizionamento ---

new G4PVPlacement(0, G4ThreeVector(0, 0, T5Stage50K_topLid_z), T5Stage50K_topLid_log, 
                  "T5Stage50K_TopLid_Phys", cryoMother_log, false, 0, true);

new G4PVPlacement(0, G4ThreeVector(0, 0, T5Stage50K_tube_z), T5Stage50K_tube_log, 
                  "T5Stage50K_Tube_Phys", cryoMother_log, false, 0, true);

new G4PVPlacement(0, G4ThreeVector(0, 0, T5Stage50K_botLid_z), T5Stage50K_botLid_log, 
                  "T5Stage50K_BotLid_Phys", cryoMother_log, false, 0, true);

// --- 5. Associazione alla Regione Esterna ---
ExternalRegion->AddRootLogicalVolume(T5Stage50K_topLid_log);
ExternalRegion->AddRootLogicalVolume(T5Stage50K_tube_log);
ExternalRegion->AddRootLogicalVolume(T5Stage50K_botLid_log);


// ----------------------------------------------------------------------------------
// -------------------- Alloggiamento Filtri (Dewar Entrance Assembly) -------------------
// ----------------------------------------------------------------------------------

// --- 2. Materiale con Fattore di Riempimento ---
G4double DEA1_density_ratio = 289822.1 / 846248.08;
G4Material* DEA1_mat = new G4Material("DEA1_Material", 
                                        Al6061->GetDensity() * DEA1_density_ratio, 1);
DEA1_mat->AddMaterial(Al6061, 100*perCent);

// --- 3. Definizione del Solido ---
G4Cons* DEA1_solid = new G4Cons("DEA1_Solid",
                                          filter1_Rin, filter1_RoutBot, // Base inferiore
                                          filter1_Rin, filter1_RoutTop, // Base superiore
                                          filter1_H / 2.0,              // Mezza altezza (28 mm)
                                          0.0 * deg, 360.0 * deg);

// --- 4. Volume Logico ---
G4LogicalVolume* DEA1_log = new G4LogicalVolume(DEA1_solid, 
                                                          DEA1_mat, 
                                                          "DEA1_Log");

// --- 5. Posizionamento ---

new G4PVPlacement(0, G4ThreeVector(0, 0, filter1_z_pos),
                  DEA1_log, "DEA1_Phys",
                  cryoMother_log, false, 0, true);

ExternalRegion->AddRootLogicalVolume(DEA1_log);

// ----------------------------------------------------------------------------------
// -------------------- Alloggiamento Filtri 2 (Filter Housing 2) -------------------
// ----------------------------------------------------------------------------------

// --- 2. Definizione del Solido ---
G4Tubs* DEA2_solid = new G4Tubs("DEA2_Solid",
                                          filter2_Rin, filter2_Rout,
                                          filter2_H / 2.0,
                                          0.0 * deg, 360.0 * deg);

// --- 3. Volume Logico ---
// Usiamo lo stesso materiale DEA1_mat
G4LogicalVolume* DEA2_log = new G4LogicalVolume(DEA2_solid, 
                                                          DEA1_mat, 
                                                          "DEA2_Log");

// --- 4. Posizionamento ---
new G4PVPlacement(0, G4ThreeVector(0, 0, filter2_z_pos),
                  DEA2_log, "DEA2_Phys",
                  cryoMother_log, false, 0, true);


// Aggiunta alla regione esterna
ExternalRegion->AddRootLogicalVolume(DEA2_log);



/*
Uso della funzione di costruzione dei filtri:
BuildThermalFilter(name, z_relative, inner_diameter, frame_OD, frame_H, thickness_PI, thickness_Al, mother_log, has_mesh, mesh_pitch,bar_width, mesh_H)
*/


// --- FILTRO THF0  ---
G4double z_THF0_assoluta = 110.0 * mm;
G4double THF0_frame_H = 2.0 * mm;
G4double z_THF0_relativa = lastNbTube_z_center + lastNbTube_H / 2.0 + THF0_frame_H / 2.0;
    (void)z_THF0_assoluta; (void)z_THF0_relativa;
BuildThermalFilter("THF0", z_THF0_relativa, 50.0 * mm, lastNbTube_Rout, THF0_frame_H, 60.0 * nm, 30.0 * nm, Nb_Assembly_log, InnerRegion, false, 0, 0, 0);

// --- FILTRO THF4  ---

G4double z_THF4_assoluta = 145.0 * mm;
G4double THF4_frame_H = 2.0 * mm;
//G4double z_THF4_relativa = fpaNeck2_H / 2.0 + fpaNeck2_z_rel + 65 * mm + THF4_frame_H / 2.0;
G4double z_THF4_relativa = topCap_upper_surface + THF4_frame_H / 2.0;

//G4cout << G4endl << G4endl << "THF4: z_THF4_relativa = " << z_THF4_relativa / mm << " mm" << G4endl << G4endl;


BuildThermalFilter("THF4", z_THF4_relativa, 80.0 * mm, fpaNeck_Rout + 2 * mm, THF4_frame_H, 60.0 * nm, 30.0 * nm, EMC_ADR_outerMother_log, InnerRegion, true, 4 * mm, 40 * um, 80 * um);
    (void)z_THF4_assoluta;

// --- FILTRO THF50  ---
//(name, z_relative, inner_diameter, frame_OD, frame_H, thickness_PI, thickness_Al, mother_log, has_mesh, mesh_pitch,bar_width, mesh_H)
G4double z_THF50_assoluta = 260.0 * mm;
    (void)z_THF50_assoluta;
G4double THF50_frame_H = 2.0 * mm;
G4double z_THF50_relativa =  T5Stage50K_topLid_z  - T5Stage50K_topLid_H / 2.0 -  THF50_frame_H / 2.0;
BuildThermalFilter("THF50", z_THF50_relativa, 110.0 * mm, 110.0 * mm + 2 * mm, THF50_frame_H, 60.0 * nm, 30.0 * nm, cryoMother_log, InnerRegion, true, 5 * mm, 50 * um, 100 * um);

// --- FILTRO E-THF  ---
//(name, z_relative, inner_diameter, frame_OD, frame_H, thickness_PI, thickness_Al, mother_log, has_mesh, mesh_pitch,bar_width, mesh_H)
G4double z_ETHF_assoluta = 630.0 * mm; //dovrebbe essere ad altezza della vg1
G4double ETHF_frame_H = 2.0 * mm;
BuildThermalFilter("ETHF", z_ETHF_assoluta, 250.0 * mm, 125.0 * mm + 10 * mm, ETHF_frame_H, 150.0 * nm, 30.0 * nm, WorldLogVol, InnerRegion, true, 5 * mm, 50 * um, 100 * um);





    // ====================================================================
    // COSTRUZIONE DELLE V-GROOVE
    // ====================================================================
    // Parametri: name, floor_X, floor_Y, hole_X, hole_Y, wall_H, bottom_X, bottom_Y, top_X, top_Y, z_pos, mother, region
    // Ciascuna VG ha internamente la struttura sandwich a 3 strati (Skin-Core-Skin).
    

//G4double z_base_VG1 = 250.0 * mm; 
G4double z_base_VG1 = z_ETHF_assoluta;

G4double v_gap      = - 100.0 * mm;  //

// --- VG1 (170K) ---
BuildVGrooveStage("VG1_170K", 
                  1.877*m, 2.379*m,   // floor_X (corto), floor_Y (lungo)
                  400*mm,            // Diametro del foro circolare
                  0.0 * mm,           // Spostamento del foro lungo X
                  2.706*m,            // wall_H (lunghezza pannello)
                  2.379*m, 1.200*m,   // bottom_Y (lato lungo di base), top_Y (sommità stretta)
                  z_base_VG1, 
                  WorldLogVol, ExternalRegion);

// --- VG2 (90K) ---
BuildVGrooveStage("VG2_90K", 
                  1.677*m, 2.179*m,   // Scalato di 100 mm per lato
                  370*mm, 
                    0.0 * mm,           // Spostamento del foro lungo X
                  2.506*m,            //
                  2.179*m, 1.100*m,   // Connesso al lato lungo Y di VG2
                  z_base_VG1 + v_gap, 
                  WorldLogVol, ExternalRegion);

// --- VG3 (50K) ---
BuildVGrooveStage("VG3_50K", 
                  1.477*m, 1.979*m,   //
                  340*mm, 
                  0.0 * mm,           // Spostamento del foro lungo X
                  2.306*m, 
                  1.979*m, 1.000*m,   // Connesso al lato lungo Y di VG3
                  z_base_VG1 + 2.0*v_gap, 
                  WorldLogVol, ExternalRegion);






// ----------------------------------------------------------------------------------
// -------------------- X-IFU Filter Wheel (NewAthena E. Bozzo) ------------------
// ----------------------------------------------------------------------------------


// --- 1. Mappatura Posizioni (Framework 5 posizioni NewAthena) ---
// Imposta qui l'indice desiderato (da 0 a 4) per ruotare la ruota nel punto (0,0):
// 0 = Open
// 1 = Closed (5 mm Molibdeno + SD)
// 2 = OBF Thick 
// 3 = Thick Filter (Berillio)
G4int activePosition = 2; // 

// --- 2. Parametri Geometrici ---
G4int nPositions = 5;                                     
G4double FW_Aperture_R   = (160.0 * mm) / 2.0;             // Apertura netta di 160 mm 
G4double FW_Rout         = 260.0 * mm;                     // Raggio esterno stimato della ruota
G4double FW_Rin          = 25.0 * mm;                      // Raggio del perno centrale
G4double FW_H            = 12.0 * mm;                      // Spessore della ruota
G4double FW_Center_Dist  = 155.0 * mm;                     // Distanza dei centri dei filtri dal perno

G4Tubs* FW_Envelope_solid = new G4Tubs("FW_Envelope_Solid", FW_Rin, FW_Rout, FW_H / 2.0, 0.0*deg, 360.0*deg);
G4LogicalVolume* FW_Envelope_log = new G4LogicalVolume(FW_Envelope_solid, G4_Galactic, "FW_Envelope_Log");

// --- 3. Costruzione del Solido Base Monolitico (Alluminio) ---
G4Tubs* FW_disk = new G4Tubs("FW_Disk_Solid", FW_Rin, FW_Rout, FW_H / 2.0, 0.0*deg, 360.0*deg);
G4VSolid* FW_final = FW_disk;

// --- 4. Sottrazione Booleana dei Pozzetti dei Filtri ---
// Distribuiamo i fori sui 5 slot a intervalli di 72 gradi (360 / 5)
for (G4int i = 0; i < nPositions; i++) {
    
    // Lo slot 4 lo teniamo come posizione "CLOSED": la ruota resta piena
    if (i == 4) continue; 
    
    G4double angle = i * (360.0 / nPositions) * deg;
    G4ThreeVector hole_pos(FW_Center_Dist, 0.0, 0.0);
    hole_pos.rotateZ(angle);
    
    // Foro singolo nominale per l'alluminio
    G4Tubs* hole = new G4Tubs("Hole_Solid", 0.0, FW_Aperture_R, FW_H, 0.0*deg, 360.0*deg);
    FW_final = new G4SubtractionSolid("FW_Solid", FW_final, hole, 0, hole_pos);
}

// --- 5. Volume Logico della Filter Wheel (Monoblocco Al6061) ---
G4LogicalVolume* CMM_FilterWheel_log = new G4LogicalVolume(FW_final, Al6061, "CMM_FilterWheel_Log");
new G4PVPlacement(0, G4ThreeVector(0, 0, 0), CMM_FilterWheel_log, "CMM_FilterWheel_Phys", FW_Envelope_log, false, 0, true);

// ==================================================================================
// --------------- POPOLAMENTO DEI FILTRI COME VOLUMI FIGLI --------------------
// ==================================================================================

G4LogicalVolume* sd_log = nullptr;  

for (G4int i = 0; i < nPositions; i++) {
    if (i == 4) continue;

    // Calcolo della posizione del centro del pozzetto i-esimo nel sistema locale della ruota
    G4double angle = i * (360.0 / nPositions) * deg;
    G4ThreeVector filter_pos(FW_Center_Dist, 0.0, 0.0);
    filter_pos.rotateZ(angle);

    if (i == 0) {
        // SLOT 0: OPEN -> Nessun volume inserito, passa il vuoto del World
    }
    else if (i == 1) {
        // SLOT 1: POSIZIONE CHIUSA (5 mm Molibdeno + Sensitive Detector)
        G4double t_mo = 5.0 * mm; 
        G4double t_sd = 0.1 * mm; // Sottile strato di vuoto per la sensitività (SD)

        // Blocco di Molibdeno
        G4Tubs* mo_solid = new G4Tubs("Closed_Mo_Solid", 0.0, FW_Aperture_R, t_mo / 2.0, 0*deg, 360*deg);
        G4LogicalVolume* mo_log = new G4LogicalVolume(mo_solid, Mo, "Closed_Mo_Log");
        // Posizionato al centro dello spessore Z (o leggermente spostato se necessario)
        new G4PVPlacement(0, filter_pos + G4ThreeVector(0, 0, 0), mo_log, "Closed_Mo_Phys", FW_Envelope_log, false, 0, true);

        // Superficie di rilevazione (Sensitive Detector) posta subito SOTTO il molibdeno (Z negativo)
        G4Tubs* sd_solid = new G4Tubs("Mo_SD_Solid", 0.0, FW_Aperture_R, t_sd / 2.0, 0*deg, 360*deg);
        sd_log = new G4LogicalVolume(sd_solid, G4_Galactic, "FW_SD_Log");
        
        // Assegnazione del Sensitive Detector richiesto
        //sd_log->SetSensitiveDetector(DummySystemSD);
        
        // Posizionamento del SD a filo sotto il blocco di Molibdeno
        G4double z_offset_sd = -(t_mo / 2.0) - (t_sd / 2.0); 
        new G4PVPlacement(0, filter_pos + G4ThreeVector(0, 0, z_offset_sd), sd_log, "Mo_SD_Phys", FW_Envelope_log, false, 0, true);
    }
    else if (i == 2) {
        // SLOT 2: OBF THICK (Filtro Spesso)
        G4double t_poly = 150.0 * nm; 
        G4double t_al   = 70.0 * nm; 

        // Membrana di Poliimmide
        G4Tubs* thick_poly_solid = new G4Tubs("OBF_Thick_Poly_Solid", 0.0, FW_Aperture_R, t_poly / 2.0, 0*deg, 360*deg);
        G4LogicalVolume* thick_poly_log = new G4LogicalVolume(thick_poly_solid, Kapton, "OBF_Thick_Poly_Log");
        new G4PVPlacement(0, filter_pos + G4ThreeVector(0, 0, -t_poly / 2.0), thick_poly_log, "OBF_Thick_Poly_Phys", FW_Envelope_log, false, 0, true);

        // Rivestimento in Alluminio
        G4Tubs* thick_al_solid = new G4Tubs("OBF_Thick_Al_Solid", 0.0, FW_Aperture_R, t_al / 2.0, 0*deg, 360*deg);
        G4LogicalVolume* thick_al_log = new G4LogicalVolume(thick_al_solid, Al6061, "OBF_Thick_Al_Log");
        new G4PVPlacement(0, filter_pos + G4ThreeVector(0, 0, t_al / 2.0), thick_al_log, "OBF_Thick_Al_Phys", FW_Envelope_log, false, 0, true);
    }
    else if (i == 3) {
        // SLOT 3: THICK FILTER (Berillio) 
        G4double t_be = 100.0 * um; 
        
        G4Tubs* be_solid = new G4Tubs("Thick_Be_Solid", 0.0, FW_Aperture_R, t_be / 2.0, 0*deg, 360*deg);
        G4LogicalVolume* be_log = new G4LogicalVolume(be_solid, Be, "Thick_Be_Log");
        
        new G4PVPlacement(0, filter_pos, be_log, "Thick_Be_Phys", FW_Envelope_log, false, 0, true);
    }
}

// --- 6. Rotazione e Posizionamento della Filter Wheel ---

G4double active_angle = activePosition * (360.0 / nPositions) * deg;
G4RotationMatrix* FW_rot = new G4RotationMatrix();
FW_rot->rotateZ(active_angle); // Orientamento orario corretto

G4double filterWheel_z_rel = z_base_VG1 + 20.0/2.0 * mm + FW_H / 2.0 + 300 * mm; 

// Posizioniamo l'intero blocco (Ruota + Filtri interni) nel World
new G4PVPlacement(FW_rot, 
                  G4ThreeVector(-FW_Center_Dist, 0, filterWheel_z_rel), 
                  FW_Envelope_log, 
                  "FW_Envelope_Phys", 
                  WorldLogVol, 
                  false, 
                  0, 
                  true);

// --- 7. Assegnazione alla Regione di Competenza ---
ExternalRegion->AddRootLogicalVolume(CMM_FilterWheel_log);




// ==================================================================================
// ---  PLC FLOOR (300K) ---
// ==================================================================================
G4double PLC_Thickness = 80.0 * mm;
G4double PLC_Floor_X   = 1.2 * m; // Ingombro X indicativo del piano di base
G4double PLC_Floor_Y   = 1.2 * m; // Ingombro Y indicativo del piano di base
G4double PLC_Hole_R    = 110.0 * mm;  // Apertura per il passaggio del fascio cono (zona CAS/MXS)

G4Box* plc_floor_outer = new G4Box("PLC_Floor_Outer", PLC_Floor_X / 2.0, PLC_Floor_Y / 2.0, PLC_Thickness / 2.0);
G4Tubs* plc_floor_hole = new G4Tubs("PLC_Floor_Hole", 0.0, PLC_Hole_R, PLC_Thickness, 0*deg, 360*deg);
// Sottraiamo il foro centrale al pavimento per far passare il cono di luce
G4SubtractionSolid* plc_floor_solid = new G4SubtractionSolid("PLC_Floor_Solid", plc_floor_outer, plc_floor_hole, 0, G4ThreeVector(0,0,0));

G4LogicalVolume* PLC_Floor_log = new G4LogicalVolume(plc_floor_solid, Al6061, "PLC_Floor_Log");

// quota Z del centro del PLC Floor
G4double plc_floor_z_rel = filterWheel_z_rel - FW_H/2.0 - (PLC_Thickness / 2.0);

// Posizionamento del PLC Floor nel World
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, plc_floor_z_rel), 
                  PLC_Floor_log, 
                  "PLC_Floor_Phys", 
                  WorldLogVol, 
                  false, 
                  0, 
                  true);

ExternalRegion->AddRootLogicalVolume(PLC_Floor_log);

// ----------------------------------------------------------------------------------
// -------------------- Satellite ------------------
// ----------------------------------------------------------------------------------

// --- 1. Dimensioni e Spessori ---
G4double Sat_Thickness    = 0.5 * cm;          // Spessore  parete (5 mm)

G4double Sat_Outer_Radius = 1.0 * m;        // 
G4double Sat_Inner_Radius = Sat_Outer_Radius - Sat_Thickness; 

G4double Sat_Total_Height = 60.0 * cm;        // Lunghezza totale (asse Z)

// Scomposizione delle altezze per i sotto-solidi
G4double wall_height      = Sat_Total_Height - Sat_Thickness; 
G4double wall_half_height = wall_height / 2.0;
G4double lid_half_height  = Sat_Thickness / 2.0; 

// --- 2. Creazione dei Solidi Componenti ---
// La parete laterale
G4Tubs* sat_wall_solid = new G4Tubs("Sat_Wall_Solid", 
                                    Sat_Inner_Radius, Sat_Outer_Radius, 
                                    wall_half_height, 
                                    0*deg, 360*deg);

// Il tappo di chiusura sul fondo (disco pieno).  In teoria sarebbero le ottiche
G4Tubs* sat_lid_solid = new G4Tubs("Sat_Lid_Solid", 
                                   0.0, Sat_Outer_Radius, 
                                   lid_half_height, 
                                   0*deg, 360*deg);

// --- 3. Unione dei Solidi --
G4ThreeVector lid_offset(0, 0, wall_half_height + lid_half_height);

G4UnionSolid* sat_solid = new G4UnionSolid("Satellite_Solid", 
                                                   sat_wall_solid, 
                                                   sat_lid_solid, 
                                                   0, lid_offset);

// --- 4. Volume Logico ---
G4LogicalVolume* Sat_log = new G4LogicalVolume(sat_solid, Al6061, "Satellite_Log");

//G4double sat_z_start = plc_floor_z_rel + (PLC_Thickness / 2.0) + 10.0 * mm; 
//G4double sat_z_pos = sat_z_start + wall_half_height;
G4double sat_z_pos = z_base_VG1 + wall_half_height + 25 * mm; // Posizionamento dopo la VG1

// --- 6. Posizionamento Fisico nel World ---
new G4PVPlacement(0, 
                  G4ThreeVector(0, 0, sat_z_pos), 
                  Sat_log, 
                  "Satellite_Phys", 
                  WorldLogVol, 
                  false, 
                  0, 
                  true); // Overlap check abilitato

ExternalRegion->AddRootLogicalVolume(Sat_log);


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
  squid_log->SetSensitiveDetector(DummySystemSD); // superfici registrazione particelle
  si_log->SetSensitiveDetector(DummySystemSD);    // superfici registrazione particelle
  nb1_log->SetSensitiveDetector(DummySystemSD);   // superfici registrazione particelle
  nb2_log->SetSensitiveDetector(DummySystemSD);   // superfici registrazione particelle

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
