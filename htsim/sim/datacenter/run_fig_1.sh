#!/bin/bash

python3 plot_alternative.py --experiment permutation_global_4MiB --sf-topo p7q9 --detail-type ooo_avg --outfile figures/sf_perm.pdf --no-show --no-y-titles

python3 plot_alternative.py --experiment adv_all_4MiB --sf-topo p7q9 --detail-type ooo_avg --outfile figures/sf_adv.pdf --no-show --no-y-titles

python3 plot_alternative.py --experiment permutation_global_4MiB --df-topo p4a8h4 --detail-type ooo_avg --outfile figures/df_perm.pdf --no-show --fig-width 3.35

python3 plot_alternative.py --experiment adv_i5_4MiB --df-topo p4a8h4 --detail-type ooo_avg --outfile figures/df_adv.pdf --no-show --no-y-titles