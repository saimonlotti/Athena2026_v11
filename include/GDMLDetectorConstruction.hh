#ifndef GDMLDetectorConstruction_h
#define GDMLDetectorConstruction_h

#include "G4VUserDetectorConstruction.hh"

#include <filesystem>

class G4LogicalVolume;
class G4VPhysicalVolume;
class G4UserLimits;

/// Detector construction for loading GDML geometry

class GDMLDetectorConstruction : public G4VUserDetectorConstruction
{

  public: 
    explicit GDMLDetectorConstruction(const std::filesystem::path& coordinatesFallbackDirectory);
    ~GDMLDetectorConstruction();

    virtual G4VPhysicalVolume *Construct();  
    
    //virtual void ConstructSDandField();
    void SetMaxStep (G4double );

  private:
    std::filesystem::path fCoordinatesFallbackDirectory;

    //const G4GDMLParser& fParser;

    //Confinement shells volumes
    G4LogicalVolume* logicVShell0;
    G4LogicalVolume* logicVShell10;
    G4LogicalVolume* logicVShell20;
    G4LogicalVolume* logicVShell30;
    G4LogicalVolume* logicVShell40;
    G4LogicalVolume* logicVShell50;
    G4LogicalVolume* logicVShell60;
    G4LogicalVolume* logicVShell70;
    G4LogicalVolume* logicVShell80;
    G4LogicalVolume* logicVShell90;
    //G4LogicalVolume* logicVShellGlobal;
    //Concrete Slabs
    G4LogicalVolume* logicConcreteFloor;
    //DummySystem Tracking Sensitive Detector
    G4LogicalVolume* logicDummySystem;
    G4LogicalVolume* logicDummySystemLeadSide;
    G4LogicalVolume* logicDummySystemLeadTop;
    G4LogicalVolume* logicDummySystemLeadBottom;
    G4LogicalVolume* logicDSConcreteDome;


    G4LogicalVolume* Gshield_log;
    G4LogicalVolume* Gshield2_log;

    G4LogicalVolume* Xifu_log;
   

    G4LogicalVolume* Tube50K_log;
    G4LogicalVolume* Tube50KBase_log;
    G4LogicalVolume* Tube50KCover_log;
    G4LogicalVolume* Tube20K_log;
    G4LogicalVolume* Tube20KBase_log;
    G4LogicalVolume* Tube20KCover_log;
    G4LogicalVolume* Tube4K_log;
    G4LogicalVolume* CoverPiece1_log;
    G4LogicalVolume* CoverPiece2_log;
    G4LogicalVolume* CoverPiece3_log;
    G4LogicalVolume* Baseplate1_log;
    G4LogicalVolume* Baseplate2_log;
    G4LogicalVolume* Baseplate3_log;
    G4LogicalVolume* Rev02Baseplate1_log;
    G4LogicalVolume* Rev02Baseplate2_log;
    G4LogicalVolume* Baffle50K1_log;
    G4LogicalVolume* Baffle50K2_log;
    G4LogicalVolume* NbShield1_log;
    G4LogicalVolume* NbShield2_log;
    G4LogicalVolume* FilterFlange_log;
    G4LogicalVolume* FilterHolder_log;
    G4LogicalVolume* PEEKLowShield1_log;
    G4LogicalVolume* PEEKLowShield2_log;
    G4LogicalVolume* PEEKLowShield3_log;
    G4LogicalVolume* PEEK_log;
    
    //Confinement shell volumes
    G4VPhysicalVolume* physVShell0;
    G4VPhysicalVolume* physVShell10;
    G4VPhysicalVolume* physVShell20;
    G4VPhysicalVolume* physVShell30;
    G4VPhysicalVolume* physVShell40;
    G4VPhysicalVolume* physVShell50;
    G4VPhysicalVolume* physVShell60;
    G4VPhysicalVolume* physVShell70;
    G4VPhysicalVolume* physVShell80;
    G4VPhysicalVolume* physVShell90;
    //G4VPhysicalVolume* physVShellGlobal;
    //Concrete Slabs
    G4VPhysicalVolume* physConcreteFloor;
    //DummySystem Tracking Sensitive Detector
    G4VPhysicalVolume* physDummySystem;
    G4VPhysicalVolume* physDummySystemLeadSide;
    G4VPhysicalVolume* physDummySystemLeadTop;
    G4VPhysicalVolume* physDummySystemLeadBottom;
    G4VPhysicalVolume* physDSConcreteDome;
   
   
    G4VPhysicalVolume*     Xifu_phys;
    
    
    G4UserLimits*      fStepLimitPolyfilta;       // pointer to user step limits
    G4UserLimits*      fStepLimitAlfilta;       // pointer to user step limits
    G4UserLimits*      fStepLimitmembrane;     

