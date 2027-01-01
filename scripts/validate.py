#!/usr/bin/env python3
"""Compares the calorimeter hits of two hits files in distribution (issue #9).

The reference is the HITS file of Athena and the candidate that of lorentzet, simulated from the
same EVNT events; their random numbers differ, so the hits are compared in distribution, never event
by event. Nine histograms are those of CaloHitAnalysis of Athena 25.0.62
(Simulation/Tools/HitAnalysis), with its binning, filled the same way: one entry per LAr hit, at the
position of its cell, and one per Tile hit, with the energies and the times of the hit summed. The
cell positions are those that CaloHitAnalysis reads, written by scripts/export_cell_positions.sh.
Three are added: the time of the hits to 50 ns and to 1 us, and the energy of each cell summed in an
event. Added to them, per calorimeter sampling: the number of hits and the energy of each event, the
energy of each cell summed over its hits in an event, and the time of each LAr hit and of each time
bin of a Tile hit, with the fraction of them later than 150 ns.

Each per-event quantity is compared with the two-sample Kolmogorov test. The ratio of the means,
candidate over reference, carries its statistical error with the events paired, since both files
simulate the same events: the standard error of the candidate minus the ratio times the reference,
event by event, over the mean of the reference.

The binned Kolmogorov test of ROOT takes every entry as independent, and the hits of one shower are
not: they fall together, so its probability would come out too small. Each pair of histograms gets
instead a probability with the event as the unit (issue #44). The two files hold the same EVNT
events in the same order, so a permutation swaps the two members of each pair of events with
probability one half; the probability is the fraction of the permutations, the measured arrangement
counted among them, whose Kolmogorov distance between the two summed histograms is at least the
measured one. The script stops if the two files do not hold the same events: the number and the
generator particles of each event, in the truth record, must be the same in both.

One calorimeter can hide in the sum of all of them, as the Tile does with 1 to 2 % of the hits, so
the histograms of the energy, the position and the time of the hits and of the energy of each cell
are also compared for each calorimeter on its own (issue #72).

The acceptance rule (issue #48) takes as tests the histograms, those of each calorimeter included,
with the probability of the event-unit test, and the ratios of the hits and of the energy of each
sampling, with the two-sided normal probability of their departure from one. The comparison passes
when no test has a probability below 0.05 over the number of tests, so that a simulation equal to
the reference fails about once in twenty. The rule applies from 1000 paired events up. A histogram
or a sampling that only one of the files fills is a difference like any other: its probability is
that of the hits of all its events falling on the same side by chance.

The HITS files of Athena keep their branches unsplit, which uproot does not read, so both files are
read with ROOT, in the environment of Athena 25.0.62 that scripts/run.sh sets up, which also has
NumPy, SciPy and Matplotlib; the hits files of lorentzet stay readable with uproot alone
(scripts/read_hits.py). Writes summary.txt and the figures to the output directory.

Usage: scripts/run.sh python scripts/validate.py [--cells FILE] [--output DIR] [--events N]
       [--permutations N] [--seed N] [--require-pass] REFERENCE CANDIDATE
"""

import argparse
import math
import pathlib
import sys

import cppyy
import matplotlib
import numpy as np
import ROOT
from read_hits import (
    LAR_COLLECTIONS,
    SIM_BARCODE_THRESHOLD,
    TILE_COLLECTION,
    TREE,
    TRUTH,
    expand_energies,
    expand_times,
)
from scipy import stats

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402

