#!/usr/bin/env bash
# Exports the position and size of the FCAL modules of the reference simulation
# (issue #39): for each module, the absolute transform and the tube that the
# frozen showers of the reference read from FCALDetectorManager
# (FCALFastSimDedicatedSD). The geometry is configured as in
# scripts/dump_geometry.sh, with the conditions of the reference, so that the
# LAr alignment read from /LAR/Align is applied as in the reference.
# Everything comes from CVMFS and the public Frontier servers (SOURCES.md);
# no CERN account, Kerberos ticket or grid proxy is used or allowed.
#
# Usage: scripts/export_fcal_modules.sh
# Needs apptainer on the host and CVMFS mounted at /cvmfs.
# Writes tests/reference/fcal_modules.txt, which scripts/test_geometry.sh reads.
set -euo pipefail

readonly release=25.0.62
readonly geometry=ATLAS-P2-RUN4-05-00-00
readonly conditions=OFLCOND-MC21-SDR-RUN4-05
readonly run=350000
readonly image=/cvmfs/atlas.cern.ch/repo/containers/fs/singularity/x86_64-almalinux9

top=$(git rev-parse --show-toplevel)
inputs="${top}/inputs"
reference="${top}/tests/reference/fcal_modules.txt"
mkdir -p "${inputs}/home"

# The algorithm reads the detector manager when the job finalises, once the conditions
# time is set and the LAr alignment applied (scripts/dump_geometry.sh).
cat >"${inputs}/export_fcal_modules.py" <<PYTHON
import sys

from AthenaConfiguration.AllConfigFlags import initConfigFlags
from AthenaConfiguration.ComponentFactory import CompFactory
from AthenaConfiguration.DetectorConfigFlags import setupDetectorFlags
from AthenaConfiguration.Enums import ProductionStep
from AthenaConfiguration.MainServicesConfig import MainServicesCfg
from AthenaPython import PyAthena
from Campaigns import MC23PhaseIISimulation
from DumpGeo.DumpGeoConfig import configureGeometry

# Declared once Athena has loaded its dictionaries, when the job finalises.
EXPORT_FCAL_MODULES = """
#include <fstream>
#include <iomanip>
#include "GeoModelKernel/GeoFullPhysVol.h"
#include "GeoModelKernel/GeoLogVol.h"
#include "GeoModelKernel/GeoTubs.h"
#include "LArReadoutGeometry/FCALDetectorManager.h"
#include "LArReadoutGeometry/FCALModule.h"
void exportFcalModules(const FCALDetectorManager *manager, const char *path) {
  std::ofstream table(path);
  table << "# FCAL modules of the reference simulation (tag s4676, run 350000), from\\\\n"
        << "# FCALDetectorManager of Athena ${release}, written by scripts/export_fcal_modules.sh\\\\n"
        << "# module, endcap (0 at negative z, 1 at positive z), then the 3x4 absolute\\\\n"
        << "# transform row by row: xx xy xz dx yx yy yz dy zx zy zz dz, then the inner\\\\n"
        << "# and outer radius and the half length of the tube of the module; lengths in mm\\\\n";
  table << std::setprecision(17);
  for (int endcap = 0; endcap < 2; ++endcap) {
    for (int module = 1; module <= 3; ++module) {
      const FCALModule *fcal =
          manager->getFCAL(FCALModule::Module(module), FCALModule::Endcap(endcap));
      const auto &transform = fcal->getAbsoluteTransform();
      const auto *tube =
          dynamic_cast<const GeoTubs *>(fcal->getMaterialGeom()->getLogVol()->getShape());
      table << module << ' ' << endcap;
      for (int row = 0; row < 3; ++row) {
        for (int column = 0; column < 4; ++column) {
          table << ' ' << transform(row, column);
        }
      }
      table << ' ' << tube->getRMin() << ' ' << tube->getRMax() << ' '
            << tube->getZHalfLength() << '\\\\n';
    }
  }
}
"""


class ExportFcalModules(PyAthena.Alg):
    def finalize(self):
        import ROOT

        ROOT.gInterpreter.Declare(EXPORT_FCAL_MODULES)
        manager = self.detStore.retrieve("FCALDetectorManager", "LArFCAL")
        ROOT.exportFcalModules(manager, "fcal_modules.txt")
        return PyAthena.StatusCode.Success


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
flags.lock()

cfg = MainServicesCfg(flags)
configureGeometry(flags, cfg)
cfg.addService(
    CompFactory.EventSelectorAthenaPool(
        "EventSelector",
        OverrideRunNumber=True,
        RunNumber=${run},
        FirstLB=1,
        InitialTimeStamp=1,
    )
)
cfg.addEventAlgo(ExportFcalModules("ExportFcalModules"))
sys.exit(cfg.run().isFailure())
PYTHON

# The status of this script is the status of the export, its last command.
cat >"${inputs}/export_fcal_modules_inside.sh" <<INSIDE
unset KRB5CCNAME X509_USER_PROXY
export HOME=/w/inputs/home
cd /w/inputs
export ATLAS_LOCAL_ROOT_BASE=/cvmfs/atlas.cern.ch/repo/ATLASLocalRootBase
source "\${ATLAS_LOCAL_ROOT_BASE}/user/atlasLocalSetup.sh" -q
asetup Athena,${release} >asetup.log 2>&1
python export_fcal_modules.py >export_fcal_modules.log 2>&1
INSIDE

rm -f "${inputs}/fcal_modules.txt"
status=0
apptainer exec --cleanenv --contain --no-home -B /cvmfs -B "${top}:/w" "${image}" \
    bash /w/inputs/export_fcal_modules_inside.sh || status=$?
rm -rf "${inputs:?}/home" "${inputs}/export_fcal_modules_inside.sh" \
    "${inputs}/export_fcal_modules.py" "${inputs}/asetup.log" "${inputs}/.asetup.save" \
    "${inputs}/hostnamelookup.tmp" "${inputs}/InDetIdDict.xml"
if [[ ${status} -ne 0 || ! -s "${inputs}/fcal_modules.txt" ]]; then
    echo "The export failed (status ${status}); see inputs/export_fcal_modules.log" >&2
    exit 1
fi
mv "${inputs}/fcal_modules.txt" "${reference}"
rm -f "${inputs}/export_fcal_modules.log"

echo "Wrote tests/reference/fcal_modules.txt"
