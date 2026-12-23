#!/usr/bin/env python3
"""Reads a lorentzet hits file with uproot, without ROOT or Athena (issue #7).

Prints the hits of each event in the lines that lorentzet-simulate prints. With --layout it prints
the layout of the file instead: the tree, its settings and its branches with their classes and the
checksums of the class layouts. With --hashes it prints the range of the LAr cell hashes of each
collection. The LAr energies are packed by the 18 bit compressor of Athena (CxxUtils/Compressor)
and the LAr times keep the upper 16 bits of their float; expand_energies and expand_times undo that.

Usage: scripts/read_hits.py [--layout | --hashes] FILE
"""

import argparse
import sys

import numpy as np
import uproot

TREE = "CollectionTree"
LAR_COLLECTIONS = ("LArHitEMB", "LArHitEMEC", "LArHitFCAL", "LArHitHEC")
TILE_COLLECTION = "TileHitVec"
CLASSES = ("LArHitContainer_p2", "TileHitVector_p1", "TileHit_p1")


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


def layout(file: uproot.ReadOnlyDirectory, tree: uproot.TTree) -> None:
    """Prints the layout of the file, the part that does not depend on the events."""
    print(f"tree {tree.name} {tree.title!r}")
    print(f"compression {file.file.fCompress}")
    print(f"auto flush {tree.member('fAutoFlush')}")
    for branch in tree.branches:
        split = branch.member("fSplitLevel")
        print(f"branch {branch.name} {branch.streamer.typename} split {split}")
    for name in CLASSES:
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
    parser.add_argument("file")
    arguments = parser.parse_args()
    with uproot.open(arguments.file) as file:
        tree = file[TREE]
        if arguments.layout:
            layout(file, tree)
        elif arguments.hashes:
            hashes(tree)
        else:
            report(tree)
    return 0


if __name__ == "__main__":
    sys.exit(main())