# The samplings of CaloSampling, by index.
SAMPLINGS = (
    "PreSamplerB", "EMB1", "EMB2", "EMB3", "PreSamplerE", "EME1", "EME2", "EME3",
    "HEC0", "HEC1", "HEC2", "HEC3", "TileBar0", "TileBar1", "TileBar2", "TileGap1",
    "TileGap2", "TileGap3", "TileExt0", "TileExt1", "TileExt2", "FCAL0", "FCAL1", "FCAL2",
)  # fmt: skip
# The calorimeters, by the range of their samplings, and the histograms compared for each of them.
CALORIMETERS = {
    "EMB": (0, 4), "EMEC": (4, 8), "HEC": (8, 12), "Tile": (12, 21), "FCAL": (21, 24),
}  # fmt: skip
CALORIMETER_HISTOGRAMS = (
    "cell_e", "cell_eta", "cell_phi", "cell_radius", "time", "time_long", "cell_sum_log",
)  # fmt: skip
LATE = 150.0  # ns
# The acceptance rule: the probability that a simulation equal to the reference fails, shared by
# the tests, and the events from which the rule applies.
FAILURE_PROBABILITY = 0.05
ACCEPTANCE_EVENTS = 1000
BATCH = 1000  # permutations drawn at a time
PI = 3.1416  # the edge that CaloHitAnalysis uses for phi
# name: (bins, low, high, quantity, weight), as CaloHitAnalysis::initialize books them.
HISTOGRAMS = {
    "cell_e": (100, 0.0, 500.0, "e", None),
    "cell_eta": (50, -5.0, 5.0, "eta", None),
    "cell_phi": (50, -PI, PI, "phi", None),
    "cell_radius": (100, 0.0, 6000.0, "r", None),
    "cell_layer": (24, -0.5, 23.5, "layer", None),
    "cell_eta_Eweight": (50, -5.0, 5.0, "eta", "e"),
    "cell_phi_Eweight": (50, -PI, PI, "phi", "e"),
    "cell_radius_Eweight": (100, 0.0, 6000.0, "r", "e"),
    "cell_layer_Eweight": (24, -0.5, 23.5, "layer", "e"),
}
# Views that CaloHitAnalysis books only in two dimensions or not at all: the hit time with the time
# axis of its h_Calo_time_e, the hit time to 1 us, and the energy of each cell summed in an event.
# Its two-dimensional histograms (xy, zr, eta-phi, time and position against energy) are left out
# (docs/reproduce.md, D44).
EXTRA = {
    "time": (100, 0.0, 50.0, "t", None),
    "time_long": (200, 0.0, 1000.0, "t", None),
    "cell_sum_log": (60, -3.0, 3.0, "log_e", None),
}


def read_cells(path: pathlib.Path):
    """Reads the cell positions: arrays by LAr cell hash, and a dict by Tile PMT identifier."""
    lar = {}
    tile = {}
    lines = path.read_text().splitlines()
    if not lines or lines[-1] != f"# end {len(lines) - 1}":
        sys.exit(f"validate.py: {path} is not complete; run scripts/export_cell_positions.sh")
    for line in lines:
        if line.startswith("#"):
            continue
        fields = line.split()
        if fields[0] == "lar":
            key, sampling, eta, phi, r, x, y, z = fields[1:]
            cell = int(key)
            lar[int(key)] = (int(sampling), float(eta), float(phi), float(r), cell)
        else:
            key, cell, sampling, eta, phi, r, x, y, z = fields[1:]
            # The Tile cells are told apart from the LAr ones by a negative key.
            tile[int(key)] = (int(sampling), float(eta), float(phi), float(r), -1 - int(cell))
    size = max(lar) + 1
    table = np.full((size, 5), np.nan)
    for key, row in lar.items():
        table[key] = row
    return table, tile