    // Logical volumes
    
    G4LogicalVolume* WorldLogVol;
    G4LogicalVolume* XIFU_log;
    G4LogicalVolume* XIFU_log2;
    G4LogicalVolume* pxl_log;
    G4LogicalVolume* pxl_log2;
    G4LogicalVolume* ACDpxl_log;
    G4LogicalVolume* inACDpxl_log;
    G4LogicalVolume* gridpiece_log;
    G4LogicalVolume* grid2piece_log;
    G4LogicalVolume* grid_log;
    G4LogicalVolume* grid2_log;
    G4LogicalVolume* SuppMembrane_log;
    G4LogicalVolume* wafer_log;
    G4LogicalVolume* wafer2_log;
    G4LogicalVolume* ACDsupp_log;
    G4LogicalVolume* ACplate_log;
    G4LogicalVolume* cagecolumn_log;
    G4LogicalVolume* emptycagecolumn_log;
    G4LogicalVolume* cagewall_log;
    G4LogicalVolume* minicagewall_log;
    G4LogicalVolume* extcagewall_log;
    G4LogicalVolume* extboard_log;
    G4LogicalVolume* ONE_log;
    G4LogicalVolume* TWO_log;
    G4LogicalVolume* THREE_log;
    G4LogicalVolume*   BottomCyl_log;
    G4LogicalVolume*   BottomPlate_log;
    G4LogicalVolume*   Bottom_log;
    G4LogicalVolume*   Side_log;
    G4LogicalVolume*   Top_log;
    G4LogicalVolume*   Funnel_log;
    G4LogicalVolume*   Ring_log;
    G4LogicalVolume*   cinquantamKshield_botcyl_log;
    G4LogicalVolume*   cinquantamKshield_botplate_log;
    G4LogicalVolume*   cinquantamKshield_side_log;
    G4LogicalVolume*   cinquantamKshield_topplate_log;
    G4LogicalVolume*   cinquantamKshield_topcyl_log;
    G4LogicalVolume*   cinquantamKshield_topcyl2_log;
    G4LogicalVolume*   trecentomKbotPlate_log;
    G4LogicalVolume*   trecentomKside_log;
    G4LogicalVolume*   trecentomKtopPlate_log;
    G4LogicalVolume*   trecentomKshield_topcyl_log;
    G4LogicalVolume*   twoKplate_log;
    G4LogicalVolume*   twoKUPplate_log;
    G4LogicalVolume*   twoKside_log;
    G4LogicalVolume*   subKcooler_log;
    G4LogicalVolume*   fourKbotPlate_log;
    G4LogicalVolume*   fourKtopPlate_log;
    G4LogicalVolume*   fourKside_log;
    G4LogicalVolume*   trentaKbotPlate_log;
    G4LogicalVolume*   trentaKbotCone_log;
    G4LogicalVolume*   trentaKtopCone_log;
    G4LogicalVolume*   trentaKside_log;
    G4LogicalVolume*   trentaKMLIbotPlate_log;
    G4LogicalVolume*   trentaKMLIbotCone_log;
    G4LogicalVolume*   trentaKMLItopCone_log;
    G4LogicalVolume*   trentaKMLIside_log;
    G4LogicalVolume*   centoKbotPlate_log;
    G4LogicalVolume*   centoKbotCone_log;
    G4LogicalVolume*   centoKtopCone_log;
    G4LogicalVolume*   centoKside_log;
    G4LogicalVolume*   centoKMLIbotPlate_log;
    G4LogicalVolume*   centoKMLIbotCone_log;
    G4LogicalVolume*   centoKMLItopCone_log;
    G4LogicalVolume*   centoKMLIside_log;
    G4LogicalVolume*   TreCentoKbotPlate_log;
    G4LogicalVolume*   TreCentoKbotCone_log;
    G4LogicalVolume*   TreCentoKbotSide_log;
    G4LogicalVolume*   TreCentoKmidSide_log;
    G4LogicalVolume*   TreCentoKtopSide_log;
    G4LogicalVolume*   TreCentoKtopCone_log;
    G4LogicalVolume*   TreCentoKcover_log;
    G4LogicalVolume*   eBox1_log;
    G4LogicalVolume*   eBox2_log;
    G4LogicalVolume*   eBox3_log;
    G4LogicalVolume*   leg_log;
     G4LogicalVolume*   C1_log;
     G4LogicalVolume*   C2_log;
     G4LogicalVolume*   C3_log;
     G4LogicalVolume*   C4_log;
     G4LogicalVolume*   AC300K_log;
     G4LogicalVolume*   AC300KIC_log;
     G4LogicalVolume*   AC100K_log;
     G4LogicalVolume*   AC100KIC_log;
     G4LogicalVolume*   AC30K_log;
     G4LogicalVolume*   AC30KIC_log;
     G4LogicalVolume*   AC30Kdisk_log;
     G4LogicalVolume*   AC30KdiskC_log;
     G4LogicalVolume*   Alfilter_log;
     G4LogicalVolume*   Polyfilter_log;
     G4LogicalVolume*   mesh_log;
     G4LogicalVolume*   meshpiece_log;
     G4LogicalVolume*   Aumesh_log;
     G4LogicalVolume*   Aumeshpiece_log;
     G4LogicalVolume*   Alfilter2_log;
     G4LogicalVolume*   Polyfilter2_log;
     G4LogicalVolume*   mesh2_log;
     G4LogicalVolume*   mesh2piece_log;
     G4LogicalVolume*   Aumesh2_log;
     G4LogicalVolume*   Aumesh2piece_log;
     G4LogicalVolume*   Alfilter3_log;
     G4LogicalVolume*   Polyfilter3_log;
     G4LogicalVolume*   mesh3_log;
     G4LogicalVolume*   Aumesh3_log;
     G4LogicalVolume*   Alfilter4_log;
     G4LogicalVolume*   Polyfilter4_log;
     G4LogicalVolume*   mesh4_log;
     G4LogicalVolume*   Aumesh4_log;
     G4LogicalVolume*   Alfilter5_log;
     G4LogicalVolume*   Polyfilter5_log;
     G4LogicalVolume*   mesh5_log;
     G4LogicalVolume*   Aumesh5_log;
     G4LogicalVolume*   sphere1_log;
     G4LogicalVolume*   filter5carrier_log;
     G4LogicalVolume*   filter5carrierCoating_log;
     G4LogicalVolume*   filter4carrier_log;
     G4LogicalVolume*   filter4carrierCoating_log;
     G4LogicalVolume*   filter3carrier_log;
     G4LogicalVolume*   filter3carrierCoating_log;
     G4LogicalVolume*   filter2carrier_log;
     G4LogicalVolume*   filter2carrierCoating_log;
     G4LogicalVolume*   filtercarrier_log;
     G4LogicalVolume*   filtercarrierCoating_log;
     G4LogicalVolume*   BSC_log;
     G4LogicalVolume*   PEEKShield_log;
     G4LogicalVolume*   AuShield_log;
     G4LogicalVolume*   PEEKSideCoating_log;
     G4LogicalVolume*   AuSideCoating_log;
    
