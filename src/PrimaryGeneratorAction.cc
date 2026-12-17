#include "PrimaryGeneratorAction.hh"

#include "G4Event.hh"
#include "G4ParticleGun.hh"
#include "G4ParticleTable.hh"
#include "G4ParticleDefinition.hh"
#include "G4GenericMessenger.hh"
#include "G4Exception.hh"
#include "G4ThreeVector.hh"
#include "Randomize.hh"
#include "G4SystemOfUnits.hh"
#include "G4PhysicalConstants.hh"
#include <fstream>
#include <iomanip> 
#include <cmath>
#include <stdexcept>

namespace
{
  // --- Costanti geometriche ---
  constexpr G4double kShootRadius = 200.0 * cm;
  constexpr G4double kZShift      = 40.0  * cm;

  // Range energia 
  constexpr G4double kEmin = 10.0 * MeV;
  // proton: 10*MeV + u*10000*MeV -> max 10000 MeV
  constexpr G4double kEmaxProton = 10000.0 * MeV;
  // alpha: 10*MeV + u*100000*MeV -> max 100000 MeV
  constexpr G4double kEmaxAlpha  = 100000.0 * MeV;
  // e-: 10*MeV + u*9990*MeV -> max 10000 MeV
  constexpr G4double kEmaxElectron = 10000.0 * MeV;

  inline G4double RandU() { return G4UniformRand(); }

  // Campiona un punto su sfera di raggio r e applica shift in z
  G4ThreeVector SamplePointOnSphere(const G4double r, const G4double zShift)
  {
    const G4double theta = std::acos(1.0 - 2.0 * RandU());
    const G4double phi   = twopi * RandU();

    const G4double x = r * std::sin(theta) * std::cos(phi);
    const G4double y = r * std::sin(theta) * std::sin(phi);
    const G4double z = r * std::cos(theta) - zShift;

    return {x, y, z};
  }

  // --- Spettri con accept-reject  ---


  // Estrae energia uniforme (spettro piatto) tra Emin ed Emax
  inline G4double SampleFlat(G4double Emin, G4double Emax)
  {
    return Emin + RandU() * (Emax - Emin);
  }

  G4double SampleGammaEnergy_Flat(
      G4double Emin = 60 * keV,
      G4double Emax = 1.0 * GeV)
  {
    return SampleFlat(Emin, Emax);
  }


  G4double SampleEnergyProton_Pamela2009()
  {
    // Parametri originali
    constexpr G4double phi = 0.379;
    constexpr G4double tr  = 0.938;

    while (true)
    {
      const G4double u  = RandU();
      const G4double u1 = 0.268 * RandU(); // max flusso in particles/cm2-s-GeV-sr

      const G4double ene = kEmin + u * (kEmaxProton - kEmin); // 10 MeV .. 10000 MeV
      const G4double T   = ene * 0.001; // MeV -> GeV 

      const G4double a = (T + phi) * (T + phi + 2.0 * tr);

      const G4double flux =
        1.9 * std::pow(a, -1.39) * T * (T + 2.0 * tr) /
        ( (1.0 + 0.4866 * std::pow(a, -1.255)) * a );

      if (u1 <= flux) return ene;
    }
  }

  G4double SampleEnergyAlpha()
  {
    // u1: max del flusso a 850 MeV 
    const G4double umax =
      1000.0 * 2500.0 * std::pow(850.0/4.0, -2.72) *
      std::pow((850.0/4.0)/((850.0/4.0) + 576.0*MeV), 3.7);

    while (true)
    {
      const G4double u  = RandU();
      const G4double ene = kEmin + u * (kEmaxAlpha - kEmin); // 10 MeV .. 100000 MeV

      const G4double u1 = umax * RandU();

      // flux: ene in MeV, Flux in particles/cm2-s-MeV-sr 
      const G4double flux =
        2500.0 * std::pow(ene/4.0, -2.72) *
        std::pow((ene/4.0)/((ene/4.0) + 576.0*MeV), 3.7);

      const G4double flux2 = flux * 1000.0; // -> particles/cm2-s-GeV-sr 

      if (u1 <= flux2) return ene;
    }
  }

