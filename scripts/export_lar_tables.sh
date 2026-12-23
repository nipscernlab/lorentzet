#!/usr/bin/env bash
# Exports the LAr tables of the reference simulation (issue #6). The LAr sensitive detectors of
# Athena take data from services that lorentzet does not run:
#   - the cell identifiers of LArEM_ID, LArHEC_ID and LArFCAL_ID (CaloIdManager), with which
#     LArG4SimpleSD turns the fields of a LArG4Identifier into the Identifier of a hit;
#   - the LAr detector parameters (LArGeo::VDetectorParameters, filled by LArGeo::RAL from the
#     geometry database) read by the EMB calculators;
#   - the HEC longitudinal blocks of HECDetectorManager, read by HECGeometry;
#   - the FCAL tube map (FCAL_ChannelMap), read by LArFCALCalculatorBase;
#   - the rows of the geometry database tables read by the EMEC calculators (EmecSamplingSep,
#     EmecGeometry, PresamplerPosition), with the same keys as the calculators use.
# This script builds the LAr geometry with Athena 25.0.62, runs those same services and writes
# what they hold, so that lorentzet loads the same values without them.
#
# Usage: scripts/export_lar_tables.sh
# Needs apptainer on the host and CVMFS mounted at /cvmfs.
# Writes inputs/lar_cells.txt and inputs/lar_geometry.txt.
set -euo pipefail

readonly release=25.0.62
readonly geometry=ATLAS-P2-RUN4-05-00-00
readonly conditions=OFLCOND-MC21-SDR-RUN4-05
readonly image=/cvmfs/atlas.cern.ch/repo/containers/fs/singularity/x86_64-almalinux9

top=$(git rev-parse --show-toplevel)
inputs="${top}/inputs"
mkdir -p "${inputs}/home"

# The C++ part reads the Athena objects and writes the tables, with every number in a form that
# reads back to the same bits (17 digits for double, 9 for float).
cat >"${inputs}/export_lar_tables.hxx" <<'CXX'
#include <climits>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "CaloIdentifier/CaloIdManager.h"
#include "CaloIdentifier/LArEM_ID.h"
#include "CaloIdentifier/LArFCAL_ID.h"
#include "CaloIdentifier/LArHEC_ID.h"
#include "GaudiKernel/Bootstrap.h"
#include "GaudiKernel/ISvcLocator.h"
#include "GeoModelInterfaces/IGeoDbTagSvc.h"
#include "GeoModelInterfaces/IGeoModelSvc.h"
#include "GeoModelUtilities/DecodeVersionKey.h"
#include "LArReadoutGeometry/FCAL_ChannelMap.h"
#include "LArReadoutGeometry/HECDetectorManager.h"
#include "LArReadoutGeometry/HECLongBlock.h"
#include "LArReadoutGeometry/HECRadialSegment.h"
#include "RDBAccessSvc/IRDBAccessSvc.h"
#include "RDBAccessSvc/IRDBRecord.h"
#include "RDBAccessSvc/IRDBRecordset.h"
#include "StoreGate/StoreGateSvc.h"

// The interface of LArGeoCode/VDetectorParameters.h, whose header the release does not install.
namespace LArGeo {
class VDetectorParameters {
  public:
    virtual ~VDetectorParameters() {}
    static const VDetectorParameters *GetInstance();
    virtual double GetValue(std::string_view, const int i0 = INT_MIN, const int i1 = INT_MIN,
                            const int i2 = INT_MIN, const int i3 = INT_MIN,
                            const int i4 = INT_MIN) const = 0;
};
} // namespace LArGeo