class Accumulator:
    """Histograms and per-event quantities of one file, or of one calorimeter of it."""

    def __init__(self, split: bool = True):
        self.calorimeters = {name: Accumulator(split=False) for name in CALORIMETERS if split}
        self.identities = []  # per event, its number and a hash of its generator particles
        self.histograms = {
            name: np.zeros(bins + 2) for name, (bins, *_rest) in (HISTOGRAMS | EXTRA).items()
        }
        self.per_event = {name: [] for name in self.histograms}  # the same, event by event
        self.events = 0
        self.no_cell = 0  # Tile hits whose PMT has no cell
        self.hits = []  # per event, per sampling
        self.energy = []  # per event, per sampling
        self.late = np.zeros(len(SAMPLINGS))
        self.all = np.zeros(len(SAMPLINGS))

    def fill(self, name, values, weights=None):
        bins, low, high, *_rest = (HISTOGRAMS | EXTRA)[name]
        index = np.floor((values - low) / (high - low) * bins).astype(np.int64) + 1
        index = np.clip(index, 0, bins + 1)
        np.add.at(self.histograms[name], index, 1.0 if weights is None else weights)

    def event(self, layer, energy, cell, position, time_layer, time):
        """Adds the hits of one event.

        Per hit: sampling, energy, cell and position (eta, phi, r). The times come per LAr hit and
        per time bin of a Tile hit, each with its sampling, since the sum of the times of a Tile
        hit that CaloHitAnalysis takes is not a time.
        """
        before = {name: histogram.copy() for name, histogram in self.histograms.items()}
        eta, phi, r = position[:, 0], position[:, 1], position[:, 2]
        quantities = {"e": energy, "eta": eta, "phi": phi, "r": r, "layer": layer}
        for name, (_bins, _low, _high, quantity, weight) in HISTOGRAMS.items():
            self.fill(name, quantities[quantity], None if weight is None else quantities[weight])
        self.fill("time", time)
        self.fill("time_long", time)
        hits = np.bincount(layer, minlength=len(SAMPLINGS))
        self.hits.append(hits)
        self.energy.append(np.bincount(layer, weights=energy, minlength=len(SAMPLINGS)))
        self.all += np.bincount(time_layer, minlength=len(SAMPLINGS))
        self.late += np.bincount(time_layer[time > LATE], minlength=len(SAMPLINGS))
        # The energy of each cell summed over its hits in the event.
        _cells, inverse = np.unique(cell, return_inverse=True)
        summed = np.bincount(inverse, weights=energy)
        positive = summed[summed > 0]
        self.fill("cell_sum_log", np.log10(positive))
        for name, histogram in self.histograms.items():
            self.per_event[name].append(histogram - before[name])
        self.events += 1
        for name, calorimeter in self.calorimeters.items():
            low, high = CALORIMETERS[name]
            of_hit = (layer >= low) & (layer < high)
            of_time = (time_layer >= low) & (time_layer < high)
            calorimeter.event(
                layer[of_hit], energy[of_hit], cell[of_hit], position[of_hit],
                time_layer[of_time], time[of_time],
            )  # fmt: skip


# The classes of the files keep their members private, for their converters alone; they are read at
# the offsets that ROOT gives for them. Of the truth record, the number of the event and a hash of
# the barcode, PDG code and momentum of its generator particles, the same whatever their order. Of
# each Tile hit, the sum of the energies and of the times of each hit, as CaloHitAnalysis
# takes them, and the time of each of its time bins.
TILE_SUMS = """
#include <functional>
#include <string>
#include <vector>
namespace lorentzet_validate {
template <typename T> const T &member(const void *object, long offset) {
    return *reinterpret_cast<const T *>(static_cast<const char *>(object) + offset);
}
template <typename Hits>
void tile(const Hits &hits, long id, long energy, long time, std::vector<long long> &ids,
          std::vector<double> &energies, std::vector<double> &times, std::vector<long long> &owners,
          std::vector<double> &binTimes) {
    ids.clear();
    energies.clear();
    times.clear();
    owners.clear();
    binTimes.clear();
    for (const auto &hit : hits.m_cont) {
        ids.push_back(member<unsigned int>(&hit, id));
        double e = 0;
        for (float value : member<std::vector<float>>(&hit, energy)) e += value;
        double t = 0;
        for (float value : member<std::vector<float>>(&hit, time)) {
            t += value;
            owners.push_back(static_cast<long long>(ids.size()) - 1);
            binTimes.push_back(value);
        }
        energies.push_back(e);
        times.push_back(t);
    }
}
template <typename Truth>
std::vector<unsigned long long> identity(const Truth &truth, const std::vector<long> &offsets,
                                         int threshold) {
    std::vector<unsigned long long> result;
    const auto &events =
        member<std::vector<GenEvent_p6>>(&truth, offsets[0]);
    for (const auto &event : events) result.push_back(member<int>(&event, offsets[1]));
    unsigned long long sum = 0;
    for (const auto &particle : member<std::vector<GenParticle_p6>>(&truth, offsets[2])) {
        const int barcode = member<int>(&particle, offsets[3]);
        if (barcode > threshold) continue;
        std::string bytes(reinterpret_cast<const char *>(&barcode), sizeof(barcode));
        for (std::size_t i = 4; i < offsets.size(); ++i) {
            bytes.append(reinterpret_cast<const char *>(&particle) + offsets[i], 4);
        }
        sum += std::hash<std::string>{}(bytes);
    }
    result.push_back(sum);
    return result;
}
}
"""


