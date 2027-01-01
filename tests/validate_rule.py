"""The acceptance rule of scripts/validate.py on invented hits, for tests/test_validate.sh."""

import pathlib
import sys

import numpy as np

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent.parent / "scripts"))
import validate  # noqa: E402

EVENTS = 1000
PERMUTATIONS = 2000


def simulate(
    seed: int, per_event=(20, 5, 1), shift: float = 1.0, tile_delay: float = 0.0
) -> validate.Accumulator:
    """Hits of EVENTS events in the first samplings, `per_event` of each on average."""
    generator = np.random.default_rng(seed)
    accumulator = validate.Accumulator()
    for _ in range(EVENTS):
        counts = generator.poisson(per_event)
        layer = np.repeat(np.arange(len(per_event)), counts)
        energy = generator.exponential(50.0, layer.size) * shift
        position = np.column_stack(
            [generator.normal(0, 1, layer.size), generator.uniform(-3, 3, layer.size), 2000 + layer]
        )
        time = generator.exponential(20.0, layer.size) + tile_delay * (layer >= 12)
        accumulator.event(layer, energy, np.arange(layer.size), position, layer, time)
    return accumulator


reference = simulate(1)
with_tile = (60, 15, 3) + (0,) * 9 + (1,)  # one hit in eighty in the Tile
rare = (20, 5, 0.02)  # too few hits in the last sampling for the histograms to show its loss
cases = {
    "another seed": (reference, simulate(2), True),
    "a sampling lost": (reference, simulate(2, per_event=(20, 5, 0)), False),
    "a sampling with few hits": (simulate(1, per_event=rare), simulate(2, per_event=rare), True),
    "a sampling with few hits lost": (
        simulate(1, per_event=rare),
        simulate(2, per_event=(20, 5, 0)),
        False,
    ),
    "a sampling gained": (reference, simulate(2, per_event=(20, 5, 1, 1)), False),
    "a calorimeter with few hits": (
        simulate(1, per_event=with_tile),
        simulate(2, per_event=with_tile),
        True,
    ),
    "later hits in a calorimeter with few hits": (
        simulate(1, per_event=with_tile),
        simulate(2, per_event=with_tile, tile_delay=3.0),
        False,
    ),
    "energies 10 % higher": (reference, simulate(2, shift=1.1), False),
}
wrong = 0
for name, (first, second, expected) in cases.items():
    text, verdict = validate.summary(first, second, PERMUTATIONS, 1)
    if verdict is not expected:
        print(f"{name}: verdict {verdict}, expected {expected}\n{text}", file=sys.stderr)
        wrong += 1
text, verdict = validate.summary(reference, simulate(2), 100, 1)
if verdict is not None:  # no histogram can fail with so few permutations
    print(f"100 permutations: verdict {verdict}, expected none\n{text}", file=sys.stderr)
    wrong += 1
hits = np.arange(1.0, 101.0)
if validate.departure(2 * hits, hits) != 0 or not np.isnan(validate.departure(hits, hits)):
    print("departure: wrong probability for proportional or equal files", file=sys.stderr)
    wrong += 1
sys.exit(1 if wrong else 0)
