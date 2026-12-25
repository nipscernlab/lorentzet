#!/usr/bin/env bash
# Exports the position of every calorimeter cell as CaloHitAnalysis of Athena sees it (issue #9),
# for the comparison of lorentzet with the reference simulation (scripts/validate.py):
#   - each LAr cell by its CaloCell_ID hash, which LArHitContainer_p2 stores, from the
#     CaloDetDescrManager that CaloHitAnalysisCfg sets up (CaloAlignCondAlg with no LAr alignment
#     and no cell position shift, the same as buildCaloDetDescrNoAlign);
#   - each Tile PMT by the compact identifier that TileHit_p1 stores, with the identifier and the
#     position of the cell that CaloHitAnalysis takes from TileDetDescrManager (TileID::cell_id,
#     auxiliary cells left out).
# The C++ part runs inside Athena 25.0.62 and writes every number with 9 digits, which reads back
# to the same float.
#
# Usage: scripts/export_cell_positions.sh
# Needs apptainer on the host and CVMFS mounted at /cvmfs.
# Writes inputs/cell_positions.txt.
set -euo pipefail

readonly release=25.0.62
readonly geometry=ATLAS-P2-RUN4-05-00-00
readonly conditions=OFLCOND-MC21-SDR-RUN4-05
readonly image=/cvmfs/atlas.cern.ch/repo/containers/fs/singularity/x86_64-almalinux9

top=$(git rev-parse --show-toplevel)
inputs="${top}/inputs"
mkdir -p "${inputs}/home"

cat >"${inputs}/export_cell_positions.hxx" <<'CXX'
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>

#include "CaloDetDescr/CaloDetDescrElement.h"
#include "CaloDetDescr/CaloDetDescrManager.h"
#include "CaloDetDescrUtils/CaloDetDescrBuilder.h"
#include "CaloIdentifier/CaloCell_ID.h"
#include "CaloIdentifier/TileID.h"
#include "GaudiKernel/Bootstrap.h"
#include "GaudiKernel/IMessageSvc.h"
#include "GaudiKernel/ISvcLocator.h"
#include "GeoModelInterfaces/IGeoModelSvc.h"
#include "StoreGate/StoreGateSvc.h"
#include "TileDetDescr/TileDetDescrManager.h"

namespace lorentzet_export {

template <typename T> const T *retrieve(StoreGateSvc *store) {
    const T *object = nullptr;
    if (store->retrieve(object).isFailure() || object == nullptr) {
        throw std::runtime_error("object not found in the detector store");
    }
    return object;
}

void write(std::FILE *out, const char *kind, const char *keys, const CaloDetDescrElement *element) {
    std::fprintf(out, "%s %s %d %.9g %.9g %.9g %.9g %.9g %.9g\n", kind, keys,
                 static_cast<int>(element->getSampling()), element->eta(), element->phi(),
                 element->r(), element->x(), element->y(), element->z());
}

void cells(StoreGateSvc *store, IMessageSvc *messages, const char *path) {
    const std::unique_ptr<CaloDetDescrManager> manager =
        buildCaloDetDescrNoAlign(Gaudi::svcLocator(), messages);
    const CaloCell_ID *calo = manager->getCaloCell_ID();
    const TileID *tile = retrieve<TileID>(store);
    const TileDetDescrManager *tileManager = retrieve<TileDetDescrManager>(store);
    std::FILE *out = std::fopen(path, "w");
    std::fprintf(out, "# Cell positions of Athena 25.0.62 for ATLAS-P2-RUN4-05-00-00, as "
                      "CaloHitAnalysis sees them\n");
    std::fprintf(out, "# lar CALO_HASH SAMPLING ETA PHI R X Y Z (LAr cells, no alignment)\n");
    std::fprintf(out, "# tile PMT_COMPACT CELL_COMPACT SAMPLING ETA PHI R X Y Z "
                      "(cell of each Tile PMT)\n");
    for (unsigned int hash = 0; hash < calo->calo_cell_hash_max(); ++hash) {
        const CaloDetDescrElement *element = manager->get_element(IdentifierHash(hash));
        if (element != nullptr && !element->is_tile()) {
            write(out, "lar", std::to_string(hash).c_str(), element);
        }
    }
    for (const Identifier &pmt : tile->pmt_ids()) {
        const Identifier cell = tile->cell_id(pmt);
        if (tile->is_tile_aux(cell)) {
            continue;
        }
        const CaloDetDescrElement *element = tileManager->get_cell_element(cell);
        if (element != nullptr) {
            const std::string keys = std::to_string(pmt.get_identifier32().get_compact()) + " " +
                                     std::to_string(cell.get_identifier32().get_compact());
            write(out, "tile", keys.c_str(), element);
        }
    }
    std::fclose(out);
}

} // namespace lorentzet_export
CXX

