//
// ********************************************************************
// * License and Disclaimer                                           *
// *                                                                  *
// * The  Geant4 software  is  copyright of the Copyright Holders  of *
// * the Geant4 Collaboration.  It is provided  under  the terms  and *
// * conditions of the Geant4 Software License,  included in the file *
// * LICENSE and available at  http://cern.ch/geant4/license .  These *
// * include a list of copyright holders.                             *
// *                                                                  *
// * Neither the authors of this software system, nor their employing *
// * institutes,nor the agencies providing financial support for this *
// * work  make  any representation or  warranty, express or implied, *
// * regarding  this  software system or assume any liability for its *
// * use.  Please see the license in the file  LICENSE  and URL above *
// * for the full disclaimer and the limitation of liability.         *
// *                                                                  *
// * This  code  implementation is the result of  the  scientific and *
// * technical work of the GEANT4 collaboration.                      *
// * By using,  copying,  modifying or  distributing the software (or *
// * any work based  on the software)  you  agree  to acknowledge its *
// * use  in  resulting  scientific  publications,  and indicate your *
// * acceptance of all terms of the Geant4 Software license.          *
// ********************************************************************
//
/// \file hadronic/Hadr01/src/PhysicsList.cc
/// \brief Implementation of the PhysicsList class
//
//
// $Id: PhysicsList.cc 70761 2013-06-05 12:30:51Z gcosmo $
//
/////////////////////////////////////////////////////////////////////////
//
// PhysicsList
//
// Created: 31.04.2006 V.Ivanchenko
//
// Modified:
// 04.06.2006 Adoptation of Hadr01 (V.Ivanchenko)
// 26.04.2007 Physics according to 8.3 Physics List (V.Ivanchenko)
// 16.10.2012 Renamed used classes (A.Ribon)
//
////////////////////////////////////////////////////////////////////////
// 
#include "G4VUserPhysicsList.hh"
#include "PhysicsList.hh"
#include "PhysicsListMessenger.hh"
//#include "PhysListEmStandard.hh"

#include "G4RadioactiveDecayPhysics.hh"
#include "G4DecayPhysics.hh"
#include "G4EmStandardPhysics.hh"
#include "G4EmStandardPhysics_option1.hh"
#include "G4EmStandardPhysics_option2.hh"
#include "G4EmStandardPhysics_option3.hh"
#include "G4EmStandardPhysics_option4.hh"
#include "G4EmStandardPhysicsSS.hh"

#include "G4EmStandardPhysics_SpacePhysics.hh"
#include "G4EmLivermorePhysics.hh"
#include "G4EmPenelopePhysics.hh"
#include "G4HadronElasticPhysics.hh"
#include "G4HadronElasticPhysicsXS.hh"
#include "G4HadronElasticPhysicsHP.hh"
#include "G4ChargeExchangePhysics.hh"
#include "G4NeutronTrackingCut.hh"
#include "G4NeutronCrossSectionXS.hh"
#include "G4StoppingPhysics.hh"
#include "G4IonBinaryCascadePhysics.hh"
#include "G4IonPhysics.hh"
#include "G4EmExtraPhysics.hh"
#include "G4EmProcessOptions.hh"

#include "G4HadronPhysicsFTFP_BERT.hh"
#include "G4HadronPhysicsFTFP_BERT_HP.hh"
#include "G4HadronPhysicsFTF_BIC.hh"
#include "G4HadronInelasticQBBC.hh"
#include "G4HadronPhysicsQGSP_BERT.hh"
#include "G4HadronPhysicsQGSP_BERT_HP.hh"
#include "G4HadronPhysicsQGSP_BIC.hh"
#include "G4HadronPhysicsQGSP_BIC_HP.hh"
#include "G4HadronPhysicsQGSP_FTFP_BERT.hh"
#include "G4HadronPhysicsQGS_BIC.hh"

#include "G4LossTableManager.hh"

#include "G4ProcessManager.hh"
#include "G4ParticleTypes.hh"
#include "G4ParticleTable.hh"
#include "G4Gamma.hh"
#include "G4Electron.hh"
#include "G4Positron.hh"
#include "G4Proton.hh"

#include "G4Region.hh"
#include "G4RegionStore.hh"
#include "G4SystemOfUnits.hh"
#include "G4PhysicalConstants.hh"


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo.....