def array(vector, dtype) -> np.ndarray:
    """A copy of a std::vector as a NumPy array."""
    if vector.size() == 0:
        return np.zeros(0, dtype=dtype)
    return np.frombuffer(vector.data(), dtype=dtype, count=vector.size()).copy()


def read_file(path: pathlib.Path, lar_cells, tile_cells, events: int | None):
    """Fills an Accumulator with the calorimeter hits of a hits file."""
    accumulator = Accumulator()
    tile_keys = np.array(sorted(tile_cells), dtype=np.int64)
    tile_rows = np.array([tile_cells[key] for key in tile_keys])
    hit_class = ROOT.TClass.GetClass("TileHit_p1")
    offsets = [
        hit_class.GetDataMemberOffset(name) for name in ("m_channelID", "m_energy", "m_time")
    ]
    truth_offsets = ROOT.std.vector["long"]()
    for class_name, *names in (
        ("McEventCollection_p6", "m_genEvents"),
        ("GenEvent_p6", "m_eventNbr"),
        ("McEventCollection_p6", "m_genParticles"),
        ("GenParticle_p6", "m_barcode", "m_pdgId", "m_px", "m_py", "m_pz"),
    ):
        for name in names:
            truth_offsets.push_back(ROOT.TClass.GetClass(class_name).GetDataMemberOffset(name))
    ids, owners = ROOT.std.vector["long long"](), ROOT.std.vector["long long"]()
    energies, times, bin_times = (ROOT.std.vector["double"]() for _ in range(3))
    file = ROOT.TFile.Open(str(path))
    tree = file.Get(TREE)
    if not tree.GetBranch(TRUTH):
        raise SystemExit(f"error: {path} has no truth record, so its events cannot be paired")
    stop = tree.GetEntries() if events is None else min(events, tree.GetEntries())
    for entry in range(stop):
        tree.GetEntry(entry)
        identity = cppyy.gbl.lorentzet_validate.identity(
            getattr(tree, TRUTH), truth_offsets, SIM_BARCODE_THRESHOLD
        )
        accumulator.identities.append(tuple(int(value) for value in identity))
        parts = []
        for name in LAR_COLLECTIONS:
            container = getattr(tree, f"LArHitContainer_p2_{name}")
            hashes = np.cumsum(array(container.m_channelHash, np.uint32).astype(np.int64))
            if hashes.size == 0:
                continue
            energy = expand_energies(array(container.m_energy, np.uint32)).astype(float)
            time = expand_times(array(container.m_time, np.uint16)).astype(float)
            rows = lar_cells[hashes]
            parts.append((rows[:, 0], energy, hashes, rows[:, 1:4], rows[:, 0], time))
        hits = getattr(tree, f"TileHitVector_p1_{TILE_COLLECTION}")
        cppyy.gbl.lorentzet_validate.tile(hits, *offsets, ids, energies, times, owners, bin_times)
        pmts = array(ids, np.int64)
        if pmts.size:
            where = np.searchsorted(tile_keys, pmts)
            nearest = tile_keys[np.minimum(where, tile_keys.size - 1)]
            found = (where < tile_keys.size) & (nearest == pmts)
            accumulator.no_cell += np.count_nonzero(~found)
            rows = tile_rows[where[found]]
            energy = array(energies, np.float64)[found]
            # The time of each time bin of the hits whose PMT has a cell.
            owner = array(owners, np.int64)
            keep = found[owner]
            layer_of = np.full(pmts.size, -1.0)
            layer_of[found] = rows[:, 0]
            bins = (layer_of[owner[keep]], array(bin_times, np.float64)[keep])
            parts.append((rows[:, 0], energy, rows[:, 4].astype(np.int64), rows[:, 1:4], *bins))
        # An event can leave no calorimeter hit at all; it counts, with zero hits.
        none = np.zeros(0)
        parts.append((none, none, none.astype(np.int64), np.zeros((0, 3)), none, none))
        layer, energy, cell, position, time_layer, time = (
            np.concatenate([part[index] for part in parts]) for index in range(6)
        )
        accumulator.event(
            layer.astype(np.int64), energy, cell, position, time_layer.astype(np.int64), time
        )
    file.Close()
    return accumulator


