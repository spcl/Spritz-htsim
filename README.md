# IPDPS 2026 - Spritz

This repository contains the artifact for the IPDPS 2026 paper on the Spritz load balancing framework for low-diameter topologies (Dragonfly and Slim Fly). It includes an extended version of the *htsim* packet-level networking simulator and the workloads used in the paper to evaluate the Spritz-Scout and Spritz-Spray algorithms.

## Getting Started

### Prerequisites

| Requirement | Details |
|---|---|
| **OS** | Linux |
| **Compiler** | `g++` with C++17, `make` |
| **Python 3** | `numpy`, `pandas`, `matplotlib ≥ 3.4` (for `bar_label`) |
| **CPU cores** | ≥ 32 recommended (controls `REPRO_PARALLEL`) |
| **RAM** | ~4 GB (32 parallel sims × ~126 MB each) |
| **Disk** | ~3 GB for full output (2.5 GB CSVs + plots) |
| **Time** | ~1h (quick) / ~3h (full, 32 cores) |

### Build

```bash
cd htsim/sim && make -j$(nproc)
cd datacenter && make -j$(nproc)
```

This produces `htsim/sim/datacenter/htsim_uec_df` (Dragonfly) and `htsim_uec_sf` (Slim Fly).

## Reproducing Paper Results

This artifact reproduces the *main experimental figures* from the Spritz paper:

- **Fig. 6**: Microbenchmarks (FCT distribution + packet drops + out-of-order %)
- **Fig. 7**: AI collectives (completion time) + WebSearch trace (FCT distribution)
- **Fig. 8**: Incast + Bystanders (FCT distribution split by flow class)
- **Fig. 9**: Resilience under 2% failed links (FCT distributions)

Conceptual/analytical diagrams (Figs. 1–5) are out of scope.

### Simulation overview

The full suite runs **280 simulations** across 4 phases:

| Phase | Topology | Experiments | Routings | CSVs |
|---|---|---|---|---|
| DF No-Fail | Dragonfly (p4a8h4) | 8 | 10 + summary | 88 |
| SF No-Fail | Slim Fly (p7q9) | 6 | 10 + summary | 66 |
| DF Fail-2% | Dragonfly (p4a8h4) | 8 | 10 + summary | 88 |
| SF Fail-2% | Slim Fly (p7q9) | 6 | 10 + summary | 66 |

**Routing variants** (10): Minimal, Valiant, UGAL-L, ECMP, FLICR, OPS (u), OPS (w), Spritz-Scout (w), Spritz-Spray (u), Spritz-Spray (w).

### QUICK mode (≤ 1 hour)

One command (build → run sims → generate plots):

```bash
bash reproduce.sh quick
```

Raw outputs: `htsim/sim/datacenter/experiments_output_quick/`
Plots: `paper_plots/quick/`

**QUICK downscaling:**
- Uses `adv_i5_1MiB` on Dragonfly when present (faster than 4 MiB).
- Runs only the **ring Allreduce** collective.
- Runs only the **permutation** for the 2% failed-links case.

### FULL mode (~3 hours with 32 cores)

```bash
bash reproduce.sh full
```

Control parallelism via the environment variable:

```bash
export REPRO_PARALLEL=32    # default: $(nproc)
bash reproduce.sh full
```

Raw outputs: `htsim/sim/datacenter/experiments_output_full/`
Plots: `paper_plots/full/`

### Re-plot only (skip simulations)

If simulation data already exists:

```bash
bash reproduce.sh plot fig6 full
bash reproduce.sh plot fig7 full
bash reproduce.sh plot incast full   # Fig. 8
bash reproduce.sh plot fig8 full       # Fig. 9
```

### Figure → command mapping

| Paper figure | Content | Command | Output files |
|---|---|---|---|
| **Fig. 6** | Microbenchmarks (Permutation + Adversarial) | `bash reproduce.sh plot fig6 full` | `fig6_df_permutation.pdf`, `fig6_df_adversarial.pdf`, `fig6_sf_permutation.pdf`, `fig6_sf_adversarial.pdf` |
| **Fig. 7** | AI collectives CCT + WebSearch trace | `bash reproduce.sh plot fig7 full` | `fig7_{df,sf}_{allreduce_ring,allreduce_bf,alltoall}_cct.pdf`, `fig7_{df,sf}_websearch.pdf` |
| **Fig. 8** | Incast + Bystanders (flow-class split) | `bash reproduce.sh plot incast full` | `incast_{df,sf}_{incast,bystanders}.pdf` |
| **Fig. 9** | 2% link failure resilience | `bash reproduce.sh plot fig8 full` | `fig8_{permutation,adversarial,allreduce_ring,allreduce_bf,alltoall,websearch}_fail_2p.pdf` |