namespace lorentzet_export {

template <typename T> const T *retrieve(StoreGateSvc *store) {
    const T *object = nullptr;
    if (store->retrieve(object).isFailure() || object == nullptr) {
        throw std::runtime_error("object not found in the detector store");
    }
    return object;
}

void cells(StoreGateSvc *store, const char *path) {
    const CaloIdManager *manager = retrieve<CaloIdManager>(store);
    const LArEM_ID *em = manager->getEM_ID();
    const LArHEC_ID *hec = manager->getHEC_ID();
    const LArFCAL_ID *fcal = manager->getFCAL_ID();
    FILE *out = std::fopen(path, "w");
    std::fprintf(out, "# LAr cells of Athena 25.0.62 (LArEM_ID, LArHEC_ID, LArFCAL_ID)\n");
    std::fprintf(out, "# checks EM HEC FCAL (do_checks of each helper in the job)\n");
    std::fprintf(out, "# em BARREL_EC SAMPLING REGION ETA PHI COMPACT HASH\n");
    std::fprintf(out, "# hec POS_NEG SAMPLING REGION ETA PHI COMPACT HASH\n");
    std::fprintf(out, "# fcal POS_NEG MODULE ETA PHI COMPACT HASH\n");
    std::fprintf(out, "checks %d %d %d\n", em->do_checks() ? 1 : 0, hec->do_checks() ? 1 : 0,
                 fcal->do_checks() ? 1 : 0);
    for (const Identifier &id : em->channel_ids()) {
        const int f[5] = {em->barrel_ec(id), em->sampling(id), em->region(id), em->eta(id),
                          em->phi(id)};
        if (em->channel_id(f[0], f[1], f[2], f[3], f[4]) != id) {
            throw std::runtime_error("LArEM_ID does not round trip");
        }
        std::fprintf(out, "em %d %d %d %d %d %llu %u\n", f[0], f[1], f[2], f[3], f[4],
                     static_cast<unsigned long long>(id.get_compact()),
                     static_cast<unsigned int>(em->channel_hash(id)));
    }
    for (const Identifier &id : hec->channel_ids()) {
        const int f[5] = {hec->pos_neg(id), hec->sampling(id), hec->region(id), hec->eta(id),
                          hec->phi(id)};
        if (hec->channel_id(f[0], f[1], f[2], f[3], f[4]) != id) {
            throw std::runtime_error("LArHEC_ID does not round trip");
        }
        std::fprintf(out, "hec %d %d %d %d %d %llu %u\n", f[0], f[1], f[2], f[3], f[4],
                     static_cast<unsigned long long>(id.get_compact()),
                     static_cast<unsigned int>(hec->channel_hash(id)));
    }
    for (const Identifier &id : fcal->channel_ids()) {
        const int f[4] = {fcal->pos_neg(id), fcal->module(id), fcal->eta(id), fcal->phi(id)};
        if (fcal->channel_id(f[0], f[1], f[2], f[3]) != id) {
            throw std::runtime_error("LArFCAL_ID does not round trip");
        }
        std::fprintf(out, "fcal %d %d %d %d %llu %u\n", f[0], f[1], f[2], f[3],
                     static_cast<unsigned long long>(id.get_compact()),
                     static_cast<unsigned int>(fcal->channel_hash(id)));
    }
    std::fclose(out);
}

// The detector parameters read by LArBarrelCalculator, LArBarrelGeometry and
// LArStraightElectrodes; the indexed ones are read for each of the 15 folds.
void parameters(FILE *out) {
    const LArGeo::VDetectorParameters *p = LArGeo::VDetectorParameters::GetInstance();
    if (p == nullptr) {
        throw std::runtime_error("no LArGeo::VDetectorParameters instance");
    }
    const char *scalars[] = {"LArEMBAbsPhiFirst",
                             "LArEMBFiducialRmax",
                             "LArEMBMaxEtaAcceptance",
                             "LArEMBNeutFiberRadius",
                             "LArEMBRadiusInnerAccordion",
                             "LArEMBThickAbsGlue",
                             "LArEMBThickAbsIron",
                             "LArEMBThickAbsLead",
                             "LArEMBThickElecCopper",
                             "LArEMBThickElecKapton",
                             "LArEMBThinAbsGlue",
                             "LArEMBThinAbsIron",
                             "LArEMBThinAbsLead",
                             "LArEMBfiducialMothZmax",
                             "LArEMBfiducialMothZmin",
                             "LArEMBnoOFAccZigs",
                             "LArEMBnoOFPhysPhiCell",
                             "LArExpHallOutOfTimeCut"};
    for (const char *name : scalars) {
        std::fprintf(out, "parameter %s - %.17g\n", name, p->GetValue(name));
    }
    const int folds = static_cast<int>(p->GetValue("LArEMBnoOFAccZigs")) + 1;
    const char *indexed[] = {"LArEMBDeltaZigAngle", "LArEMBPhiAtCurvature",
                             "LArEMBRadiusAtCurvature"};
    for (const char *name : indexed) {
        for (int i = 0; i < folds; ++i) {
            std::fprintf(out, "parameter %s %d %.17g\n", name, i, p->GetValue(name, i));
        }
    }
}

void hec(StoreGateSvc *store, FILE *out) {
    const HECDetectorManager *manager = retrieve<HECDetectorManager>(store);
    for (unsigned int b = 0; b < manager->getNumBlocks(); ++b) {
        const HECLongBlock *block = manager->getBlock(b);
        std::fprintf(out, "hecblock %u %u %.17g %.17g %.17g %.17g %u\n", b,
                     block->getBlockNumber(), block->getDepth(), block->getInnerRadius(),
                     block->getOuterRadius(), block->getFrontPlateThickness(),
                     block->getNumRadialSegments());
        for (unsigned int s = 0; s < block->getNumRadialSegments(); ++s) {
            // The first segment of the blocks 1 to 4 does not exist (HECGeometry skips it).
            const HECRadialSegment *segment = block->getRadialSegment(s);
            if (segment == nullptr) {
                std::fprintf(out, "hecsegment %u %u none\n", b, s);
                continue;
            }
            std::fprintf(out, "hecsegment %u %u %.17g %.17g\n", b, s, segment->getMinVal(),
                         segment->getMaxVal());
        }
    }
}

// Each tube with its copy number, which is its order of insertion in FCAL_ChannelMap.
void fcal(StoreGateSvc *store, FILE *out) {
    const FCAL_ChannelMap *map = retrieve<FCAL_ChannelMap>(store);
    std::fprintf(out, "fcalinvert %d %d\n", map->invert_x() ? 1 : 0, map->invert_xy() ? 1 : 0);
    for (int sampling = 1; sampling <= 3; ++sampling) {
        const int size = static_cast<int>(map->tubemap_size(sampling));
        for (int copy = 0; copy < size; ++copy) {
            const auto tube = map->getTubeByCopyNumber(sampling, copy);
            const std::string hv = tube->second.getHVft().empty() ? "-" : tube->second.getHVft();
            std::fprintf(out, "fcaltube %d %d %u %u %.9g %.9g %s\n", sampling, copy, tube->first,
                         tube->second.get_tileName(), tube->second.x(), tube->second.y(),
                         hv.c_str());
        }
    }
}

void record(FILE *out, IRDBRecordset_ptr set, const std::string &table,
            const std::vector<std::string> &columns) {
    if (set->size() == 0) {
        throw std::runtime_error("empty table " + table);
    }
    for (unsigned int row = 0; row < set->size(); ++row) {
        for (const std::string &column : columns) {
            std::fprintf(out, "record %s %u %s %.17g\n", table.c_str(), row, column.c_str(),
                         (*set)[row]->getDouble(column));
        }
    }
}

// The tables and keys of EnergyCalculator::initialize and PresamplerGeometry::initialize.
void records(FILE *out) {
    ISvcLocator *locator = Gaudi::svcLocator();
    SmartIF<IGeoModelSvc> geoModel{locator->service("GeoModelSvc")};
    SmartIF<IGeoDbTagSvc> geoDbTag{locator->service("GeoDbTagSvc")};
    SmartIF<IRDBAccessSvc> access{locator->service(geoDbTag->getParamSvcName())};
    DecodeVersionKey larVersionKey(&(*geoModel), "LAr");
    std::string larKey;
    std::string larNode;
    if (geoDbTag->getSqliteReader() == nullptr) {
        larKey = larVersionKey.tag();
        larNode = larVersionKey.node();
    }
    std::fprintf(out, "larkey %s %s\n", larKey.empty() ? "-" : larKey.c_str(),
                 larNode.empty() ? "-" : larNode.c_str());
    std::vector<std::string> separations;
    for (int i = 0; i < 7; ++i) {
        separations.push_back("ZIW_" + std::to_string(i));
    }
    for (int i = 0; i < 44; ++i) {
        separations.push_back("ZSEP12_" + std::to_string(i));
    }
    for (int i = 0; i < 22; ++i) {
        separations.push_back("ZSEP23_" + std::to_string(i));
    }
    record(out, access->getRecordsetPtr("EmecSamplingSep", larKey, larNode), "EmecSamplingSep",
           separations);
    record(out, access->getRecordsetPtr("EmecGeometry", larKey, larNode), "EmecGeometry",
           {"GAP0"});
    IRDBRecordset_ptr presampler =
        access->getRecordsetPtr("PresamplerPosition", geoModel->atlasVersion(), "ATLAS");
    if (presampler->size() == 0) {
        presampler = access->getRecordsetPtr("PresamplerPosition", "PresamplerPosition-00");
    }
    record(out, presampler, "PresamplerPosition", {"RMIN", "RMAX", "TCK", "ZPOS"});
}

void geometry(StoreGateSvc *store, const char *path) {
    FILE *out = std::fopen(path, "w");
    std::setvbuf(out, nullptr, _IOLBF, 0);
    std::fprintf(out, "# LAr geometry data of Athena 25.0.62 read by the LAr calculators\n");
    std::fprintf(out, "# parameter NAME INDEX VALUE (LArGeo::VDetectorParameters, - for none)\n");
    std::fprintf(out, "# hecblock INDEX NUMBER DEPTH R_INNER R_OUTER FRONT_PLATE SEGMENTS\n");
    std::fprintf(out, "# hecsegment BLOCK SEGMENT MIN MAX, or none (HECDetectorManager)\n");
    std::fprintf(out, "# fcalinvert X XY, fcaltube SAMPLING COPY KEY TILE X Y HV\n");
    std::fprintf(out, "# larkey TAG NODE, record TABLE ROW COLUMN VALUE (geometry database)\n");
    parameters(out);
    std::fprintf(stderr, "lorentzet: hec\n");
    hec(store, out);
    std::fprintf(stderr, "lorentzet: fcal\n");
    fcal(store, out);
    std::fprintf(stderr, "lorentzet: records\n");
    records(out);
    std::fclose(out);
}

} // namespace lorentzet_export
CXX

