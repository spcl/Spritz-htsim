#!/bin/bash -l
#SBATCH --job-name=uec-simulate
#SBATCH --nodes=1
#SBATCH --gpus-per-node=0
#SBATCH --mem=80G
#SBATCH --ntasks-per-node=1
#SBATCH --cpus-per-task=1
#SBATCH --partition=plgrid-gpu-a100 # PLGrid
#SBATCH --time=24:00:00             # Total run time limit (HH:MM:SS)

# Setup environment
# module load GCC/13.2.0 GCCcore/13.2.0 Python/3.11.5  # Adjust for your cluster
# source $SCRATCH/uec/uec_env/bin/activate             # Adjust for your environment

# Build
cd $SCRATCH/Spritz-htsim/htsim/sim
make clean
make all

# Run
cd $SCRATCH/Spritz-htsim/htsim/sim/datacenter
python simulate_df_no_fail.py > /dev/null 2> simulate_df_no_fail_error.log
python simulate_df_fail_2p.py > /dev/null 2> simulate_df_fail_2p_error.log
python simulate_sf_no_fail.py > /dev/null 2> simulate_sf_no_fail_error.log
python simulate_sf_fail_2p.py > /dev/null 2> simulate_sf_fail_2p_error.log