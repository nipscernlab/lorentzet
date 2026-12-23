#!/usr/bin/env bash
# Exports the Tile lookup of the reference simulation (issue #5). The Tile sensitive detector of
# Athena maps each scintillator to its cell through TileGeoG4LookupBuilder, which reads the Tile
# tables of the geometry database (TileDddbManager), the cell dimensions and the cell elements of
# TileDetDescrManager, and the TileID helper. This script runs that same builder of Athena 25.0.62
# (libAtlasGeant4Lib) and writes what it builds, with the identifier of every Tile PMT from TileID,
# and the U-shape of the scintillator response from TileDetectorTool, so that lorentzet loads the
# same lookup without the Athena services.
#
# Usage: scripts/export_tile_lookup.sh
# Needs apptainer on the host and CVMFS mounted at /cvmfs.
# Writes inputs/tile_lookup.txt.
set -euo pipefail

readonly release=25.0.62
readonly geometry=ATLAS-P2-RUN4-05-00-00
readonly conditions=OFLCOND-MC21-SDR-RUN4-05
readonly image=/cvmfs/atlas.cern.ch/repo/containers/fs/singularity/x86_64-almalinux9

top=$(git rev-parse --show-toplevel)
inputs="${top}/inputs"
mkdir -p "${inputs}/home"

cat >"${inputs}/export_tile_lookup.py" <<PYTHON
import sys

import cppyy
from AthenaConfiguration.AllConfigFlags import initConfigFlags
from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.Enums import ProductionStep
from AthenaConfiguration.MainServicesConfig import MainServicesCfg
from AthenaPython import PyAthena
from Campaigns import MC23PhaseIISimulation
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
flags.lock()

# The sections of TileDddbManager::TileSections, in their order.
SECTIONS = {1: "BARREL", 2: "EBARREL", 3: "PLUG1", 4: "PLUG2", 5: "PLUG3", 6: "PLUG4"}


def ints(values):
    return " ".join(str(v) for v in values)


