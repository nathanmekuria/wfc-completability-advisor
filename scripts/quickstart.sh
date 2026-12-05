#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
make -s -C generator
python -m wfc_advisor experiment --methods plain,reject,reject2,searchT,advM4s1,advsearchM4s1 \
    --widths 100,200 --levels 40 --out runs/quickstart --workers "${WORKERS:-2}"
python -m wfc_advisor summarize --results runs/quickstart --out runs/quickstart_summary
python -m wfc_advisor figure --summary runs/quickstart_summary/summary.json --out runs/quickstart_summary/cost.png
cat runs/quickstart_summary/table.csv
