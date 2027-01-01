# Validation results

The summaries and figures that `scripts/validate.py` wrote for the two comparisons with the
reference which [`docs/reproduce.md`](../reproduce.md) quotes (D43 to D47, D58). Each directory
holds `summary.txt`, with the 95 tests of the acceptance rule and its verdict, and the two figures.
The recipe that produces them is the second and third block of `docs/reproduce.md`.
`epos900311_control/summary.txt` is the same comparison between two simulations of Athena that
differ only by their random numbers (D45): what two equal simulations look like.

| Directory | Sample | Events | Smallest probability | Verdict |
|---|---|---|---|---|
| `epos900311` | minimum bias of EPOS LHC, dataset 900311, seed 1 | 1000 | 0.028 (FCAL2 energy) | passed |
| `epos900311_control` | the sample of `epos900311`, Athena against Athena | 1000 | 0.012 (EME1 energy) | passed |
| `pythia800831` | high-pT minimum bias of Pythia 8, dataset 800831, seed 1 | 1000 | 0.0062 (TileExt1 energy) | passed |

The reference is Athena 25.0.62 on the same EVNT file. The threshold is 0.05/95 = 0.00053.
lorentzet simulated both samples on 2026-12-31, with Geant4 seeded for each event as in the
reference (D59, [issue #72](https://github.com/nipscernlab/lorentzet/issues/72)).

## What the comparisons can see

"Passed" means that no difference was detected, not that there is none. The table gives, in per
cent, the departure of the mean that the acceptance rule detects half of the time: 3.47 times the
error of the ratio in the summary, for the threshold of 95 tests. A smaller departure can pass.

| Sampling | Hits, EPOS LHC | Energy, EPOS LHC | Hits, Pythia 8 | Energy, Pythia 8 |
|---|---|---|---|---|
| PreSamplerB | 2.1 | 3.5 | 1.4 | 2.1 |
| EMB1 | 2.1 | 2.8 | 1.4 | 1.7 |
| EMB2 | 2.1 | 2.8 | 1.4 | 1.7 |
| EMB3 | 4.5 | 9.4 | 2.4 | 6.2 |
| PreSamplerE | 4.2 | 7.6 | 2.4 | 4.2 |
| EME1 | 2.8 | 2.8 | 1.7 | 2.1 |
| EME2 | 2.1 | 2.4 | 1.0 | 1.4 |
| EME3 | 2.8 | 4.5 | 1.4 | 3.1 |
| HEC0 | 2.4 | 4.5 | 1.4 | 3.1 |
| HEC1 | 3.5 | 6.9 | 1.7 | 5.2 |
| HEC2 | 5.2 | 10 | 3.1 | 8.7 |
| HEC3 | 11 | 23 | 6.2 | 17 |
| TileBar0 | 5.2 | 11 | 2.4 | 6.2 |
| TileBar1 | 8.7 | 22 | 4.5 | 13 |
| TileBar2 | 25 | 58 | 14 | 37 |
| TileGap1 | 17 | 46 | 9.0 | 31 |
| TileGap2 | 20 | 57 | 10 | 23 |
| TileGap3 | 3.5 | 7.6 | 1.7 | 4.2 |
| TileExt0 | 6.6 | 13 | 3.5 | 10 |
| TileExt1 | 10 | 23 | 5.2 | 15 |
| TileExt2 | 22 | 58 | 10 | 29 |
| FCAL0 | 1.7 | 1.7 | 1.0 | 1.4 |
| FCAL1 | 2.4 | 4.5 | 1.4 | 3.5 |
| FCAL2 | 5.6 | 8.3 | 3.5 | 6.6 |

The comparisons do not test the position along the beam axis or the two-dimensional histograms of
`CaloHitAnalysis` (D44). The fractions of late hits are printed for information.

A change that can move the hits repeats both comparisons and replaces these files in the same pull
request.