cat >"${inputs}/export_lar_tables.py" <<PYTHON
import sys

import cppyy
from AthenaConfiguration.AllConfigFlags import initConfigFlags
from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.Enums import ProductionStep
from AthenaConfiguration.MainServicesConfig import MainServicesCfg
from AthenaPython import PyAthena
from Campaigns import MC23PhaseIISimulation
from LArGeoAlgsNV.LArGMConfig import LArGMCfg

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
# The tables do not depend on the LAr alignment, which moves the GeoModel volumes (lorentzet
# applies it to the world it builds, scripts/export_lar_alignment.sh), so the job does not read it.
flags.LAr.doAlign = False
flags.lock()


class ExportLarTables(PyAthena.Alg):
    """Writes the LAr tables from the Athena services."""

    def initialize(self):
        for library in ("libCaloIdentifier.so", "libLArReadoutGeometry.so",
                        "libLArGeoCode.so", "libGeoModelUtilities.so"):
            cppyy.load_library(library)
        cppyy.include("export_lar_tables.hxx")
        PyAthena.py_svc("GeoModelSvc", iface="IGeoModelSvc")
        store = PyAthena.py_svc("DetectorStore", iface="StoreGateSvc")
        cppyy.gbl.lorentzet_export.cells(store, "lar_cells.txt")
        cppyy.gbl.lorentzet_export.geometry(store, "lar_geometry.txt")
        return PyAthena.StatusCode.Success