PhysicsList::PhysicsList() 
 : G4VModularPhysicsList(),fMessenger(0),
   fEmPhysicsList(0), fParticleList(0)
{

  fMessenger = new PhysicsListMessenger(this); 
  
  G4LossTableManager::Instance();
  verboseLevel    = 1;

  // Particles
  G4cout << "1 - Defining DecayPhysics" << G4endl; 
  fParticleList = new G4DecayPhysics("decays");

  // Radioactive decay
  G4cout << "2 - Defining RadioactiveDecayPhysics" << G4endl;
  RegisterPhysics(new G4RadioactiveDecayPhysics());

  // EM physics
  G4cout << "3 - Defining Standard em" << G4endl;
  fEmName = G4String("local");
  //fEmPhysicsList = new PhysListEmStandard(fEmName);
  fEmPhysicsList = new G4EmStandardPhysics();


}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo.....

PhysicsList::~PhysicsList()
{
  delete fParticleList;
  delete fEmPhysicsList;
  delete fMessenger;  
  for(size_t i=0; i<fHadronPhys.size(); i++) {
    delete fHadronPhys[i];
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo.....

void PhysicsList::ConstructParticle()
{
  fParticleList->ConstructParticle();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo.....

void PhysicsList::ConstructProcess()
{

  AddTransportation();
  fEmPhysicsList->ConstructProcess();
  fParticleList->ConstructProcess();
  for(size_t i=0; i<fHadronPhys.size(); i++) {
    fHadronPhys[i]->ConstructProcess();
  }

  // Em options
  //
  G4cout << "4 - Defining em options" << G4endl;
    G4EmParameters* param = G4EmParameters::Instance();
    param->SetDeexActiveRegion("InnerRegion",true,true,true);
    param->SetDeexActiveRegion("IntermediateRegion",true,true,true);
    param->SetDeexActiveRegion("ExternalRegion",true,true,true);
    
    param->SetAuger(true);
    param->SetAugerCascade(false);
    param->SetFluo(true);
    param->SetPixe(true);
    param->SetDeexcitationIgnoreCut(false);
    
    param->SetLatDisplacementBeyondSafety(true);
    param->SetMuHadLateralDisplacement(false);
    param->SetBremsstrahlungTh(10*TeV);
    
    param->Dump();

}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo.....

void PhysicsList::AddPhysicsList(const G4String& name)
{
  if (verboseLevel>0) {
    G4cout << "PhysicsList::AddPhysicsList: <" << name << ">" << G4endl;
  }
    
  if (name == fEmName) return;

  if (name == "SpacePhysics") {
    delete fEmPhysicsList; 
    G4cout << "X - Defining SpacePhysics, no hadronic part" << G4endl;
    fEmName = name;
    fEmPhysicsList = new G4EmStandardPhysics_SpacePhysics();
  } 
  else if (name == "SpacePhysics_QBBC") {
    delete fEmPhysicsList; 
    G4cout << "X - Defining SpacePhysics" << G4endl;
    fEmName = name;
    fEmPhysicsList = new G4EmStandardPhysics_SpacePhysics();
    SetBuilderList1(false);
    fHadronPhys.push_back(new G4HadronInelasticQBBC(verboseLevel));
  }
  else  if (name == "opt4_QGSP") {
    delete fEmPhysicsList; 
    fEmName = name;   
    G4cout << "X - Defining opt4+QGSP no HP physics" << G4endl;
    fEmPhysicsList = new G4EmStandardPhysics_option4();
    SetBuilderList1(false);
    fHadronPhys.push_back( new G4HadronPhysicsQGSP_BERT_HP());
  }
  else if (name == "opt4_QBBC") {
    delete fEmPhysicsList; 
    fEmName = name;   
    G4cout << "X - Defining opt4+QBBC physics" << G4endl;
    fEmPhysicsList = new G4EmStandardPhysics_option4();
    SetBuilderList1(false);
    fHadronPhys.push_back(new G4HadronInelasticQBBC(verboseLevel));
  }
  else  if (name == "emstandard_opt4") {
    delete fEmPhysicsList; 
    G4cout << "X - Defining opt4" << G4endl;
    fEmName = name;
    fEmPhysicsList  = new G4EmStandardPhysics_option4();
  }  else  if (name == "emstandardSS") {
    delete fEmPhysicsList; 
    G4cout << "X - Defining SS" << G4endl;
    fEmName = name;
    fEmPhysicsList  = new G4EmStandardPhysicsSS();
  } else {

    G4cout << "PhysicsList::AddPhysicsList: <" << name << ">"
           << " is not defined"
           << G4endl;
  }
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo.....

void PhysicsList::SetBuilderList1(G4bool flagHP)
{
  fHadronPhys.push_back( new G4EmExtraPhysics(verboseLevel));
  if(flagHP) {
    fHadronPhys.push_back( new G4HadronElasticPhysicsHP(verboseLevel) );
  } else {
    fHadronPhys.push_back( new G4HadronElasticPhysics(verboseLevel) );
  }
  fHadronPhys.push_back( new G4StoppingPhysics(verboseLevel));
  fHadronPhys.push_back( new G4IonPhysics(verboseLevel));
  fHadronPhys.push_back( new G4NeutronTrackingCut(verboseLevel));
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo.....


void PhysicsList::SetCuts()
{
  if (verboseLevel >0) {
    G4cout << "PhysicsList::SetCuts:";
    G4cout << "CutLength : " << G4BestUnit(defaultCutValue,"Length") << G4endl;
  }
  
  // fixe lower limit for cut
  ///G4ProductionCutsTable::GetProductionCutsTable()
  ///                                      ->SetEnergyRange(10*eV, 1*GeV);
  
  // set cut values for gamma at first and for e- second and next for e+,
  // because some processes for e+/e- need cut values for gamma
  SetCutValue(fCutForGamma, "gamma");
  SetCutValue(fCutForElectron, "e-");
  SetCutValue(fCutForPositron, "e+");
  SetCutValue(fCutForProton, "proton");




 G4ProductionCutsTable::GetProductionCutsTable()->SetEnergyRange(200*eV, 1000*GeV);
  // Use default cut values gamma and e processes
  SetCutsWithDefault(); 
 
   G4String region1="InnerRegion";
   G4Region* InnerRegion;
   InnerRegion=G4RegionStore::GetInstance()->GetRegion(region1);
   G4ProductionCuts* InnerCuts;
   InnerCuts=new G4ProductionCuts;
   InnerCuts->SetProductionCut(0.05*um);
   InnerCuts->SetProductionCut(2.*um,G4ProductionCuts::GetIndex("proton"));
   InnerRegion->SetProductionCuts(InnerCuts);

   G4String region2="IntermediateRegion";
   G4Region* IntermediateRegion;
   IntermediateRegion=G4RegionStore::GetInstance()->GetRegion(region2);
   G4ProductionCuts* IntermediateCuts;
   IntermediateCuts=new G4ProductionCuts;
   IntermediateCuts->SetProductionCut(10*um);
   IntermediateCuts->SetProductionCut(2.*cm,G4ProductionCuts::GetIndex("proton"));
   IntermediateRegion->SetProductionCuts(IntermediateCuts);


   G4String region3="ExternalRegion";
   G4Region* ExternalRegion;
   ExternalRegion=G4RegionStore::GetInstance()->GetRegion(region3);
   G4ProductionCuts* ExternalCuts;
   ExternalCuts=new G4ProductionCuts;
   ExternalCuts->SetProductionCut(1*mm);
   ExternalCuts->SetProductionCut(2.*cm,G4ProductionCuts::GetIndex("gamma"));
   ExternalCuts->SetProductionCut(2.*cm,G4ProductionCuts::GetIndex("proton"));
   ExternalRegion->SetProductionCuts(ExternalCuts);

  SetVerboseLevel(1);

  if (verboseLevel>0) { DumpCutValuesTable();}
  if (verboseLevel>1) { DumpCutValuesTable(); DumpList();}

}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void PhysicsList::SetCutForGamma(G4double cut)
{
  fCutForGamma = cut;
  SetParticleCuts(fCutForGamma, G4Gamma::Gamma());
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void PhysicsList::SetCutForElectron(G4double cut)
{
  fCutForElectron = cut;
  SetParticleCuts(fCutForElectron, G4Electron::Electron());
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void PhysicsList::SetCutForPositron(G4double cut)
{
  fCutForPositron = cut;
  SetParticleCuts(fCutForPositron, G4Positron::Positron());
}




//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

