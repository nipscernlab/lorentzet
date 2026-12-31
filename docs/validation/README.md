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

## What the comparisons can see

"Passed" means that no difference was detected, not that there is none. The table gives, in per
cent, the departure of the mean that the acceptance rule detects half of the time: 3.34 times the
error of the ratio in the summary, for the threshold of 60 tests. A smaller departure can pass.

| Sampling | Hits, EPOS LHC | Energy, EPOS LHC | Hits, Pythia 8 | Energy, Pythia 8 |
|---|---|---|---|---|
| PreSamplerB | 2.0 | 3.3 | 1.3 | 2.0 |
| EMB1 | 2.3 | 2.7 | 1.3 | 1.7 |
| EMB2 | 2.3 | 3.0 | 1.3 | 1.7 |
| EMB3 | 4.3 | 10 | 2.3 | 5.7 |
| PreSamplerE | 4.3 | 7.0 | 2.3 | 3.7 |
| EME1 | 2.7 | 3.0 | 1.7 | 1.7 |
| EME2 | 2.0 | 2.3 | 1.0 | 1.3 |
| EME3 | 2.7 | 4.0 | 1.7 | 3.0 |
| HEC0 | 2.3 | 4.3 | 1.3 | 3.0 |
| HEC1 | 3.0 | 6.3 | 1.7 | 5.0 |
| HEC2 | 5.0 | 11 | 3.0 | 8.0 |
| HEC3 | 9.7 | 19 | 6.3 | 22 |
| TileBar0 | 5.0 | 12 | 2.7 | 6.3 |
| TileBar1 | 9.0 | 20 | 4.0 | 12 |
| TileBar2 | 23 | 50 | 12 | 31 |
| TileGap1 | 16 | 49 | 8.7 | 21 |
| TileGap2 | 19 | 60 | 10 | 26 |
| TileGap3 | 3.3 | 7.4 | 1.7 | 3.7 |
| TileExt0 | 6.3 | 12 | 3.3 | 9.7 |
| TileExt1 | 10 | 25 | 5.0 | 13 |
| TileExt2 | 21 | 44 | 9.0 | 35 |
| FCAL0 | 1.7 | 1.7 | 1.0 | 1.3 |
| FCAL1 | 2.3 | 4.3 | 1.3 | 3.3 |
| FCAL2 | 5.7 | 9.0 | 3.3 | 6.7 |

The comparisons do not test the position along the beam axis or the two-dimensional histograms of
`CaloHitAnalysis` (D44). The fractions of late hits are printed for information.

A change that can move the hits repeats both comparisons and replaces these files in the same pull
request.
