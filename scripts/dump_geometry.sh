#!/usr/bin/env bash
# Produces the geometry database of the reference simulation (issue #4):
# ATLAS-P2-RUN4-05-00-00 in simulation mode, dumped by DumpGeo of Athena
# 25.0.62 with the conditions of the reference, so that the LAr alignment read
# from /LAR/Align is applied as in the reference, before the dump.
# Everything comes from CVMFS and the public Frontier servers (SOURCES.md);
# no CERN account, Kerberos ticket or grid proxy is used or allowed.
#
# Usage: scripts/dump_geometry.sh
# Needs apptainer on the host and CVMFS mounted at /cvmfs.
# Writes inputs/geometry-ATLAS-P2-RUN4-05-00-00-sim.db and its log. The database includes the PLR,
# which the reference simulates and the DumpGeo command line leaves out.
set -euo pipefail

# The reference (tag s4676) reads its conditions, the LAr alignment included,
# for run 350000, lumiblock 1 and time stamp 1 s, from COOL and not CREST, with the
# preInclude Campaigns.MC23PhaseIISimulation.

# shellcheck source=scripts/lib/reference.sh
source "${BASH_SOURCE[0]%/*}/lib/reference.sh"
inputs="${top}/inputs"
mkdir -p "${inputs}"

# The command line of DumpGeo 25.0.62 resets the conditions, the run and the
# campaign to Run 3 test values when it has no input file, after reading the
# flags it is given. This driver calls the same configuration functions with
# the flags of the reference instead.
cat >"${inputs}/dump_geometry.py" <<PYTHON
import sys

from AthenaConfiguration.AllConfigFlags import initConfigFlags
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.DetectorConfigFlags import setupDetectorFlags
from AthenaConfiguration.Enums import ProductionStep
from AthenaConfiguration.MainServicesConfig import MainServicesCfg
from Campaigns import MC23PhaseIISimulation
from DumpGeo.DumpGeoConfig import DumpGeoCfg, configureGeometry

flags = initConfigFlags()
flags.Exec.MaxEvents = 0
flags.Concurrency.NumThreads = 0
flags.Input.Files = []
flags.Input.ProjectName = "mc21_14TeV"
flags.Input.RunNumbers = [${run}]
flags.Input.TimeStamps = [1]
flags.Input.TypedCollections = []
flags.Input.isMC = True
flags.Common.ProductionStep = ProductionStep.Simulation
flags.GeoModel.AtlasVersion = "${geometry}"
flags.IOVDb.GlobalTag = "${conditions}"
flags.IOVDb.UseCREST = False
MC23PhaseIISimulation(flags)
setupDetectorFlags(flags, None, use_metadata=False, toggle_geometry=True, keep_beampipe=True)
flags.GeoModel.DumpGeo.OutputFileName = "geometry-${geometry}-sim.db"
flags.GeoModel.DumpGeo.ForceOverwrite = True
flags.lock()

cfg = MainServicesCfg(flags)
configureGeometry(flags, cfg)
# configureGeometry of DumpGeo 25.0.62 leaves the PLR out, while the reference simulates it; the
# simulation adds it with this configuration (PLRGeoDetectorToolCfg of G4GeometryToolConfig).
if flags.Detector.GeometryPLR:
    from PLRGeoModelXml.PLR_GeoModelConfig import PLR_GeometryCfg

    cfg.merge(PLR_GeometryCfg(flags))
# The reference sets the conditions time at initialisation from the run
# override of its event selector (IOVDbSvc: "Setting run/LB/time from
# EventSelector override in initialize", then [350000,1 : 1000000000]), and
# only then applies the LAr alignment. The same event selector is configured
# here, with no input file, since no event is read.
cfg.addService(
    CompFactory.EventSelectorAthenaPool(
        "EventSelector",
        OverrideRunNumber=True,
        RunNumber=${run},
        FirstLB=1,
        InitialTimeStamp=1,
    )
)
cfg.merge(DumpGeoCfg(flags))
sys.exit(cfg.run().isFailure())
PYTHON

rm -f "${inputs}/geometry-${geometry}-sim.db.part"
set +e
in_athena inputs python dump_geometry.py >"${inputs}/dump_geometry.log" 2>&1
status=$?
set -e
rm -f "${inputs}/dump_geometry.py" "${inputs}/hostnamelookup.tmp" "${inputs}/InDetIdDict.xml"
if [[ ${status} -ne 0 || ! -s "${inputs}/geometry-${geometry}-sim.db.part" ]]; then
    echo "DumpGeo failed (status ${status}); see inputs/dump_geometry.log" >&2
    exit 1
fi
mv "${inputs}/geometry-${geometry}-sim.db.part" "${inputs}/geometry-${geometry}-sim.db"

echo "Wrote inputs/geometry-${geometry}-sim.db"
echo "LAr alignment read from the conditions:"
grep -E "resolved to LARAlign|Folder /LAR/Align" "${inputs}/dump_geometry.log" || true
