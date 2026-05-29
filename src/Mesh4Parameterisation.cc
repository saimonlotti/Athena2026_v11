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
// $Id: mesh2Parameterisation.cc,v 1.9 2006-06-29 17:47:58 gunter Exp $
// GEANT4 tag $Name: not supported by cvs2svn $
//
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

#include "Mesh4Parameterisation.hh"

#include "G4VPhysicalVolume.hh"
#include "G4ThreeVector.hh"
#include "G4Box.hh"
#include "G4SystemOfUnits.hh"
#include "G4PhysicalConstants.hh"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

mesh4Parameterisation::mesh4Parameterisation(  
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

mesh4Parameterisation::~mesh4Parameterisation()
{}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void mesh4Parameterisation::ComputeTransformation
(const G4int copyNo, G4VPhysicalVolume* physVol) const
{
  G4double      Xposition;
  G4double      Yposition;


			Yposition= fStartY;
			Xposition= fStartX + (copyNo+1) * fSpacingX;
			
if (copyNo >= 18 ) {	Yposition= fStartY + fSpacingY;
			Xposition= fStartX + (copyNo+1-18) * fSpacingX;
			}

if (copyNo >= 36 ) {	Yposition= fStartY + 2* fSpacingY;
			Xposition= fStartX + (copyNo+1-36) * fSpacingX;
			}

if (copyNo >= 54 ) {	Yposition= fStartY + 3* fSpacingY;
			Xposition= fStartX + fSpacingX+ (copyNo+1-54) * fSpacingX;
			}

if (copyNo >= 70 ) {	Yposition= fStartY + 4* fSpacingY;
			Xposition= fStartX + fSpacingX+ (copyNo+1-70) * fSpacingX;
			}

if (copyNo >= 86 ) {	Yposition= fStartY + 5* fSpacingY;
			Xposition= fStartX + 2*fSpacingX+(copyNo+1-86) * fSpacingX;
			}

if (copyNo >= 100 ) {	Yposition= fStartY + 6* fSpacingY;
			Xposition= fStartX + 3*fSpacingX+(copyNo+1-100) * fSpacingX;
			}

if (copyNo >= 112 ) {	Yposition= fStartY + 7* fSpacingY;
			Xposition= fStartX + 4*fSpacingX+(copyNo+1-112) * fSpacingX;
			}

if (copyNo >= 122 ) {	Yposition= fStartY +8* fSpacingY;
			Xposition= fStartX + 6*fSpacingX+(copyNo+1-122) * fSpacingX;
			}

/////////////////////////////

if (copyNo >= 128 ) {	Yposition= fStartY -fSpacingY;
			Xposition= fStartX +(copyNo+1-128) * fSpacingX;
			}

if (copyNo >=128+ 18 ) {	Yposition= fStartY - 2*fSpacingY;
			Xposition= fStartX + (copyNo+1-18-128) * fSpacingX;
			}


if (copyNo >=128+ 36 ) {	Yposition= fStartY - 3* fSpacingY;
			Xposition= fStartX + (copyNo+1-36-128) * fSpacingX;
			}

if (copyNo >=128+ 54 ) {	Yposition= fStartY - 4* fSpacingY;
			Xposition= fStartX + fSpacingX+ (copyNo+1-54-128) * fSpacingX;
			}

if (copyNo >=128+ 70 ) {	Yposition= fStartY - 5* fSpacingY;
			Xposition= fStartX + fSpacingX+(copyNo+1-70-128) * fSpacingX;
			}

if (copyNo >=128+ 86 ) {	Yposition= fStartY - 6* fSpacingY;
			Xposition= fStartX + 2*fSpacingX+(copyNo+1-86-128) * fSpacingX;
			}

if (copyNo >=128+ 100 ) {	Yposition= fStartY - 7* fSpacingY;
			Xposition= fStartX + 3*fSpacingX+(copyNo+1-100-128) * fSpacingX;
			}

if (copyNo >=128+ 112 ) {	Yposition= fStartY - 8* fSpacingY;
			Xposition= fStartX + 4*fSpacingX+(copyNo+1-112-128) * fSpacingX;
			}

if (copyNo >=128+ 122 ) {	Yposition= fStartY - 9* fSpacingY;
			Xposition= fStartX + 6*fSpacingX+(copyNo+1-122-128) * fSpacingX;
			}


G4ThreeVector origin(Xposition,Yposition,0);
  physVol->SetTranslation(origin);
  physVol->SetRotation(0);



}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void mesh4Parameterisation::ComputeDimensions
(G4Box& trackerChamber, const G4int copyNo, const G4VPhysicalVolume*) const
{
	// suppress warnings for unused parameters (function intentionally empty)
	(void)trackerChamber;
	(void)copyNo;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
