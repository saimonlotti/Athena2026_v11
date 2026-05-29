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
//
// $Id: MeshParameterisation.cc,v 1.9 2006-06-29 17:47:58 gunter Exp $
// GEANT4 tag $Name: not supported by cvs2svn $
//
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

#include "MeshParameterisation.hh"

#include "G4VPhysicalVolume.hh"
#include "G4ThreeVector.hh"
#include "G4Box.hh"
#include "G4SystemOfUnits.hh"
#include "G4PhysicalConstants.hh"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

MeshParameterisation::MeshParameterisation(  
        G4int    NoChambers, 
        G4double startX,          //  X of center of first 
        G4double spacingX,        //  X spacing of centers
        G4double startY,          //  Y of center of first 
        G4double spacingY        //  Y spacing of centers
 )

{
   fNoChambers =  NoChambers; 
   fStartX     =  startX; 
   fStartY     =  startY; 
   fSpacingX    =  spacingX;
   fSpacingY    =  spacingY;
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

MeshParameterisation::~MeshParameterisation()
{}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void MeshParameterisation::ComputeTransformation
(const G4int copyNo, G4VPhysicalVolume* physVol) const
{
  G4double      Xposition;
  G4double      Yposition;


			Yposition= fStartY;
			Xposition= fStartX + (copyNo+1) * fSpacingX;
			
if (copyNo >= 28 ) {	Yposition= fStartY + fSpacingY;
			Xposition= fStartX + (copyNo+1-28) * fSpacingX;
			}

if (copyNo >= 56 ) {	Yposition= fStartY + 2* fSpacingY;
			Xposition= fStartX + (copyNo+1-56) * fSpacingX;
			}

if (copyNo >= 84 ) {	Yposition= fStartY + 3* fSpacingY;
			Xposition= fStartX + (copyNo+1-84) * fSpacingX;
			}

if (copyNo >= 112 ) {	Yposition= fStartY + 4* fSpacingY;
			Xposition= fStartX + (copyNo+1-112) * fSpacingX;
			}

if (copyNo >= 140 ) {	Yposition= fStartY + 5* fSpacingY;
			Xposition= fStartX + fSpacingX+(copyNo+1-140) * fSpacingX;
			}

if (copyNo >= 166 ) {	Yposition= fStartY + 6* fSpacingY;
			Xposition= fStartX + fSpacingX+(copyNo+1-166) * fSpacingX;
			}

if (copyNo >= 192 ) {	Yposition= fStartY + 7* fSpacingY;
			Xposition= fStartX + 2*fSpacingX+(copyNo+1-192) * fSpacingX;
			}

if (copyNo >= 216 ) {	Yposition= fStartY + 8* fSpacingY;
			Xposition= fStartX + 2*fSpacingX+(copyNo+1-216) * fSpacingX;
			}

if (copyNo >= 240 ) {	Yposition= fStartY + 9* fSpacingY;
			Xposition= fStartX + 3*fSpacingX+(copyNo+1-240) * fSpacingX;
			}

if (copyNo >= 262 ) {	Yposition= fStartY + 10* fSpacingY;
			Xposition= fStartX + 4*fSpacingX+(copyNo+1-262) * fSpacingX;
			}

if (copyNo >= 282 ) {	Yposition= fStartY + 11* fSpacingY;
			Xposition= fStartX + 5*fSpacingX+(copyNo+1-282) * fSpacingX;
			}

if (copyNo >= 300 ) {	Yposition= fStartY + 12* fSpacingY;
			Xposition= fStartX + 7*fSpacingX+(copyNo+1-300) * fSpacingX;
			}

if (copyNo >= 314 ) {	Yposition= fStartY + 13* fSpacingY;
			Xposition= fStartX + 11*fSpacingX+(copyNo+1-316) * fSpacingX;
			}


/////////////////////////////

if (copyNo >= 324 ) {	Yposition= fStartY -fSpacingY;
			Xposition= fStartX +(copyNo+1-324) * fSpacingX;
			}

if (copyNo >=324+ 28 ) {	Yposition= fStartY - fSpacingY;
			Xposition= fStartX + (copyNo+1-28-324) * fSpacingX;
			}

if (copyNo >=324+ 56 ) {	Yposition= fStartY - 2* fSpacingY;
			Xposition= fStartX + (copyNo+1-56-324) * fSpacingX;
			}

if (copyNo >=324+ 84 ) {	Yposition= fStartY - 3* fSpacingY;
			Xposition= fStartX + (copyNo+1-84-324) * fSpacingX;
			}

if (copyNo >=324+ 112 ) {	Yposition= fStartY - 4* fSpacingY;
			Xposition= fStartX + (copyNo+1-112-324) * fSpacingX;
			}

if (copyNo >=324+ 140 ) {	Yposition= fStartY - 5* fSpacingY;
			Xposition= fStartX + fSpacingX+(copyNo+1-140-324) * fSpacingX;
			}

if (copyNo >=324+ 166 ) {	Yposition= fStartY - 6* fSpacingY;
			Xposition= fStartX + fSpacingX+(copyNo+1-166-324) * fSpacingX;
			}

if (copyNo >=324+ 192 ) {	Yposition= fStartY - 7* fSpacingY;
			Xposition= fStartX + 2*fSpacingX+(copyNo+1-192-324) * fSpacingX;
			}

if (copyNo >=324+ 216 ) {	Yposition= fStartY - 8* fSpacingY;
			Xposition= fStartX + 2*fSpacingX+(copyNo+1-216-324) * fSpacingX;
			}

if (copyNo >=324+ 240 ) {	Yposition= fStartY - 9* fSpacingY;
			Xposition= fStartX + 3*fSpacingX+(copyNo+1-240-324) * fSpacingX;
			}

if (copyNo >=324+ 262 ) {	Yposition= fStartY - 10* fSpacingY;
			Xposition= fStartX + 4*fSpacingX+(copyNo+1-262-324) * fSpacingX;
			}

if (copyNo >=324+ 282 ) {	Yposition= fStartY - 11* fSpacingY;
			Xposition= fStartX + 5*fSpacingX+(copyNo+1-282-324) * fSpacingX;
			}

if (copyNo >=324+ 300 ) {	Yposition= fStartY - 12* fSpacingY;
			Xposition= fStartX + 6*fSpacingX+(copyNo+1-300-324) * fSpacingX;
			}

if (copyNo >=324+ 316 ) {	Yposition= fStartY - 13* fSpacingY;
			Xposition= fStartX + 7*fSpacingX+(copyNo+1-316-324) * fSpacingX;
			}

if (copyNo >=324+ 330 ) {	Yposition= fStartY - 14* fSpacingY;
			Xposition= fStartX + 9*fSpacingX+(copyNo+1-330-324) * fSpacingX;
			}




G4ThreeVector origin(Xposition,Yposition,0);
  physVol->SetTranslation(origin);
  physVol->SetRotation(0);



}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void MeshParameterisation::ComputeDimensions
(G4Box& trackerChamber, const G4int copyNo, const G4VPhysicalVolume*) const
{
	// suppress warnings for unused parameters (function intentionally empty)
	(void)trackerChamber;
	(void)copyNo;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
