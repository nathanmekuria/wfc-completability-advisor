#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
make -s -C generator
workers="${WORKERS:-4}"
levels="${LEVELS:-200}"
run() { python -m wfc_advisor experiment "$@" --levels "$levels" --workers "$workers"; }

for seed in 1 2 3; do
    for game in smb sml; do
        run --game "$game" --seed "$seed" --widths 100,200,300,500 --out "runs/$game" \
            --methods "advM4s$seed,advM2s$seed,advsearchM4s$seed"
    done
    run --game smb --seed "$seed" --widths 100,150,200 --constraint 20 --out runs/smb_constrained \
        --methods "advM4s$seed,advM2s$seed,advsearchM4s$seed"
    run --game ki --seed "$seed" --widths 30,50,100,200 --out runs/ki --methods "advM4s$seed,advsearchM4s$seed"
done
for game in smb sml; do
    run --game "$game" --widths 100,200,300,500 --out "runs/$game" --methods plain,reject,reject2,searchT,rule,smcMs1
    python -m wfc_advisor summarize --game "$game" --results "runs/$game" --out "runs/${game}_summary"
done
run --game smb --widths 100,150,200 --constraint 20 --out runs/smb_constrained --methods plain,reject,reject2,searchT
python -m wfc_advisor summarize --game smb --results runs/smb_constrained --out runs/smb_constrained_summary
run --game ki --widths 30,50,100,200 --out runs/ki --methods plain,reject,reject2,searchT
python -m wfc_advisor summarize --game ki --results runs/ki --out runs/ki_summary
