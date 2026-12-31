#!/usr/bin/env bash
# Exports the properties that the job of the reference gives to the Athena components that
# lorentzet also makes (issue #72): the calculators of the calorimeters, the frozen showers, the
# field managers, the input filters and the truth strategies. It builds the configuration of
# scripts/simulate_athena.sh, writes it and stops before the first event. tests/test_settings.sh
# compares lorentzet with the result.
#
# Usage: scripts/export_component_properties.sh
# Needs apptainer on the host, CVMFS mounted at /cvmfs and inputs/epos900311_3.EVNT.root.
# Writes tests/reference/component_properties.txt.
set -euo pipefail

# shellcheck source=scripts/lib/reference.sh
source "${BASH_SOURCE[0]%/*}/lib/reference.sh"
work=build/export_component_properties
rm -rf "${top:?}/${work}"
mkdir -p "${top}/${work}"

cat >"${top}/${work}/export.py" <<'PYTHON'
import os

COMPONENTS = """
AtlasGeometry_EnvelopeDefSvc
BeamPipeFieldManager
DeadMaterialShower
EMBCalculator
EMBPresamplerCalculator
EMECNegBackOuterBarretteCalculator
EMECNegInnerWheelCalculator
EMECNegOuterWheelCalculator
EMECPosBackOuterBarretteCalculator
EMECPosInnerWheelCalculator
EMECPosOuterWheelCalculator
EMECPresamplerCalculator
FCAL1Calculator
FCAL2Calculator
FCAL2FastShower
FCAL3Calculator
FCALFastShower
FastSimulationConstructorTool
G4EMProcessesPhysicsTool
GenEventValidityChecker
HECWheelCalculator
ISF_EtaPhiFilter
ISF_GenParticleInteractingFilter
ISF_GenParticleSimQuasiStableFilter
ISF_GeoIDSvc
ISF_InputConverter
ISF_MC15aPlusTruthService
ISF_MCTruthStrategyGroupCaloDecay_MC15
ISF_MCTruthStrategyGroupCaloMuBrem
ISF_MCTruthStrategyGroupIDHadInt_MC15
ISF_MCTruthStrategyGroupID_MC15
ISF_ParticlePositionFilterDynamic
ISF_ParticleSimAcceptList_ExtraParticles
ITkFieldManager
LArBarrelGeometry
LArBarrelPresamplerGeometry
LArG4ShowerLibSvc
MuonFieldManager
MuonsOnlyInCaloFieldManager
SimpleFastKiller
StandardField
TightMuonsATLASFieldManager
TileGeoG4SDCalc
VertexBeamCondPositioner
ZeroLifetimePositioner
""".split()  # fmt: skip
# The properties of the Gaudi base classes, which every component has.
BASE = {
    "AuditFinalize", "AuditInitialize", "AuditReinitialize", "AuditRestart", "AuditStart",
    "AuditStop", "AutoRetrieveTools", "CheckToolDeps", "ExtraInputs", "ExtraOutputs",
    "MonitorService", "OutputLevel",
}  # fmt: skip


def text(value):
    """The value as lorentzet prints it, None for a handle or a map."""
    if isinstance(value, (bool, str)):
        return str(value)
    if isinstance(value, (int, float)):
        return f"{value:g}" if isinstance(value, float) else str(value)
    if hasattr(value, "_descriptors") or hasattr(value, "items"):
        return None
    parts = [text(item) for item in value]
    return None if None in parts else " ".join(parts)


found, seen = {}, set()
stack = list(cfg._services) + list(cfg._publicTools) + list(cfg.getEventAlgos())
while stack:
    component = stack.pop()
    if id(component) in seen:
        continue
    seen.add(id(component))
    found.setdefault(component.getName(), component)
    for value in component._properties.values():
        items = [value]
        if not isinstance(value, str) and hasattr(value, "__iter__"):
            items += list(value)
        stack += [item for item in items if hasattr(item, "_descriptors")]

with open("component_properties.txt", "w") as out:
    for name in sorted(COMPONENTS):
        component = found[name]
        for name_of, descriptor in sorted(component._descriptors.items()):
            if name_of in BASE or "Handle" in descriptor.cpp_type:
                continue
            value = text(getattr(component, name_of))
            if value is not None:
                out.write(f"{name}.{name_of} {value}\n")
os._exit(0)  # the configuration is all that is needed
PYTHON

cp "${top}/inputs/epos900311_3.EVNT.root" "${top}/${work}/input.EVNT.root"
set +e # os._exit ends the job; the file written tells whether it worked
in_athena "${work}" env ATHENA_CORE_NUMBER=1 Sim_tf.py --CA --multithreaded=False \
    --inputEVNTFile=input.EVNT.root --outputHITSFile=hits.root --maxEvents=1 \
    --simulator=FullG4MT_QS --geometryVersion="default:${geometry}" \
    --conditionsTag="default:${conditions}" \
    --preInclude=EVNTtoHITS:Campaigns.MC23PhaseIISimulation \
    --postInclude=default:PyJobTransforms.UseFrontier \
    --preExec="EVNTtoHITS:flags.IOVDb.UseCREST=False" \
    --postExec="exec(open('export.py').read(), {'cfg': cfg})" >"${top}/${work}/sim.log" 2>&1
set -e

if [[ ! -s "${top}/${work}/component_properties.txt" ]]; then
    echo "The export failed; see ${work}/log.EVNTtoHITS" >&2
    exit 1
fi
{
    echo "# Properties of the components of the reference (scripts/export_component_properties.sh)"
    LC_ALL=C sort "${top}/${work}/component_properties.txt"
} >"${top}/tests/reference/component_properties.txt"
echo "Wrote tests/reference/component_properties.txt"