class ExportTileLookup(PyAthena.Alg):
    """Builds the Tile lookup with the Athena builder and writes it."""

    def initialize(self):
        cppyy.load_library("libAtlasGeant4Lib.so")
        cppyy.include("TileGeoG4SD/TileGeoG4LookupBuilder.hh")
        cppyy.include("CaloIdentifier/TileID.h")
        cppyy.include("StoreGate/StoreGateSvc.h")
        cppyy.include("GeoModelInterfaces/IGeoModelSvc.h")
        PyAthena.py_svc("GeoModelSvc", iface="IGeoModelSvc")
        detector_store = PyAthena.py_svc("DetectorStore", iface="StoreGateSvc")
        builder = cppyy.gbl.TileGeoG4LookupBuilder(detector_store, 0)
        builder.BuildLookup(False)

        lines = [
            "# Tile lookup of Athena ${release} for ${geometry} (TileGeoG4LookupBuilder)",
            "# section KEY NAME modules periods scintillators physical physical_negative",
            "# sample KEY INDEX first_row last_row",
            "# cell KEY SAMPLE INDEX detector cell_num tower sample sin_theta r first_row"
            " last_row pmts z_min z_max z_min2 z_max2 tiles_in_row... ; holes...",
            "# scin KEY INDEX SAMPLE CELL (cell of each scintillator, -1 for none)",
            "# npmt NAME SIDE then 64 numbers of PMTs per module",
            "# pmt SECTION SIDE MODULE TOWER SAMPLE PMT COMPACT_ID",
            "# ushape VALUE (TileDetectorTool::uShape, read by TileGeoG4SDCalc)",
        ]
        TileSections = cppyy.gbl.TileDddbManager.TileSections
        for key, name in SECTIONS.items():
            section = builder.GetSection(TileSections(key))
            if not section:
                continue
            lines.append(
                f"section {key} {name} {section.nrOfModules} {section.nrOfPeriods}"
                f" {section.nrOfScintillators} {section.nrOfPhysicalSections}"
                f" {section.nrOfPhysicalSections_negative}"
            )
            where = {}
            for s, sample in enumerate(section.samples):
                lines.append(f"sample {key} {s} {sample.firstRow} {sample.lastRow}")
                for c, cell in enumerate(sample.cells):
                    where[int(cppyy.ll.addressof(cell))] = (s, c)
                    lines.append(
                        f"cell {key} {s} {c} {cell.detector} {cell.cellNum} {cell.tower}"
                        f" {cell.sample} {cell.sinTh!r} {cell.r!r} {cell.firstRow}"
                        f" {cell.lastRow} {cell.nrOfPMT} {cell.zMin!r} {cell.zMax!r}"
                        f" {cell.zMin2!r} {cell.zMax2!r} {ints(cell.nrOfTilesInRow)}"
                        f" ; {ints(cell.holes)}"
                    )
            for n in range(section.nrOfScintillators):
                cell = section.ScinToCell(n)
                s, c = where.get(int(cppyy.ll.addressof(cell)), (-1, -1)) if cell else (-1, -1)
                lines.append(f"scin {key} {n} {s} {c}")
        for name, method in (("C10", "TileGeoG4npmtC10"), ("D4", "TileGeoG4npmtD4"),
                             ("E5", "TileGeoG4npmtE5")):
            for side in range(2):
                values = [getattr(builder, method)(side, module) for module in range(64)]
                lines.append(f"npmt {name} {side} {ints(values)}")

        cppyy.cppdef(
            "const TileID* lorentzetTileID(StoreGateSvc* store) {"
            " const TileID* helper = nullptr;"
            " return store->retrieve(helper).isSuccess() ? helper : nullptr; }"
        )
        tile_id = cppyy.gbl.lorentzetTileID(detector_store)
        if not tile_id:
            raise RuntimeError("TileID helper not found in the detector store")
        for pmt in tile_id.pmt_ids():
            fields = [tile_id.section(pmt), tile_id.side(pmt), tile_id.module(pmt),
                      tile_id.tower(pmt), tile_id.sample(pmt), tile_id.pmt(pmt)]
            if tile_id.pmt_id(*fields) != pmt:
                raise RuntimeError(f"TileID does not round trip for {fields}")
            lines.append(f"pmt {ints(fields)} {pmt.get_compact()}")

        cppyy.include("TileGeoModel/TileDetectorTool.h")
        cppyy.cppdef(
            "int lorentzetTileUshape(IGeoModelSvc* service) {"
            " const auto* tool = dynamic_cast<const TileDetectorTool*>("
            " service->getTool(\\"TileDetectorTool\\"));"
            " return tool ? tool->uShape() : 0; }"
        )
        geo_model = PyAthena.py_svc("GeoModelSvc", iface="IGeoModelSvc")
        lines.append(f"ushape {cppyy.gbl.lorentzetTileUshape(geo_model)}")

        with open("tile_lookup.txt", "w") as handle:
            handle.write("\\n".join(lines) + "\\n")
        return PyAthena.StatusCode.Success


cfg = MainServicesCfg(flags)
cfg.merge(TileGMCfg(flags))
algorithms = ComponentAccumulator()
algorithms.addEventAlgo(ExportTileLookup("ExportTileLookup"))
cfg.merge(algorithms)
sys.exit(cfg.run().isFailure())
PYTHON

# The status of this script is the status of the export, its last command.
cat >"${inputs}/export_tile_lookup_inside.sh" <<INSIDE
unset KRB5CCNAME X509_USER_PROXY
export HOME=/w/inputs/home
cd /w/inputs
export ATLAS_LOCAL_ROOT_BASE=/cvmfs/atlas.cern.ch/repo/ATLASLocalRootBase
source "\${ATLAS_LOCAL_ROOT_BASE}/user/atlasLocalSetup.sh" -q
asetup Athena,${release} >asetup.log 2>&1
python export_tile_lookup.py >export_tile_lookup.log 2>&1
INSIDE

rm -f "${inputs}/tile_lookup.txt"
status=0
apptainer exec --cleanenv --contain --no-home -B /cvmfs -B "${top}:/w" "${image}" \
    bash /w/inputs/export_tile_lookup_inside.sh || status=$?
rm -rf "${inputs:?}/home" "${inputs}/export_tile_lookup_inside.sh" "${inputs}/export_tile_lookup.py" \
    "${inputs}/asetup.log" "${inputs}/.asetup.save" "${inputs}/hostnamelookup.tmp"
if [[ ${status} -ne 0 || ! -s "${inputs}/tile_lookup.txt" ]]; then
    echo "The export failed (status ${status}); see inputs/export_tile_lookup.log" >&2
    exit 1
fi

echo "Wrote inputs/tile_lookup.txt"