def one_sided(events: int) -> float:
    """Probability that `events` events, all in the same file of the two, fall there by chance."""
    return min(1.0, 2.0 ** (1 - events))


def event_unit(first: np.ndarray, second: np.ndarray, permutations: int, seed) -> float:
    """Probability of the Kolmogorov distance of two histograms, with the event as the unit.

    Takes each histogram event by event, the same events in the same order in both. Each
    permutation swaps the two members of each pair of events with probability one half, which
    leaves the hits of an event together.
    """
    sum_first, sum_second = first.sum(axis=0), second.sum(axis=0)
    if sum_first.sum() == 0 and sum_second.sum() == 0:
        return float("nan")
    if sum_first.sum() == 0 or sum_second.sum() == 0:
        return one_sided(np.count_nonzero((first + second).sum(axis=1)))

    def distances(one: np.ndarray, other: np.ndarray) -> np.ndarray:
        n1 = one.sum(axis=-1, keepdims=True)
        n2 = other.sum(axis=-1, keepdims=True)
        with np.errstate(divide="ignore", invalid="ignore"):
            gap = np.abs(np.cumsum(one, axis=-1) / n1 - np.cumsum(other, axis=-1) / n2)
        return gap.max(axis=-1)

    measured = distances(sum_first, sum_second)
    generator = np.random.default_rng(seed)
    difference = first - second
    larger = 0
    for start in range(0, permutations, BATCH):
        size = (min(BATCH, permutations - start), first.shape[0])
        swaps = generator.integers(0, 2, size=size).astype(float)
        swapped_first = sum_first - swaps @ difference
        swapped = distances(swapped_first, sum_first + sum_second - swapped_first)
        # A permutation that empties one side has no distance and does not count as larger.
        larger += np.count_nonzero(swapped >= measured * (1 - 1e-12))
    return (1 + larger) / (1 + permutations)


def ratio(candidate: np.ndarray, reference: np.ndarray):
    """Ratio of the means, candidate over reference, with its error for paired events.

    Both arrays hold the same events in the same order, so the error is that of the mean of the
    candidate minus the ratio times the reference, event by event, over the mean of the reference.
    """
    mc, mr = candidate.mean(), reference.mean()
    if mr == 0 or mc == 0 or candidate.size < 2:
        return float("nan"), float("nan")
    value = mc / mr
    residual = candidate - value * reference
    return value, residual.std(ddof=1) / math.sqrt(candidate.size) / mr