    // Helper to build complex materials (moved out of Construct for readability)
    void BuildMaterials();


    // Physical volumes

    G4VPhysicalVolume* WorldVol_phys;
    G4VPhysicalVolume* XIFU_phys;
    G4VPhysicalVolume* XIFU_phys2;
    G4VPhysicalVolume* ACDpxl_phys;
    G4VPhysicalVolume* inACDpxl_phys;
    G4VPhysicalVolume* grid_phys;
    G4VPhysicalVolume* grid2_phys;
    G4VPhysicalVolume* SuppMembrane_phys;
    G4VPhysicalVolume* wafer_phys;
    G4VPhysicalVolume* wafer2_phys;
    G4VPhysicalVolume* ACDsupp_phys;
    G4VPhysicalVolume* ACplate_phys;
    G4VPhysicalVolume* cagecolumn_phys;
    G4VPhysicalVolume* cagecolumn2_phys;
    G4VPhysicalVolume* cagecolumn3_phys;
    G4VPhysicalVolume* cagecolumn4_phys;
    G4VPhysicalVolume* cagecolumn5_phys;
    G4VPhysicalVolume* cagecolumn6_phys;
    G4VPhysicalVolume* emptycagecolumn_phys;
    G4VPhysicalVolume* emptycagecolumn2_phys;
    G4VPhysicalVolume* emptycagecolumn3_phys;
    G4VPhysicalVolume* cagewall_phys;
    G4VPhysicalVolume* cagewall2_phys;
    G4VPhysicalVolume* cagewall3_phys;
    G4VPhysicalVolume* cagewall4_phys;
    G4VPhysicalVolume* cagewall5_phys;
    G4VPhysicalVolume* cagewall6_phys;
    G4VPhysicalVolume* minicagewall_phys;
    G4VPhysicalVolume* minicagewall2_phys;
    G4VPhysicalVolume* minicagewall3_phys;
    G4VPhysicalVolume* extcagewall_phys;
    G4VPhysicalVolume* extcagewall2_phys;
    G4VPhysicalVolume* extboard_phys;
    G4VPhysicalVolume* extboard2_phys;
    G4VPhysicalVolume* ONE_phys;
    G4VPhysicalVolume* TWO_phys;
    G4VPhysicalVolume* THREE_phys;
    G4VPhysicalVolume*   BottomCyl_phys;
    G4VPhysicalVolume*   BottomPlate_phys;
    G4VPhysicalVolume*   Bottom_phys;
    G4VPhysicalVolume*   Side_phys;
    G4VPhysicalVolume*   Top_phys;
    G4VPhysicalVolume*   Funnel_phys;
    G4VPhysicalVolume*   Ring_phys;
    G4VPhysicalVolume*   cinquantamKshield_botcyl_phys;
    G4VPhysicalVolume*   cinquantamKshield_botplate_phys;
    G4VPhysicalVolume*   cinquantamKshield_side_phys;
    G4VPhysicalVolume*   cinquantamKshield_topplate_phys;
    G4VPhysicalVolume*   cinquantamKshield_topcyl_phys;
    G4VPhysicalVolume*   cinquantamKshield_topcyl2_phys;
    G4VPhysicalVolume*   trecentomKbotPlate_phys;
    G4VPhysicalVolume*   trecentomKside_phys;
    G4VPhysicalVolume*   trecentomKtopPlate_phys;
    G4VPhysicalVolume*   trecentomKshield_topcyl_phys;
    G4VPhysicalVolume*   twoKplate_phys;
    G4VPhysicalVolume*   twoKUPplate_phys;
    G4VPhysicalVolume*   twoKside_phys;
    G4VPhysicalVolume*   subKcooler_phys;
    G4VPhysicalVolume*   fourKbotPlate_phys;
    G4VPhysicalVolume*   fourKtopPlate_phys;
    G4VPhysicalVolume*   fourKside_phys;
    G4VPhysicalVolume*   trentaKbotPlate_phys;
    G4VPhysicalVolume*   trentaKbotCone_phys;
    G4VPhysicalVolume*   trentaKtopCone_phys;
    G4VPhysicalVolume*   trentaKside_phys;
    G4VPhysicalVolume*   trentaKMLIbotPlate_phys;
    G4VPhysicalVolume*   trentaKMLIbotCone_phys;
    G4VPhysicalVolume*   trentaKMLItopCone_phys;
    G4VPhysicalVolume*   trentaKMLIside_phys;
    G4VPhysicalVolume*   centoKbotPlate_phys;
    G4VPhysicalVolume*   centoKbotCone_phys;
    G4VPhysicalVolume*   centoKtopCone_phys;
    G4VPhysicalVolume*   centoKside_phys;
    G4VPhysicalVolume*   centoKMLIbotPlate_phys;
    G4VPhysicalVolume*   centoKMLIbotCone_phys;
    G4VPhysicalVolume*   centoKMLItopCone_phys;
    G4VPhysicalVolume*   centoKMLIside_phys;
    G4VPhysicalVolume*   TreCentoKbotPlate_phys;
    G4VPhysicalVolume*   TreCentoKbotCone_phys;
    G4VPhysicalVolume*   TreCentoKbotSide_phys;
    G4VPhysicalVolume*   TreCentoKmidSide_phys;
    G4VPhysicalVolume*   TreCentoKtopSide_phys;
    G4VPhysicalVolume*   TreCentoKtopCone_phys;
    G4VPhysicalVolume*   TreCentoKcover_phys;
    G4VPhysicalVolume*   eBox1_phys;
    G4VPhysicalVolume*   eBox2_phys;
    G4VPhysicalVolume*   eBox3_phys;
    G4VPhysicalVolume*   leg_phys;
    G4VPhysicalVolume*   C1_phys;
    G4VPhysicalVolume*   C2_phys;
    G4VPhysicalVolume*   C3_phys;
    G4VPhysicalVolume*   C4_phys;
    G4VPhysicalVolume*   AC300K_phys;
    G4VPhysicalVolume*   AC300KIC_phys;
    G4VPhysicalVolume*   AC100K_phys;
    G4VPhysicalVolume*   AC100KIC_phys;
    G4VPhysicalVolume*   AC30K_phys;
    G4VPhysicalVolume*   AC30KIC_phys;
    G4VPhysicalVolume*   AC30Kdisk_phys;
    G4VPhysicalVolume*   AC30KdiskC_phys;
    G4VPhysicalVolume*   Alfilter_phys;
    G4VPhysicalVolume*   Polyfilter_phys;
    G4VPhysicalVolume*   mesh_phys;
    G4VPhysicalVolume*   Aumesh_phys;
    G4VPhysicalVolume*   Alfilter2_phys;
    G4VPhysicalVolume*   Polyfilter2_phys;
    G4VPhysicalVolume*   mesh2_phys;
    G4VPhysicalVolume*   Aumesh2_phys;
    G4VPhysicalVolume*   Alfilter3_phys;
    G4VPhysicalVolume*   Polyfilter3_phys;
    G4VPhysicalVolume*   mesh3_phys;
    G4VPhysicalVolume*   Aumesh3_phys;
    G4VPhysicalVolume*   Alfilter4_phys;
    G4VPhysicalVolume*   Polyfilter4_phys;
    G4VPhysicalVolume*   mesh4_phys;
    G4VPhysicalVolume*   Aumesh4_phys;
    G4VPhysicalVolume*   Alfilter5_phys;
    G4VPhysicalVolume*   Polyfilter5_phys;
    G4VPhysicalVolume*   mesh5_phys;
    G4VPhysicalVolume*   Aumesh5_phys;
    G4VPhysicalVolume*   sphere1_phys;
    G4VPhysicalVolume*   filter5carrier_phys;
    G4VPhysicalVolume*   filter5carrierCoatingUp_phys;
    G4VPhysicalVolume*   filter5carrierCoatingDown_phys;
    G4VPhysicalVolume*   filter4carrier_phys;
    G4VPhysicalVolume*   filter4carrierCoatingUp_phys;
    G4VPhysicalVolume*   filter4carrierCoatingDown_phys;
    G4VPhysicalVolume*   filter3carrier_phys;
    G4VPhysicalVolume*   filter3carrierCoatingUp_phys;
    G4VPhysicalVolume*   filter3carrierCoatingDown_phys;
    G4VPhysicalVolume*   filter2carrier_phys;
    G4VPhysicalVolume*   filter2carrierCoatingUp_phys;
    G4VPhysicalVolume*   filter2carrierCoatingDown_phys;
    G4VPhysicalVolume*   filtercarrier_phys;
    G4VPhysicalVolume*   filtercarrierCoatingUp_phys;
    G4VPhysicalVolume*   filtercarrierCoatingDown_phys;
    G4VPhysicalVolume*   BSC_phys;
    G4VPhysicalVolume*   Shield_phys;
    G4VPhysicalVolume*   AuShield_phys;
    
    G4VPhysicalVolume*   PEEKSideCoating_phys;
    G4VPhysicalVolume*   AuSideCoating_phys;
    G4VPhysicalVolume*   Gshield_phys;
    G4VPhysicalVolume*   Gshield2_phys;

};

#endif