  G4double SampleEnergyElectron_JovianMax()
  {
    // u1 = 3.56*pow(0.01,-1.5048)*rand 
    const G4double umax = 3.56 * std::pow(0.01, -1.5048);

    while (true)
    {
      const G4double u  = RandU();
      const G4double ene = kEmin + u * (kEmaxElectron - kEmin); // 10 MeV .. 10000 MeV
      const G4double T   = ene * 0.001; // MeV -> GeV

      const G4double u1  = umax * RandU();

      G4double flux = 0.0;
      if (ene <= 0.0115 * GeV)
      {
        flux = 3.56 * std::pow(T, -1.5048);
      }
      else if (ene <= 3.0 * GeV)
      {
        const G4double lt = std::log(T);
        flux = std::exp(3.75337 - 0.76137*lt - 0.69138*lt*lt - 0.05682*lt*lt*lt + 0.02465*lt*lt*lt*lt);
      }
      else
      {
        flux = 200.0 * std::pow(T, -3.13865);
      }

      if (u1 <= flux) return ene;
    }
  }

       //////////////////////////////////////////////////////////////////////
       //////////////// sampling fotoni Gruber 1999 /////////////////////////
       //////////////////////////////////////////////////////////////////////

      // Spettro Gruber-like: f(E) = Σ A_i * (E/E0)^(-p_i)
      // campionato direttamente con accept-reject su [Emin, Emax]
      // Integrated intensity over 60 keV-1 GeV is about 0.351124 cm^-2 s^-1 sr^-1.
      G4double SampleGammaEnergy_60keVto1GeV()
      {
        // Range richiesto
        const G4double Emin = 60.0  * keV;
        const G4double Emax = 1000.0 * MeV;

        // Pivot 60 keV
        const G4double E0 = 60.0 * keV;

        // Massimo del flusso: per potenze decrescenti (p>0) il massimo è a Emin
        // u1 verrà estratto uniforme in [0, umax]
        const G4double umax =
            (0.0259 * std::pow(Emin / E0, -5.5)
          + 0.504  * std::pow(Emin / E0, -1.58)
          + 0.0288 * std::pow(Emin / E0, -1.05))/Emin;

        while (true)
        {
          const G4double u   = RandU();
          const G4double ene = Emin + u * (Emax - Emin);   // proposta uniforme
          const G4double u1  = umax * RandU();             // accept-reject

          G4double flux = 0.0;

          // Funzione somma delle tre componenti
          flux =
              (0.0259 * std::pow(ene / E0, -5.5)
            + 0.504  * std::pow(ene / E0, -1.58)
            + 0.0288 * std::pow(ene / E0, -1.05))/ene;

          if (u1 <= flux) return ene;
        }
      }

      G4double SampleGammaEnergy_Cumani2019()
      {
        const G4double Emin = 12.0 * keV;
        const G4double Emax = 100.0 * MeV;
        const G4double umax =
            0.109 / (std::pow(Emin / keV / 28.0, 1.4)
                   + std::pow(Emin / keV / 28.0, 2.88));

        while (true)
        {
          const G4double energy = Emin + RandU() * (Emax - Emin);
          const G4double energyKeV = energy / keV;
          G4double flux = 0.0;
          if (energyKeV < 890.0)
          {
            flux = 0.109 / (std::pow(energyKeV / 28.0, 1.4)
                          + std::pow(energyKeV / 28.0, 2.88));
          }
          else
          {
            const G4double energyMeV = energy / MeV;
            flux = 0.95e-10 * std::pow(energyMeV / 100.0, -2.32)
                 * std::exp(-energyMeV / 279000.0);
          }

          if (umax * RandU() <= flux) return energy;
        }
      }



      enum class GammaSpectrumMode { Cumani2019, Gruber1999, Flat };

