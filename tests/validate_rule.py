"""The acceptance rule of scripts/validate.py on invented hits, for tests/test_validate.sh."""

import pathlib
import sys

import numpy as np

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent.parent / "scripts"))
import validate  # noqa: E402

EVENTS = 1000
PERMUTATIONS = 2000


def simulate(seed: int, per_event=(20, 5, 1), shift: float = 1.0) -> validate.Accumulator:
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
        time = generator.exponential(20.0, layer.size)
        accumulator.event(layer, energy, np.arange(layer.size), position, layer, time)
    return accumulator


reference = simulate(1)
cases = {
    "another seed": (simulate(2), True),
    "a sampling lost": (simulate(2, per_event=(20, 5, 0)), False),
    "a sampling gained": (simulate(2, per_event=(20, 5, 1, 1)), False),
    "energies 10 % higher": (simulate(2, shift=1.1), False),
}
wrong = 0
for name, (candidate, expected) in cases.items():
    text, verdict = validate.summary(reference, candidate, PERMUTATIONS, 1)
    if verdict is not expected:
        print(f"{name}: verdict {verdict}, expected {expected}\n{text}", file=sys.stderr)
        wrong += 1
sys.exit(1 if wrong else 0)
