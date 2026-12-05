#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
make -s -C generator
game="${GAME:-smb}"
for seed in 1 2 3; do
    python -m wfc_advisor make-data --game "$game" --seed "$seed" --out "runs/data_$game" --workers "${WORKERS:-4}"
    python -m wfc_advisor train --game "$game" --seed "$seed" --data "runs/data_$game" --out "runs/advisors_$game"
done