def departure(candidate: np.ndarray, reference: np.ndarray) -> float:
    """Two-sided normal probability of the departure of the ratio of the means from one.

    When only one of the files has something to compare there is no ratio, and the probability is
    that of one_sided. No probability when neither has, or when the two are equal event by event;
    zero when they are exactly proportional and not equal.
    """
    if (candidate.sum() == 0) != (reference.sum() == 0):
        return one_sided(np.count_nonzero(candidate + reference))
    value, error = ratio(candidate, reference)
    if not error > 0:
        return 0.0 if value != 1 and not math.isnan(value) else float("nan")
    return float(2 * stats.norm.sf(abs(value - 1) / error))


def acceptance(
    tests: list[tuple[str, float]], events: int, permutations: int
) -> tuple[list[str], bool | None]:
    """The lines of the acceptance rule and its verdict, None when the rule is not applied."""
    tests = [(name, probability) for name, probability in tests if not math.isnan(probability)]
    lines = ["Acceptance rule (docs/reproduce.md, D45)"]
    if events < ACCEPTANCE_EVENTS:
        lines.append(f"  not applied: fewer than {ACCEPTANCE_EVENTS} paired events")
        return lines, None
    if not tests:
        lines.append("  not applied: nothing to compare")
        return lines, None
    threshold = FAILURE_PROBABILITY / len(tests)
    if 1 / (1 + permutations) >= threshold:
        lines.append(f"  not applied: no histogram can fail with {permutations} permutations")
        return lines, None
    lines.append(
        f"  tests: {len(tests)}, threshold {FAILURE_PROBABILITY}/{len(tests)} = {threshold:.3g}"
    )
    name, probability = min(tests, key=lambda test: test[1])
    lines.append(f"  smallest probability: {probability:.3g} ({name})")
    below = [
        f"{name} ({probability:.3g})" for name, probability in tests if probability < threshold
    ]
    for line in below:
        lines.append(f"  below the threshold: {line}")
    lines.append("  verdict: failed" if below else "  verdict: passed")
    return lines, not below


def summary(
    reference: Accumulator, candidate: Accumulator, permutations: int, seed: int
) -> tuple[str, bool | None]:
    """The text of the summary and the verdict of the acceptance rule."""
    tests = []
    lines = [
        f"events: reference {reference.events}, candidate {candidate.events}",
        "Tile hits without a cell, left out as CaloHitAnalysis does:"
        f" reference {reference.no_cell}, candidate {candidate.no_cell}",
        "",
    ]
    lines.append(
        "Nine histograms of CaloHitAnalysis and three added to them,"
        " Kolmogorov probability with the event as the unit"
        f" ({permutations} permutations, seed {seed})"
    )
    for number, name in enumerate(HISTOGRAMS | EXTRA):
        probability = event_unit(
            np.array(reference.per_event[name]), np.array(candidate.per_event[name]),
            permutations, [seed, number],
        )  # fmt: skip
        lines.append(f"  {name:22s} {probability:9.3g}")
        tests.append((name, probability))
    lines.append("")
    lines.append("The same for each calorimeter on its own")
    lines.append(" " * 14 + "".join(f"{name:>13s}" for name in CALORIMETER_HISTOGRAMS))
    for place, name in enumerate(CALORIMETERS):
        first, second = reference.calorimeters[name], candidate.calorimeters[name]
        if not any(np.any(hits) for hits in first.hits + second.hits):
            continue
        line = f"  {name:12s}"
        for number, histogram in enumerate(CALORIMETER_HISTOGRAMS):
            probability = event_unit(
                np.array(first.per_event[histogram]), np.array(second.per_event[histogram]),
                permutations, [seed, 1 + place, number],
            )  # fmt: skip
            line += f"{probability:13.3g}"
            tests.append((f"{name} {histogram}", probability))
        lines.append(line)
    lines.append("")
    header = (
        f"  {'sampling':12s} {'hits ref':>10s} {'hits cand':>10s} {'ratio':>14s} {'KS p':>8s}"
        f" {'E ref MeV':>11s} {'E cand MeV':>11s} {'ratio':>14s} {'KS p':>8s}"
        f" {'late ref':>9s} {'late cand':>9s}"
    )
    lines.append(
        "Per event and sampling: mean hits, mean energy, with the ratio of the means and its error"
        " for paired events, fraction later than 150 ns"
    )
    lines.append(header)
    hits_r, hits_c = np.array(reference.hits), np.array(candidate.hits)
    energy_r, energy_c = np.array(reference.energy), np.array(candidate.energy)
    for index, name in enumerate(SAMPLINGS):
        hr, hc = hits_r[:, index], hits_c[:, index]
        er, ec = energy_r[:, index], energy_c[:, index]
        if hr.sum() == 0 and hc.sum() == 0:
            continue
        rh, sh = ratio(hc, hr)
        re, se = ratio(ec, er)
        ph = stats.ks_2samp(hr, hc).pvalue
        pe = stats.ks_2samp(er, ec).pvalue
        tests.append((f"{name} hits", departure(hc, hr)))
        tests.append((f"{name} energy", departure(ec, er)))
        lr = reference.late[index] / max(reference.all[index], 1)
        lc = candidate.late[index] / max(candidate.all[index], 1)
        lines.append(
            f"  {name:12s} {hr.mean():10.1f} {hc.mean():10.1f} {rh:7.3f}±{sh:5.3f} {ph:8.2g}"
            f" {er.mean():11.1f} {ec.mean():11.1f} {re:7.3f}±{se:5.3f} {pe:8.2g}"
            f" {lr:9.3f} {lc:9.3f}"
        )
    lines.append("")
    rule, verdict = acceptance(tests, min(reference.events, candidate.events), permutations)
    return "\n".join(lines + rule) + "\n", verdict


