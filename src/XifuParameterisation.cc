#include "XifuParameterisation.hh"
#include "G4VPhysicalVolume.hh"
#include "G4ThreeVector.hh"
#include "G4Box.hh"
#include "G4SystemOfUnits.hh"
#include "G4PhysicalConstants.hh"
#include <fstream>
#include <sstream>
#include <vector>
#include <stdexcept>

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

XifuParameterisation::XifuParameterisation(const std::string& coordinatesFile)
{
    // Read coordinates from file
    ReadCoordinates(coordinatesFile);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

XifuParameterisation::~XifuParameterisation()
{}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void XifuParameterisation::ReadCoordinates(const std::string& filename) {
    std::ifstream infile(filename);
    if (!infile.is_open()) {
        throw std::runtime_error("Error: Unable to open file " + filename);
    }

    std::string line;
    while (std::getline(infile, line)) {
        if (line.empty() || line[0] == '#') continue; // Skip comments and empty lines

        std::istringstream iss(line);
        G4double x, y;
        char comma;
        if (iss >> x >> comma >> y) {
            fCoordinates.emplace_back(x * m, y * m); // Convert to meters
        } else {
            G4cerr << "Warning: Could not parse line: " << line << G4endl;
        }
    }
    infile.close();
}



//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void XifuParameterisation::ComputeTransformation(const G4int copyNo, G4VPhysicalVolume* physVol) const {
    if (copyNo < 0 || static_cast<size_t>(copyNo) >= fCoordinates.size()) {
        throw std::out_of_range("Error: copyNo is out of range in ComputeTransformation.");
    }

    G4double x = fCoordinates[copyNo].first;
    G4double y = fCoordinates[copyNo].second;

    // Set the position for the physical volume
    physVol->SetTranslation(G4ThreeVector(x, y, 0.0));
}


