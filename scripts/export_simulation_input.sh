#!/usr/bin/env bash
# Exports the configuration of the simulation input of the reference (issue #8), from the Python
# configuration of Athena 25.0.62 with the flags of tag s4676, so that lorentzet uses the values the
# reference job uses:
#
# - the extra particles: for the quasi-stable particles that the generator decays, the simulation
#   adds to Geant4 the particles of PDGTABLE.MeV that Geant4 does not know, with
#   ExtraParticlesPhysicsTool, and accepts them at the input with the accept list
#   G4particle_acceptlist_ExtraParticles.txt (ExtraParticles.ExtraParticlesConfig, with the PDG
#   ranges 111-556 and 1112-9090226);
# - the envelopes of the regions of the input position filter, which the reference takes from the
#   Python definitions of SubDetectorEnvelopesConfig because the geometry database has none.
#
# Usage: scripts/export_simulation_input.sh
# Needs apptainer on the host and CVMFS mounted at /cvmfs.
# Writes inputs/extra_particles.txt (name, mass, width, charge, PDG code and lifetime of each
# particle), inputs/G4particle_acceptlist_ExtraParticles.txt and inputs/envelopes.txt (the DB node
# and the fallback r and z values of each region, in mm).
set -euo pipefail

# shellcheck source=scripts/lib/reference.sh
source "${BASH_SOURCE[0]%/*}/lib/reference.sh"
inputs="${top}/inputs"
work="${inputs}/export_simulation_input"
rm -rf "${work}"
mkdir -p "${work}"

cat >"${work}/export.py" <<PYTHON
from AthenaConfiguration.AllConfigFlags import initConfigFlags
from AthenaConfiguration.Enums import ProductionStep
from Campaigns import MC23PhaseIISimulation
from ExtraParticles import PDGHelpers
from SubDetectorEnvelopes.SubDetectorEnvelopesConfig import EnvelopeDefSvcCfg

# The arguments of ExtraParticlesPhysicsToolCfg in Athena ${release}.
if not PDGHelpers.getPDGTABLE("PDGTABLE.MeV"):
    raise RuntimeError("PDGTABLE.MeV not found")
parser = PDGHelpers.PDGParser("PDGTABLE.MeV", "111-556,1112-9090226")
particles = parser.createList()
with open("extra_particles.txt.part", "w") as out:
    for name in sorted(particles):
        mass, width, charge, pdg, lifetime = particles[name]
        out.write(f"{name} {mass!r} {width!r} {charge!r} {pdg!r} {lifetime!r}\n")

flags = initConfigFlags()
flags.Input.Files = []
flags.Input.isMC = True
flags.Input.RunNumbers = [${run}]
flags.Common.ProductionStep = ProductionStep.Simulation
flags.GeoModel.AtlasVersion = "${geometry}"
flags.IOVDb.GlobalTag = "${conditions}"
MC23PhaseIISimulation(flags)
flags.lock()
service = EnvelopeDefSvcCfg(flags).getService("AtlasGeometry_EnvelopeDefSvc")
regions = [("BeamPipe", "DBBeamPipeNode"), ("InDet", "DBInDetNode"), ("Calo", "DBCaloNode"),
           ("Muon", "DBMSNode"), ("Cavern", "DBCavernNode")]
with open("envelopes.txt.part", "w") as out:
    out.write(f"EnableFallback {int(service.EnableFallback)}\n")
    for region, node in regions:
        rs = " ".join(repr(float(r)) for r in getattr(service, f"Fallback{region}R"))
        zs = " ".join(repr(float(z)) for z in getattr(service, f"Fallback{region}Z"))
        out.write(f"{region} {getattr(service, node)}\n  r {rs}\n  z {zs}\n")
PYTHON

in_athena inputs/export_simulation_input python export.py >"${work}/export.log" 2>&1

finish_table "${work}/extra_particles.txt"
finish_table "${work}/envelopes.txt"
for file in extra_particles.txt G4particle_acceptlist_ExtraParticles.txt envelopes.txt; do
    mv "${work}/${file}" "${inputs}/${file}"
done
rm -rf "${work}"
echo "Wrote inputs/extra_particles.txt, G4particle_acceptlist_ExtraParticles.txt and envelopes.txt"
