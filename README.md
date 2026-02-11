# SC25 - Spritz
This repository contains the artifact for the SC25 submission of Spritz load balancing framework for low-diameter topologies (Dragonfly and Slim Fly). It contains the extended version of the *htsim* packet-level networking simulator, along with workloads used in the paper to evaluate the performance of Spritz-Scout and Spritz-Spray algorithms.


## Getting Started

## Reproducing Paper Results

This artifact reproduces the *main experimental figures* from the Spritz paper:

- **Fig. 6**: Microbenchmarks (FCT distribution + packet drops + out-of-order)
- **Fig. 7**: AI collectives (completion time) + WebSearch trace (FCT distribution)
- **Fig. 8**: Resilience under 2% failed links (FCT distributions)

Conceptual/analytical diagrams are out of scope.

### Prerequisites

- Linux
- `g++` with C++17 support and `make`
- Python 3 with `numpy`, `pandas`, `matplotlib`

### QUICK mode (≤ 1 hour)

One command (build → run sims → generate plots):

`bash reproduce.sh quick`

Raw outputs:

- `htsim/sim/datacenter/experiments_output_quick/`

Plots:

- `paper_plots/quick/`

**QUICK downscaling choices:**

- Uses `adv_i5_1MiB` on Dragonfly when present (faster than 4MiB).
- Runs only the **ring Allreduce** collective.
- Runs only the **permutation** microbenchmark for the 2% failed-links case.

### FULL mode

Runs all included inputs for both topologies and both scenarios:

`bash reproduce.sh full`

### Figure → command mapping

| Paper figure | What it regenerates | Command | Expected output files |
|---|---|---|---|
| Fig. 6 | Microbenchmarks (Permutation + Adversarial) | `bash reproduce.sh plot fig6 quick` | `paper_plots/quick/fig6/fig6_df_permutation.pdf`, `fig6_df_adversarial.pdf`, `fig6_sf_permutation.pdf`, `fig6_sf_adversarial.pdf` |
| Fig. 7 | Allreduce ring CCT + WebSearch trace | `bash reproduce.sh plot fig7 quick` | `paper_plots/quick/fig7/fig7_df_allreduce_ring_cct.pdf`, `fig7_sf_allreduce_ring_cct.pdf`, `fig7_df_websearch.pdf`, `fig7_sf_websearch.pdf` |
| Fig. 8 | Failure case (2% failed links) | `bash reproduce.sh plot fig8 quick` | `paper_plots/quick/fig8/fig8_permutation_fail_2p.pdf` |

### Cluster (sbatch) wrapper

`sbatch reproduce_sbatch.sbatch`

### Notes

- This workspace contains `*:Zone.Identifier` metadata files; the launchers ignore non-`.cm` inputs and `.gitignore` ignores them.