def plot_histograms(reference: Accumulator, candidate: Accumulator, output: pathlib.Path):
    names = list(HISTOGRAMS | EXTRA)
    columns = 3
    rows = math.ceil(len(names) / columns)
    figure, axes = plt.subplots(
        2 * rows, columns, figsize=(5 * columns, 4.2 * rows),
        gridspec_kw={"height_ratios": [3, 1] * rows}, constrained_layout=True,
    )  # fmt: skip
    for number, name in enumerate(names):
        bins, low, high, *_rest = (HISTOGRAMS | EXTRA)[name]
        top = axes[2 * (number // columns), number % columns]
        bottom = axes[2 * (number // columns) + 1, number % columns]
        edges = np.linspace(low, high, bins + 1)
        scale_r = 1.0 / reference.events
        scale_c = 1.0 / candidate.events
        values_r = reference.histograms[name][1:-1] * scale_r
        values_c = candidate.histograms[name][1:-1] * scale_c
        top.stairs(values_r, edges, label="Athena", color="#1f4e79", linewidth=1.4)
        top.stairs(values_c, edges, label="lorentzet", color="#c0504d", linewidth=1.2)
        top.set_yscale("log")
        top.set_title(name, fontsize=10)
        top.set_ylabel("per event", fontsize=8)
        top.tick_params(labelsize=7)
        if number == 0:
            top.legend(fontsize=8)
        with np.errstate(divide="ignore", invalid="ignore"):
            quotient = np.where(values_r > 0, values_c / values_r, np.nan)
        bottom.stairs(quotient, edges, color="#444444")
        bottom.axhline(1.0, color="#888888", linewidth=0.8)
        bottom.set_ylim(0, 5)
        bottom.set_ylabel("lorentzet/Athena", fontsize=7)
        bottom.tick_params(labelsize=7)
    for number in range(len(names), rows * columns):
        axes[2 * (number // columns), number % columns].axis("off")
        axes[2 * (number // columns) + 1, number % columns].axis("off")
    figure.savefig(output / "calo_hit_analysis.png", dpi=110)
    plt.close(figure)


def plot_samplings(reference: Accumulator, candidate: Accumulator, output: pathlib.Path):
    hits_r, hits_c = np.array(reference.hits), np.array(candidate.hits)
    energy_r, energy_c = np.array(reference.energy), np.array(candidate.energy)
    present = [i for i in range(len(SAMPLINGS)) if hits_r[:, i].sum() + hits_c[:, i].sum() > 0]
    labels = [SAMPLINGS[i] for i in present]
    figure, axes = plt.subplots(3, 1, figsize=(12, 10), sharex=True, constrained_layout=True)
    positions = np.arange(len(present))
    for axis, (values_r, values_c, title) in zip(
        axes[:2],
        ((hits_r, hits_c, "hits per event"), (energy_r, energy_c, "energy per event (MeV)")),
        strict=True,
    ):
        quotient = [ratio(values_c[:, i], values_r[:, i]) for i in present]
        axis.errorbar(
            positions, [q[0] for q in quotient], yerr=[q[1] for q in quotient],
            fmt="o", color="#c0504d", capsize=3,
        )  # fmt: skip
        axis.axhline(1.0, color="#888888", linewidth=0.8)
        axis.set_ylabel(f"lorentzet/Athena\n{title}", fontsize=9)
    late_r = reference.late[present] / np.maximum(reference.all[present], 1)
    late_c = candidate.late[present] / np.maximum(candidate.all[present], 1)
    axes[2].bar(positions - 0.2, late_r, width=0.4, color="#1f4e79", label="Athena")
    axes[2].bar(positions + 0.2, late_c, width=0.4, color="#c0504d", label="lorentzet")
    axes[2].set_ylabel(f"fraction of hits\nlater than {LATE:.0f} ns", fontsize=9)
    axes[2].legend(fontsize=8)
    axes[2].set_xticks(positions, labels, rotation=60, fontsize=8)
    figure.savefig(output / "samplings.png", dpi=110)
    plt.close(figure)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--cells", default="inputs/cell_positions.txt", type=pathlib.Path)
    parser.add_argument("--output", default="build/validation/result", type=pathlib.Path)
    parser.add_argument("--events", type=int, help="read only the first events")
    parser.add_argument(
        "--permutations", default=10000, type=int, help="permutations of the event-unit test"
    )
    parser.add_argument(
        "--require-pass", action="store_true", help="fail unless the acceptance rule passes"
    )
    parser.add_argument("--seed", default=1, type=int, help="seed of the permutations")
    parser.add_argument("reference", type=pathlib.Path)
    parser.add_argument("candidate", type=pathlib.Path)
    arguments = parser.parse_args()
    ROOT.gSystem.Load("build/liblorentzet_hits_dict.so")
    cppyy.cppdef(TILE_SUMS)
    lar_cells, tile_cells = read_cells(arguments.cells)
    reference = read_file(arguments.reference, lar_cells, tile_cells, arguments.events)
    candidate = read_file(arguments.candidate, lar_cells, tile_cells, arguments.events)
    if reference.events != candidate.events:
        print(
            f"error: {reference.events} events in the reference and {candidate.events} in the"
            " candidate; the event-unit test pairs them",
            file=sys.stderr,
        )
        return 1
    for number, pair in enumerate(zip(reference.identities, candidate.identities, strict=True)):
        if pair[0] != pair[1]:
            print(
                f"error: event {number} is not the same in the two files; the event-unit test"
                " pairs them",
                file=sys.stderr,
            )
            return 1
    arguments.output.mkdir(parents=True, exist_ok=True)
    text, verdict = summary(reference, candidate, arguments.permutations, arguments.seed)
    (arguments.output / "summary.txt").write_text(text)
    print(text, end="")
    plot_histograms(reference, candidate, arguments.output)
    plot_samplings(reference, candidate, arguments.output)
    if arguments.require_pass and verdict is not True:
        print("error: the acceptance rule did not pass", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
