#!/usr/bin/env bash
set -e

make
mkdir -p results

DATA_FILE="data/wt40.txt"
BEST_FILE="data/wtopt40.txt"
JOB_COUNT=40
INSTANCE_COUNT=20
ITERATIONS=5000

for P in 1 2 4 8 16
do
    echo "Running with $P MPI processes..."
    mpirun --allow-run-as-root --oversubscribe -np "$P" ./program "$DATA_FILE" "$JOB_COUNT" "$INSTANCE_COUNT" "$ITERATIONS" "$BEST_FILE" > "results/wt40_np${P}.csv"
done

echo "Done. CSV files are in results directory."