All plots are saved to `paper_plots/{quick,full}/fig{6,7,8}/` (and `fig_incast/` for incast).

### Cluster (SLURM) usage

```bash
sbatch reproduce_sbatch.sbatch
```

Adjust `--account` and `--partition` to match your cluster. Allocate at least 4 hours for the full suite.

### Expected results summary

Key claims verified by the simulations:

| Claim | Expected |
|---|---|
| **Fig. 6**: Spritz-Spray best p99 FCT in no-fail microbenchmarks | 1.1×–1.4× speedup over best baseline |
| **Fig. 7**: Spritz competitive in AI collectives | Best or within 15% of best CCT |
| **Fig. 7**: Spritz best among spraying for WebSearch | Lower p99 FCT than OPS variants |
| **Fig. 8**: Incast p99 broadly similar across routings | ~2.74–2.82 ms (DF) |
| **Fig. 8**: Spritz-Spray(w) best bystander p99 | ~204 µs (DF), ~18% better than best baseline |
| **Fig. 9**: Spritz large speedups under 2% failures | 2.5×–48× over Valiant/OPS (paper: 2.5×–25.4×) |
| **Fig. 9**: Minimal/ECMP/FLICR cannot complete under failures | Only Valiant, OPS, Spritz survive |

### Validation

Run the included validation script to automatically check all results:

```bash
python3 validate_results.py
```

This verifies data completeness (280 CSVs), plot generation (19 PDFs), and key quantitative claims against the paper.

### Directory structure

```
Spritz-htsim/
├── reproduce.sh                  # Main entry point
├── validate_results.py           # Automated result validation
├── htsim/sim/datacenter/
│   ├── htsim_uec_df              # Dragonfly simulator (built)
│   ├── htsim_uec_sf              # Slim Fly simulator (built)
│   ├── experiments/              # Input workloads (.cm files)
│   ├── topologies/               # Network topology definitions
│   ├── simulate_df_no_fail.py    # DF no-failure simulation driver
│   ├── simulate_sf_no_fail.py    # SF no-failure simulation driver
│   ├── simulate_df_fail_2p.py    # DF 2% failure simulation driver
│   ├── simulate_sf_fail_2p.py    # SF 2% failure simulation driver
│   ├── plot.py                   # Violin plot generator (Figs 6, 9)
│   ├── plot_alternative.py       # Stacked bar plot generator (Figs 6, 7, 8)
│   ├── plot_coll.py              # Collective CCT plot generator (Fig 7)
│   └── experiments_output_{quick,full}/  # Simulation results
└── paper_plots/{quick,full}/     # Generated PDF plots
    ├── fig6/, fig7/, fig8/       # Paper figure plots
    └── fig_incast/               # Fig. 8: Incast + bystander plots
```

### Incast + Bystanders experiment (Fig. 8)

This experiment evaluates how routing schemes handle a synchronized incast hotspot combined with a background permutation workload. It reveals whether routing can avoid *collateral congestion* on bystander flows.

**Dragonfly (DF):** 32 senders (nodes 0–31) → receiver node 160 (4 MiB each) + 1023 bystander flows (disjoint 1-to-1 permutation, 4 MiB each). All start at time 0.

**Slim Fly (SF):** 7 senders (nodes 0–6) → receiver node 161 (4 MiB each) + 1126 bystander flows (disjoint permutation, 4 MiB each).

Key findings (DF):
- **Incast p99 FCT is ~2.74–2.82 ms for all routings** — the hotspot itself is similarly bad regardless of routing.
- **Bystander tail performance differs substantially**: Spritz-Spray(w) achieves ~204 µs p99 vs ~249 µs for Valiant (best baseline), a ~18% improvement.
- Spritz's main benefit is **reducing collateral damage to bystander flows** near the congested incast region.

Run the incast experiment standalone:
```bash
cd htsim/sim/datacenter
python3 simulate_df_no_fail.py --only-experiment incast_bystanders_4MiB
python3 simulate_sf_no_fail.py --only-experiment incast_bystanders_4MiB
```

Generate incast plots:
```bash
bash reproduce.sh plot incast full
```

The `plot_alternative.py` script supports `--flow-kind {incast,bystanders}` and `--incast-dst <node>` to filter flows by destination node for split analysis.

### Notes

- `matplotlib ≥ 3.4` is required for `bar_label()` support. Use a conda/virtualenv if your system Python is too old.
- The `plot.py` script supports `--no-df` and `--no-sf` flags for topology-specific plotting (needed for adversarial experiments where DF and SF use different workload names).
- The `plot_alternative.py` script supports `--flow-kind {incast,bystanders}` with `--incast-dst <node>` for flow-class filtering.
- `*:Zone.Identifier` metadata files are ignored by the launchers and `.gitignore`.