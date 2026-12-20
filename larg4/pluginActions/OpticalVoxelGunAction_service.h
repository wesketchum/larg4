// OpticalVoxelGunAction: Geant4 primary generator for photon-library builds.
//
// Reads, from the current art event, the source description written by the larsim
// module OpticalVoxelSource (a std::vector<double>, see OpticalVoxelSource_module.cc for
// the layout) and makes that many optical photons as Geant4 primaries: uniform in the
// voxel box, isotropic, Gaussian in energy, random linear polarization perpendicular to
// the direction. No simb::MCTruth or simb::MCParticle is made for them.
//
// fhicl: SourceTag (art::InputTag, default "generator")
#ifndef LARG4_OPTICALVOXELGUNACTION_SERVICE_H
#define LARG4_OPTICALVOXELGUNACTION_SERVICE_H

#include "artg4tk/actionBase/PrimaryGeneratorActionBase.hh"

#include "art/Framework/Services/Registry/ServiceDeclarationMacros.h"
#include "canvas/Utilities/InputTag.h"

namespace fhicl {
  class ParameterSet;
}
class G4Event;

namespace larg4 {

  class OpticalVoxelGunActionService : public artg4tk::PrimaryGeneratorActionBase {
  public:
    explicit OpticalVoxelGunActionService(fhicl::ParameterSet const&);

  private:
    void generatePrimaries(G4Event* anEvent) override;

    art::InputTag fSourceTag;
  };

} // namespace larg4

DECLARE_ART_SERVICE(larg4::OpticalVoxelGunActionService, LEGACY)

#endif
