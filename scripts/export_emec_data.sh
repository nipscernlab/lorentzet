#!/usr/bin/env bash
# Exports the parameters of the EMEC wheels of the reference geometry
# (issue #4). The GeoModel database keeps the 16 wheel shapes of the EMEC only
# by name (LArCustomShape); Athena builds them with LArWheelCalculator from
# EMECData, which toEMECData() reads from six tables of the ATLAS geometry
# database for the LAr version of ATLAS-P2-RUN4-05-00-00. This script calls
# that same function of Athena 25.0.62 and writes its result as a text table.
#
# Usage: scripts/export_emec_data.sh
# Needs apptainer on the host and CVMFS mounted at /cvmfs.
# Writes inputs/emec_data.txt.
set -euo pipefail

readonly release=25.0.62
readonly geometry=ATLAS-P2-RUN4-05-00-00
readonly conditions=OFLCOND-MC21-SDR-RUN4-05
readonly image=/cvmfs/atlas.cern.ch/repo/containers/fs/singularity/x86_64-almalinux9

top=$(git rev-parse --show-toplevel)
inputs="${top}/inputs"
mkdir -p "${inputs}/home"

cat >"${inputs}/export_emec_data.py" <<PYTHON
import sys

import cppyy
from AthenaConfiguration.AllConfigFlags import initConfigFlags
from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.MainServicesConfig import MainServicesCfg
from AthenaPython import PyAthena
from AtlasGeoModel.GeoModelConfig import GeoModelCfg

flags = initConfigFlags()
flags.Exec.MaxEvents = 0
flags.Concurrency.NumThreads = 0
flags.Input.Files = []
flags.Input.RunNumbers = [350000]
flags.Input.TimeStamps = [1]
flags.Input.isMC = True
flags.GeoModel.AtlasVersion = "${geometry}"
flags.IOVDb.GlobalTag = "${conditions}"
flags.lock()


class ExportEMECData(PyAthena.Alg):
    """Writes toEMECData() for the LAr version of the geometry tag."""

    def initialize(self):
        cppyy.include("GeoModelUtilities/DecodeVersionKey.h")
        cppyy.include("GeoModelInterfaces/IGeoModelSvc.h")
        cppyy.include("RDBAccessSvc/IRDBAccessSvc.h")
        cppyy.include("RDBAccessSvc/IRDBRecordset.h")
        cppyy.include("RDBAccessSvc/IRDBRecord.h")
        cppyy.include("GeoSpecialShapes/toEMECData.h")
        # GeoModelSvc sets the geometry tags at its initialisation; the
        # single-argument DecodeVersionKey finds it through the service locator.
        PyAthena.py_svc("GeoModelSvc", iface="IGeoModelSvc")
        rdb = PyAthena.py_svc("RDBAccessSvc", iface="IRDBAccessSvc")
        key = cppyy.gbl.DecodeVersionKey("LAr")
        data = cppyy.gbl.toEMECData(rdb, key)
        lines = [
            "# EMECData of Athena ${release} for ${geometry} (toEMECData)",
            f"# LAr version tag {key.tag()}, node {key.node()}",
            "# table, row, field, value",
        ]
        for table in (
            "emecparams",
            "emecwheelparameters",
            "emecmagicnumbers",
            "emecfan",
            "coldcontraction",
            "emecgeometry",
        ):
            for row_index, row in enumerate(getattr(data, table)):
                for name in sorted(dir(row)):
                    if name.startswith("_") or not name.isupper():
                        continue
                    value = getattr(row, name)
                    text = repr(value) if isinstance(value, float) else str(value)
                    lines.append(f"{table} {row_index} {name} {text}")
        with open("emec_data.txt", "w") as handle:
            handle.write("\n".join(lines) + "\n")
        return PyAthena.StatusCode.Success


cfg = MainServicesCfg(flags)
cfg.merge(GeoModelCfg(flags))
algorithms = ComponentAccumulator()
algorithms.addEventAlgo(ExportEMECData("ExportEMECData"))
cfg.merge(algorithms)
sys.exit(cfg.run().isFailure())
PYTHON

# The status of this script is the status of the export, its last command.
cat >"${inputs}/export_emec_data_inside.sh" <<INSIDE
unset KRB5CCNAME X509_USER_PROXY
export HOME=/w/inputs/home
cd /w/inputs
export ATLAS_LOCAL_ROOT_BASE=/cvmfs/atlas.cern.ch/repo/ATLASLocalRootBase
source "\${ATLAS_LOCAL_ROOT_BASE}/user/atlasLocalSetup.sh" -q
asetup Athena,${release} >asetup.log 2>&1
python export_emec_data.py >export_emec_data.log 2>&1
INSIDE

rm -f "${inputs}/emec_data.txt"
status=0
apptainer exec --cleanenv --contain --no-home -B /cvmfs -B "${top}:/w" "${image}" \
    bash /w/inputs/export_emec_data_inside.sh || status=$?
rm -rf "${inputs:?}/home" "${inputs}/export_emec_data_inside.sh" "${inputs}/export_emec_data.py" \
    "${inputs}/asetup.log" "${inputs}/.asetup.save" "${inputs}/hostnamelookup.tmp"
if [[ ${status} -ne 0 || ! -s "${inputs}/emec_data.txt" ]]; then
    echo "The export failed (status ${status}); see inputs/export_emec_data.log" >&2
    exit 1
fi

echo "Wrote inputs/emec_data.txt"
