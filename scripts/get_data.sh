#!/usr/bin/env bash
set -euo pipefail
target="${VGLC_DIR:-$(dirname "$0")/../data/vglc}"
if [ -d "$target/Super Mario Bros" ]; then
    echo "VGLC already present in $target"
    exit 0
fi
mkdir -p "$(dirname "$target")"
git clone --depth 1 https://github.com/TheVGLC/TheVGLC.git "$target"
echo "VGLC downloaded to $target"