cat >"${inputs}/export_cell_positions.py" <<PYTHON
import sys

import cppyy
from AthenaConfiguration.AllConfigFlags import initConfigFlags
from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.Enums import ProductionStep
from AthenaConfiguration.MainServicesConfig import MainServicesCfg
from AthenaPython import PyAthena
from Campaigns import MC23PhaseIISimulation
from LArGeoAlgsNV.LArGMConfig import LArGMCfg
from TileGeoModel.TileGMConfig import TileGMCfg

flags = initConfigFlags()
flags.Exec.MaxEvents = 0
flags.Concurrency.NumThreads = 0
flags.Input.Files = []
flags.Input.ProjectName = "mc21_14TeV"
flags.Input.RunNumbers = [350000]
flags.Input.TimeStamps = [1]
flags.Input.TypedCollections = []
flags.Input.isMC = True
flags.Common.ProductionStep = ProductionStep.Simulation
flags.GeoModel.AtlasVersion = "${geometry}"
flags.IOVDb.GlobalTag = "${conditions}"
flags.IOVDb.UseCREST = False
MC23PhaseIISimulation(flags)
# CaloHitAnalysisCfg builds the cell positions with no LAr alignment, so the job does not read it.
flags.LAr.doAlign = False
flags.lock()


class ExportCellPositions(PyAthena.Alg):
    """Writes the cell positions from the Athena detector description."""

    def initialize(self):
        for library in ("libCaloIdentifier.so", "libCaloDetDescrLib.so",
                        "libCaloDetDescrUtils.so", "libTileDetDescr.so"):
            cppyy.load_library(library)
        cppyy.include("export_cell_positions.hxx")
        PyAthena.py_svc("GeoModelSvc", iface="IGeoModelSvc")
        store = PyAthena.py_svc("DetectorStore", iface="StoreGateSvc")
        messages = PyAthena.py_svc("MessageSvc", iface="IMessageSvc")
        cppyy.gbl.lorentzet_export.cells(store, messages, "cell_positions.txt")
        return PyAthena.StatusCode.Success


cfg = MainServicesCfg(flags)
cfg.merge(LArGMCfg(flags))
cfg.merge(TileGMCfg(flags))
algorithms = ComponentAccumulator()
algorithms.addEventAlgo(ExportCellPositions("ExportCellPositions"))
cfg.merge(algorithms)
sys.exit(cfg.run().isFailure())
PYTHON

cat >"${inputs}/export_cell_positions_inside.sh" <<INSIDE
unset KRB5CCNAME X509_USER_PROXY
export HOME=/w/inputs/home
cd /w/inputs
export ATLAS_LOCAL_ROOT_BASE=/cvmfs/atlas.cern.ch/repo/ATLASLocalRootBase
source "\${ATLAS_LOCAL_ROOT_BASE}/user/atlasLocalSetup.sh" -q
asetup Athena,${release} >asetup.log 2>&1
python export_cell_positions.py >export_cell_positions.log 2>&1
INSIDE

rm -f "${inputs}/cell_positions.txt"
status=0
apptainer exec --cleanenv --contain --no-home -B /cvmfs -B "${top}:/w" "${image}" \
    bash /w/inputs/export_cell_positions_inside.sh || status=$?
rm -rf "${inputs:?}/home" "${inputs}/export_cell_positions_inside.sh" \
    "${inputs}/export_cell_positions.py" "${inputs}/export_cell_positions.hxx" \
    "${inputs}/asetup.log" "${inputs}/.asetup.save" "${inputs}/hostnamelookup.tmp"
if [[ ${status} -ne 0 || ! -s "${inputs}/cell_positions.txt" ]]; then
    echo "The export failed (status ${status}); see inputs/export_cell_positions.log" >&2
    exit 1
fi

echo "Wrote inputs/cell_positions.txt"
