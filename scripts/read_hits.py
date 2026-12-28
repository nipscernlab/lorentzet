#!/usr/bin/env python3
"""Reads a lorentzet hits file with uproot, without ROOT or Athena (issue #7).

Prints the hits of each event in the lines that lorentzet-simulate prints. With --layout it prints
the layout of the file instead: the tree, its settings and its branches with their classes and the
checksums of the class layouts, those of the truth record included when the file has one. With
--hashes it prints the range of the LAr cell hashes of each collection. With --truth it prints the
input of the simulation that the file records (issue #8): every field of the event information, the
first vertex of each event and the barcode, PDG code, status and momentum of each particle of the
generator, in the lines that lorentzet-read-evnt --event-info, --vertices and --particles print for
the truth record of an ATLAS HITS file. With --simulation it prints what the simulation added to
the truth record (issue #21), in the lines that lorentzet-read-evnt --simulation prints. The LAr
energies are packed by the 18 bit compressor of
Athena (CxxUtils/Compressor) and the LAr times keep the upper 16 bits of their float;
expand_energies and expand_times undo that.

Usage: scripts/read_hits.py [--layout | --hashes | --truth | --simulation] FILE
"""

from __future__ import annotations

import argparse
import sys
from typing import TYPE_CHECKING

import numpy as np

# uproot is imported where a file is opened, so that scripts/validate.py can take the unpacking
# functions from here in the Athena environment, which has ROOT but not uproot.
if TYPE_CHECKING:
    import uproot

TREE = "CollectionTree"
LAR_COLLECTIONS = ("LArHitEMB", "LArHitEMEC", "LArHitFCAL", "LArHitHEC")
TILE_COLLECTION = "TileHitVec"
CLASSES = ("LArHitContainer_p2", "TileHitVector_p1", "TileHit_p1")
TRUTH = "McEventCollection_p6_TruthEvent"
TRUTH_CLASSES = ("McEventCollection_p6", "GenEvent_p6", "GenVertex_p6", "GenParticle_p6")
# The fields of the event information, in the order of lorentzet::io::EventInfo.
EVENT_INFO = (
    "runNumber",
    "eventNumber",
    "lumiBlock",
    "timeStamp",
    "eventTypeBitmask",
    "mcChannelNumber",
    "mcEventNumber",
    "mcEventWeights",
    "actualInteractionsPerCrossing",
    "averageInteractionsPerCrossing",
    "beamPosX",
    "beamPosY",
    "beamPosZ",
    "beamPosSigmaX",
    "beamPosSigmaY",
    "beamPosSigmaZ",
    "beamPosSigmaXY",
    "beamTiltXZ",
    "beamTiltYZ",
    "beamStatus",
)
# HepMC::SIM_BARCODE_THRESHOLD of Athena (TruthUtils/MagicNumbers.h): particles and vertices
# above it were added by the simulation.
SIM_BARCODE_THRESHOLD = 200000
# The other constants of the simulation in the truth record, from the same header.
SIM_REGENERATION_INCREMENT = 1000000
SIM_STATUS_INCREMENT = 100000
SIM_STATUS_THRESHOLD = 20000


def expand_energies(words: np.ndarray) -> np.ndarray:
    """Unpacks LArHitContainer_p2::m_energy, as Compressor::expandToFloat does in Athena.

    The first word holds the number of values, the number of bits per value and whether the sign
    was dropped; the values follow as a stream of bit fields, from the most significant bit, each
    the upper bits of a float.
    """
    words = np.asarray(words, dtype=np.uint64)
    if words.size == 0:
        return np.zeros(0, dtype=np.float32)
    header = int(words[0])
    sign = header & 1
    bits = (header >> 1) & 63
    count = (header >> 7) & 0xFFFFFFF
    width = bits - 1 if sign else bits
    stream = np.append(words[1:], np.uint64(0))
    positions = np.arange(count, dtype=np.uint64) * np.uint64(width)
    index = positions // np.uint64(32)
    offset = positions % np.uint64(32)
    pair = (stream[index] << np.uint64(32)) | stream[index + np.uint64(1)]
    fields = (pair >> (np.uint64(64 - width) - offset)) & np.uint64((1 << width) - 1)
    return (fields << np.uint64(32 - bits)).astype(np.uint32).view(np.float32)