cfg = MainServicesCfg(flags)
cfg.merge(LArGMCfg(flags))
algorithms = ComponentAccumulator()
algorithms.addEventAlgo(ExportLarTables("ExportLarTables"))
cfg.merge(algorithms)
sys.exit(cfg.run().isFailure())
PYTHON

# The status of this script is the status of the export, its last command.
cat >"${inputs}/export_lar_tables_inside.sh" <<INSIDE
unset KRB5CCNAME X509_USER_PROXY
export HOME=/w/inputs/home
cd /w/inputs
export ATLAS_LOCAL_ROOT_BASE=/cvmfs/atlas.cern.ch/repo/ATLASLocalRootBase
source "\${ATLAS_LOCAL_ROOT_BASE}/user/atlasLocalSetup.sh" -q
asetup Athena,${release} >asetup.log 2>&1
python export_lar_tables.py >export_lar_tables.log 2>&1
INSIDE

rm -f "${inputs}/lar_cells.txt" "${inputs}/lar_geometry.txt"
status=0
apptainer exec --cleanenv --contain --no-home -B /cvmfs -B "${top}:/w" "${image}" \
    bash /w/inputs/export_lar_tables_inside.sh || status=$?
rm -rf "${inputs:?}/home" "${inputs}/export_lar_tables_inside.sh" "${inputs}/export_lar_tables.py" \
    "${inputs}/export_lar_tables.hxx" "${inputs}/asetup.log" "${inputs}/.asetup.save" \
    "${inputs}/hostnamelookup.tmp"
if [[ ${status} -ne 0 || ! -s "${inputs}/lar_cells.txt" ||
    ! -s "${inputs}/lar_geometry.txt" ]]; then
    echo "The export failed (status ${status}); see inputs/export_lar_tables.log" >&2
    exit 1
fi

echo "Wrote inputs/lar_cells.txt and inputs/lar_geometry.txt"
