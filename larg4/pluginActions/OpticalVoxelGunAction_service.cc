#include "larg4/pluginActions/OpticalVoxelGunAction_service.h"

#include "art/Framework/Principal/Event.h"
#include "art/Framework/Services/Registry/ServiceDefinitionMacros.h"
#include "art/Framework/Services/Registry/ServiceHandle.h"
#include "artg4tk/services/ActionHolder_service.hh"
#include "cetlib_except/exception.h"
#include "fhiclcpp/ParameterSet.h"
#include "messagefacility/MessageLogger/MessageLogger.h"

#include "Geant4/G4Event.hh"
#include "Geant4/G4LogicalVolume.hh"
#include "Geant4/G4Material.hh"
#include "Geant4/G4Navigator.hh"
#include "Geant4/G4OpticalPhoton.hh"
#include "Geant4/G4TransportationManager.hh"
#include "Geant4/G4VPhysicalVolume.hh"
#include "Geant4/G4PhysicalConstants.hh"
#include "Geant4/G4PrimaryParticle.hh"
#include "Geant4/G4PrimaryVertex.hh"
#include "Geant4/G4SystemOfUnits.hh"
#include "Geant4/Randomize.hh"

#include <cmath>
#include <vector>

larg4::OpticalVoxelGunActionService::OpticalVoxelGunActionService(fhicl::ParameterSet const& p)
  : PrimaryGeneratorActionBase(p.get<std::string>("name", "OpticalVoxelGunActionService"))
  , fSourceTag{p.get<art::InputTag>("SourceTag", "generator")}
  , fLiquidMaterial{p.get<std::string>("LiquidMaterial", "")}
{}

void larg4::OpticalVoxelGunActionService::generatePrimaries(G4Event* anEvent)
{
  art::Event& e = art::ServiceHandle<artg4tk::ActionHolderService>()->getCurrArtEvent();
  // layout (OpticalVoxelSource): voxel, nPhotons, xmin, xmax, ymin, ymax, zmin, zmax [cm],
  //                              energy mean, energy sigma [eV], time [ns]
  auto const& s = e.getProduct<std::vector<double>>(fSourceTag);
  if (s.size() < 11)
    throw cet::exception("OpticalVoxelGunAction") << "source description has " << s.size()
                                                  << " entries, expected 11\n";
  auto const n = static_cast<unsigned long>(s[1]);
  G4ParticleDefinition* photon = G4OpticalPhoton::Definition();
  G4Navigator* nav = nullptr;
  if (!fLiquidMaterial.empty()) {
    if (!fLiquid) {
      fLiquid = G4Material::GetMaterial(fLiquidMaterial, false);
      if (!fLiquid)
        throw cet::exception("OpticalVoxelGunAction") << "no material " << fLiquidMaterial << "\n";
    }
    nav = G4TransportationManager::GetTransportationManager()->GetNavigatorForTracking();
  }
  unsigned long tries = 0;
  for (unsigned long i = 0; i < n; ++i) {
    double x, y, z;
    unsigned int local = 0;
    do {
      x = (s[2] + (s[3] - s[2]) * G4UniformRand()) * cm;
      y = (s[4] + (s[5] - s[4]) * G4UniformRand()) * cm;
      z = (s[6] + (s[7] - s[6]) * G4UniformRand()) * cm;
      ++tries;
      if (!nav) break;
      if (++local > 100000)
        throw cet::exception("OpticalVoxelGunAction")
          << "voxel " << s[0] << ": no start point in " << fLiquidMaterial << " after 100000 tries\n";
      G4VPhysicalVolume* pv =
        nav->LocateGlobalPointAndSetup(G4ThreeVector(x, y, z), nullptr, false, true);
      if (pv && pv->GetLogicalVolume()->GetMaterial() == fLiquid) break;
    } while (true);
    double const energy = G4RandGauss::shoot(s[8], s[9]) * eV;
    double const cost = 2. * G4UniformRand() - 1.;
    double const sint = std::sqrt(1. - cost * cost);
    double const phi = twopi * G4UniformRand();
    G4ThreeVector const dir{sint * std::cos(phi), sint * std::sin(phi), cost};
    // random linear polarization perpendicular to the direction
    G4ThreeVector const perp = dir.orthogonal().unit();
    double const psi = twopi * G4UniformRand();
    G4ThreeVector const pol = std::cos(psi) * perp + std::sin(psi) * dir.cross(perp);

    auto* vertex = new G4PrimaryVertex(x, y, z, s[10] * ns);
    auto* particle = new G4PrimaryParticle(photon);
    particle->SetMomentum(energy * dir.x(), energy * dir.y(), energy * dir.z());
    particle->SetPolarization(pol.x(), pol.y(), pol.z());
    vertex->SetPrimary(particle);
    anEvent->AddPrimaryVertex(vertex);
  }
  if (nav)
    mf::LogInfo("OpticalVoxelGunAction")
      << "voxel " << s[0] << ": " << n << " photons, liquid fraction of the box " << double(n) / tries;
  MF_LOG_DEBUG("OpticalVoxelGunAction") << "voxel " << s[0] << ": " << n << " optical photons";
}

DEFINE_ART_SERVICE(larg4::OpticalVoxelGunActionService)