def expand_times(shorts: np.ndarray) -> np.ndarray:
    """Unpacks LArHitContainer_p2::m_time, as Compressor::expandFromUStoFloat does in Athena."""
    shorts = np.asarray(shorts, dtype=np.uint32)
    return (shorts << np.uint32(16)).view(np.float32)


def report(tree: uproot.TTree) -> None:
    """Prints the number of hits and their energy for each collection and event."""
    lar = {name: tree[f"LArHitContainer_p2_{name}"].array() for name in LAR_COLLECTIONS}
    tile = tree[f"TileHitVector_p1_{TILE_COLLECTION}"].array()
    for event in range(tree.num_entries):
        for name in LAR_COLLECTIONS:
            container = lar[name][event]
            energies = expand_energies(np.asarray(container["m_energy"]))
            hits = len(container["m_channelHash"])
            # Summed in the order of the file, as lorentzet-read-hits sums them.
            energy = sum(float(value) for value in energies)
            print(f"event {event}: {hits} {name} hits, energy {energy:g} MeV")
        hits = tile[event]["m_cont"]
        energy = sum(float(value) for hit in hits["m_cont.m_energy"] for value in hit)
        count = len(hits["m_cont.m_channelID"])
        print(f"event {event}: {count} Tile hits, energy {energy:g} MeV")


def hashes(tree: uproot.TTree) -> None:
    """Prints the lowest and highest cell hash of each LAr collection over the file.

    LArHitContainer_p2 stores the CaloCell_ID hash of each hit as the difference from the previous
    one, the hits sorted by hash.
    """
    for name in LAR_COLLECTIONS:
        cells = [
            np.cumsum(np.asarray(differences, dtype=np.int64))
            for differences in tree[f"LArHitContainer_p2_{name}/m_channelHash"].array()
            if len(differences) > 0
        ]
        if cells:
            every = np.concatenate(cells)
            print(f"{name} {every.min()} {every.max()}")
        else:
            print(f"{name} none")


def number(value) -> str:
    """Formats a value as the C++ readers print it: integers as they are, floats with 9 digits."""
    if isinstance(value, (np.floating, float)):
        return f"{float(value):.9g}"
    return str(int(value))


def truth(tree: uproot.TTree) -> None:
    """Prints the event information, the first vertex and the generator particles of each event."""
    info = {field: tree[f"EventInfo_{field}"].array(library="np") for field in EVENT_INFO}
    vertices = f"{TRUTH}/m_genVertices/m_genVertices."
    position = [tree[vertices + m].array(library="np") for m in ("m_x", "m_y", "m_z", "m_t")]
    particles = f"{TRUTH}/m_genParticles/m_genParticles."
    members = ("m_barcode", "m_pdgId", "m_status", "m_px", "m_py", "m_pz")
    columns = [tree[particles + m].array(library="np") for m in members]
    for event in range(tree.num_entries):
        for field in EVENT_INFO:
            value = info[field][event]
            if field == "mcEventWeights":
                text = "".join(f" {number(np.float32(weight))}" for weight in value)
                print(f"info {event} {field}{text}")
            else:
                print(f"info {event} {field} {number(value)}")
        if len(position[0][event]) > 0:
            first = " ".join(number(column[event][0]) for column in position)
            print(f"event {event}: first vertex {first}")
        for barcode, pdg, status, px, py, pz in zip(
            *(column[event] for column in columns), strict=True
        ):
            if barcode > SIM_BARCODE_THRESHOLD:
                continue
            momentum = " ".join(number(value) for value in (px, py, pz))
            print(f"particle {event} {barcode} {pdg} {status} {momentum}")


