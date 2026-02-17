#include "PrimaryGeneratorAction.hh"

#include "GDMLDetectorConstruction.hh"
#include "G4Event.hh"
#include "G4GeneralParticleSource.hh"
#include "G4ThreeVector.hh"
#include "G4ParticleTable.hh"
#include "G4ParticleDefinition.hh"
#include "Randomize.hh"
#include "globals.hh"
#include "G4NistManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4PhysicalConstants.hh"
#include "G4LogicalVolumeStore.hh"
#include "G4Box.hh"
#include "G4Tubs.hh"

#include <stdio.h>
#include <cmath>
#include <iostream>
#include <fstream>
#include <iomanip>   // format manipulation
#include <string>
#include <vector>
#include <algorithm>
#include <sstream>
#define PI 3.14159265

using namespace std;

using std::cout;
using std::fstream;
using std::ios;
using std::endl;
using std::ofstream;

PrimaryGeneratorAction::PrimaryGeneratorAction() {
  particleGun = new G4GeneralParticleSource();
}

PrimaryGeneratorAction::~PrimaryGeneratorAction() {
  delete particleGun;
}

void PrimaryGeneratorAction::GeneratePrimaries(G4Event* anEvent) {
  particleGun->GeneratePrimaryVertex(anEvent);

  G4ThreeVector VertexPosition = particleGun->GetParticlePosition();
  G4ThreeVector VertexMomentumDirection = particleGun->GetParticleMomentumDirection();
  G4double E = particleGun->GetParticleEnergy();
  G4ParticleDefinition* ParticleDefinition = particleGun->GetParticleDefinition();
  G4String ParticleName = ParticleDefinition->GetParticleName();
  G4int evt_id = anEvent -> GetEventID();

  
  /*G4String fileVerdat = "vertexinfo.dat";
  ofstream out(fileVerdat, ios::app);
  if(evt_id <= 100){
    out << evt_id << "\t" << ParticleName << "\t" << E/MeV << "\t" << VertexPosition.getX()/mm << "\t" << VertexPosition.getY()/mm << "\t" 
    << VertexPosition.getZ()/mm << "\t" << VertexMomentumDirection.getX() << "\t" 
    << VertexMomentumDirection.getY() << "\t" << VertexMomentumDirection.getZ() << endl;
  }
  out.close();
  */

}