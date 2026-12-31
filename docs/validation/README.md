# Validation results

The summaries and figures that `scripts/validate.py` wrote for the two comparisons with the
reference which [`docs/reproduce.md`](../reproduce.md) quotes (D43 to D47, D58). Each directory
holds `summary.txt`, with the 60 tests of the acceptance rule and its verdict, and the two figures.
The recipe that produces them is the second and third block of `docs/reproduce.md`.

| Directory | Sample | Events | lorentzet | Smallest probability | Verdict |
|---|---|---|---|---|---|
| `epos900311` | minimum bias of EPOS LHC, dataset 900311, seed 1 | 1000 | `9fb1cb2` | 0.020 (HEC3 energy) | passed |
| `pythia800831` | high-pT minimum bias of Pythia 8, dataset 800831, seed 1 | 1000 | `631916a` | 0.012 (TileExt0 energy) | passed |

The reference is Athena 25.0.62 on the same EVNT file. The threshold is 0.05/60 = 0.00083. The
lorentzet column is the commit that simulated the events. The summaries were written again on
2026-12-31 from the same hits files, when a sampling lost by one of the two simulations became a
failure of the acceptance rule; no probability changed.

A change that can move the hits repeats both comparisons and replaces these files in the same pull
request.