       G4double SampleEnergyForParticle(const G4String& pname)
       {
              if (pname == "proton") return SampleEnergyProton_Pamela2009();
              if (pname == "alpha")  return SampleEnergyAlpha();
              if (pname == "e-")     return SampleEnergyElectron_JovianMax();
              if (pname == "gamma")
              {
                constexpr GammaSpectrumMode mode = GammaSpectrumMode::Cumani2019;

                if (mode == GammaSpectrumMode::Cumani2019) return SampleGammaEnergy_Cumani2019();
                if (mode == GammaSpectrumMode::Gruber1999) return SampleGammaEnergy_60keVto1GeV();
                if (mode == GammaSpectrumMode::Flat)       return SampleGammaEnergy_Flat(60*keV,1*GeV);
              }

              // se aggiungi altre particelle senza ramo, fallire in modo esplicito.
              throw std::runtime_error("PrimaryGeneratorAction: spettro non definito per particella: " + std::string(pname));
              
       }
}

PrimaryGeneratorAction::PrimaryGeneratorAction()
: rndmFlag("on")
, particleGun(nullptr)
, fMessenger(nullptr)
//, fEnergies("energies.dat")
{
  constexpr G4int n_particle = 1;
  particleGun = new G4ParticleGun(n_particle);

  auto* particleTable = G4ParticleTable::GetParticleTable();

  // Default: proton 
   particleGun->SetParticleDefinition(particleTable->FindParticle("proton"));
  // alternative:

  // particleGun->SetParticleDefinition(particleTable->FindParticle("alpha"));
  // particleGun->SetParticleDefinition(particleTable->FindParticle("e-"));
  // particleGun->SetParticleDefinition(particleTable->FindParticle("gamma"));

  fMessenger = new G4GenericMessenger(this, "/source/", "Primary source controls");
  fMessenger->DeclareMethod("setParticle", &PrimaryGeneratorAction::SetParticle,
                            "Set the primary particle (proton, alpha, e-, or gamma)");
}

PrimaryGeneratorAction::~PrimaryGeneratorAction()
{
  if (fEnergies.is_open()) fEnergies.close();
  delete fMessenger;
  delete particleGun;
}

void PrimaryGeneratorAction::SetParticle(G4String particleName)
{
  if (particleName != "proton" && particleName != "alpha" &&
      particleName != "e-" && particleName != "gamma")
  {
    G4Exception("PrimaryGeneratorAction::SetParticle", "InvalidPrimaryParticle",
                FatalErrorInArgument,
                "Supported primary particles are proton, alpha, e-, and gamma.");
    return;
  }

  auto* definition = G4ParticleTable::GetParticleTable()->FindParticle(particleName);
  if (!definition)
  {
    G4Exception("PrimaryGeneratorAction::SetParticle", "PrimaryParticleNotFound",
                FatalException, "The requested primary particle is not defined.");
    return;
  }

  particleGun->SetParticleDefinition(definition);
}

void PrimaryGeneratorAction::GeneratePrimaries(G4Event* anEvent)
{
  if (rndmFlag == "on")
  {
    const G4String pname = particleGun->GetParticleDefinition()->GetParticleName();

    const G4double energy = SampleEnergyForParticle(pname);
    (void)energy; // currently not used (kept for future use)
       // Scrivi energia su file (in MeV, una riga per evento)
       //if (fEnergies.is_open()) {
       //fEnergies << std::setprecision(10) << (energy / MeV) << "\n";
          // se vuoi anche l'ID evento:
          // fEnergies << anEvent->GetEventID() << " " << (energy / MeV) << "\n";
       //}

       
    // Due punti casuali sulla sfera -> direzione dal primo al secondo
    const G4ThreeVector p0 = SamplePointOnSphere(kShootRadius, kZShift);
    const G4ThreeVector p1 = SamplePointOnSphere(kShootRadius, kZShift);

    const G4ThreeVector dir = (p1 - p0); // Geant4 normalizza internamente

    
    particleGun->SetParticleEnergy(energy);
    particleGun->SetParticlePosition(p0);
    particleGun->SetParticleMomentumDirection(dir);
    
    //test sparando sul rilevatore
    /*
    particleGun->SetParticleEnergy(1.*GeV);
    particleGun->SetParticlePosition(G4ThreeVector(0.1 * mm, 0.1 * mm,50.*cm));
    particleGun->SetParticleMomentumDirection(G4ThreeVector(0.,0.,-1.));
    */
  }

  particleGun->GeneratePrimaryVertex(anEvent);
}