def simulation(tree: uproot.TTree) -> None:
    """Prints the vertices and particles that the simulation added to the truth record.

    The file keeps the statuses of the old scheme, as the Athena converter writes them; they are
    printed in the new scheme, as the converter reads them back (HepMC::new_vertex_status_from_old
    and HepMC::new_particle_status_from_old of TruthUtils/MagicNumbers.h).
    """
    vertices = f"{TRUTH}/m_genVertices/m_genVertices."
    vertex_members = ("m_barcode", "m_id", "m_x", "m_y", "m_z", "m_t")
    vertex_columns = [tree[vertices + m].array(library="np") for m in vertex_members]
    particles = f"{TRUTH}/m_genParticles/m_genParticles."
    particle_members = ("m_barcode", "m_pdgId", "m_status", "m_px", "m_py", "m_pz")
    particle_columns = [tree[particles + m].array(library="np") for m in particle_members]
    for event in range(tree.num_entries):
        for barcode, status, x, y, z, t in zip(
            *(column[event] for column in vertex_columns), strict=True
        ):
            if barcode >= -SIM_BARCODE_THRESHOLD:
                continue
            position = " ".join(number(value) for value in (x, y, z, t))
            print(f"simulation vertex {event} {barcode} {status + SIM_STATUS_THRESHOLD} {position}")
        for barcode, pdg, status, px, py, pz in zip(
            *(column[event] for column in particle_columns), strict=True
        ):
            if barcode <= SIM_BARCODE_THRESHOLD:
                continue
            generations = barcode // SIM_REGENERATION_INCREMENT
            secondary = barcode % SIM_REGENERATION_INCREMENT > SIM_BARCODE_THRESHOLD
            status += SIM_STATUS_INCREMENT * generations
            status += SIM_STATUS_THRESHOLD if secondary else 0
            momentum = " ".join(number(value) for value in (px, py, pz))
            print(f"simulation particle {event} {barcode} {pdg} {status} {momentum}")


def layout(file: uproot.ReadOnlyDirectory, tree: uproot.TTree) -> None:
    """Prints the layout of the file, the part that does not depend on the events."""
    print(f"tree {tree.name} {tree.title!r}")
    print(f"compression {file.file.fCompress}")
    print(f"auto flush {tree.member('fAutoFlush')}")
    for branch in tree.branches:
        split = branch.member("fSplitLevel")
        # Branches of plain leaves, as those of the event information, have no streamer.
        typename = branch.streamer.typename if branch.streamer else branch.typename
        print(f"branch {branch.name} {typename} split {split}")
    classes = CLASSES + (TRUTH_CLASSES if TRUTH in tree else ())
    for name in classes:
        info = file.file.streamer_named(name)
        members = ", ".join(f"{element.typename} {element.name}" for element in info.elements)
        checksum = info.member("fCheckSum")
        print(f"class {name} version {info.class_version} checksum {checksum}")
        print(f"  {members}")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    choice = parser.add_mutually_exclusive_group()
    choice.add_argument("--layout", action="store_true", help="print the layout of the file")
    choice.add_argument("--hashes", action="store_true", help="print the range of LAr cell hashes")
    choice.add_argument("--truth", action="store_true", help="print the input of the simulation")
    choice.add_argument(
        "--simulation", action="store_true", help="print what the simulation added to the truth"
    )
    parser.add_argument("file")
    arguments = parser.parse_args()
    import uproot

    with uproot.open(arguments.file) as file:
        tree = file[TREE]
        if arguments.layout:
            layout(file, tree)
        elif arguments.hashes:
            hashes(tree)
        elif arguments.truth:
            truth(tree)
        elif arguments.simulation:
            simulation(tree)
        else:
            report(tree)
    return 0


if __name__ == "__main__":
    sys.exit(main())
