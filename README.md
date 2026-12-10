# WFC Completability Advisor

WaveFunctionCollapse (WFC) builds levels that look like its training levels, but it knows nothing about jumping, so many of its Mario levels cannot be finished. At 500 columns only 2.5% of plain WFC builds are completable.

This project steers WFC toward completable levels without changing what the levels look like. A small neural network, the advisor, estimates how likely the level is to stay completable after each candidate choice. WFC multiplies its usual pattern weight by that estimate raised to a power λ. With a perfect estimate this gives exactly the distribution of rejection sampling (WFC conditioned on the level being completable), at the cost of one build instead of many.

![Pipeline](docs/pipeline.png)

## How it works

**Generator.** Overlapping 2×2 WFC written in C. Each pattern may only appear on the rows where it appears in the training data, weighted by how often it occurs there. At every step WFC picks the undecided cell with the lowest entropy, samples a pattern, and propagates adjacency constraints.

**Completability check.** A reimplementation of the VGLC platformer pathfinder: breadth-first search over walking, falling and the VGLC jump arcs. On a partial level, undecided tiles count as both solid and empty, so the check only rejects a level once failure is certain.

**Advisor.** An MLP with one hidden layer of 32 units. It reads a window 16 columns wide around the decision (4 channels per tile: can be empty, can be solid, outside the level, share of remaining patterns that are solid). At each decision, candidate patterns are grouped by their solid layout. For each group the cell is restricted to it, constraints are propagated, and the advisor scores the result. A candidate's weight is its frequency times the score to the power λ.

**Labels.** Labelling a choice by whether the whole level was finished gives a test AUC of about 0.58. Most choices have nothing to do with the failure. Instead, a choice is labelled bad only if Mario first gets stuck within 8 columns of it, which raises the AUC to about 0.8. The improved advisor adds comparison data: at about 8% of ground-row decisions, every alternative layout is tried from the same state and scored with 6 plain completions.

**Methods compared.** Plain WFC, rejection sampling, tuned backtracking search, a hand-written avoid-pits rule, sequential Monte Carlo, single advisor builds, and advisor-guided backtracking. The guided variant keeps backtracking but draws the first option at each decision from the advisor's weights. It is the method to use when single builds rarely succeed.

**Evaluation.** Cost is CPU seconds per playable level, so failed builds count against a method. Distortion is the accuracy of a classifier two-sample test (C2ST) between a method's levels and an independent rejection sample, where 0.5 means the two cannot be told apart. It is read against the same test run between two rejection samples (the noise floor).

![Plain WFC level that cannot be finished (top) and an advisor level that can (bottom)](docs/example_levels.png)

*Top: plain WFC, not completable. Bottom: the improved advisor at λ = 4, same width. Both are real generator output drawn with original tile art.*

## Dataset

The levels come from the [Video Game Level Corpus](https://github.com/TheVGLC/TheVGLC) (Summerville et al., 2016). They are not redistributed here; `scripts/get_data.sh` downloads them.

| Game | Levels | Size | Patterns |
|---|---|---|---|
| Super Mario Bros. and Super Mario Bros. 2 (Japan) | 15 + 22 | 14 rows | 336 |
| Super Mario Land | 9 | 16 rows | 282 |
| Kid Icarus | 6 | 16 columns, 160 to 280 rows | 151 |

Jumps use the VGLC `SMB.json` arcs for both Mario games and the VGLC estimated arcs for Kid Icarus. Kid Icarus levels are stored transposed so that the generator always grows levels along its columns.

## Results

All learned results are pooled over three training seeds, with 200 levels per setting.

| Setting | Rejection | Tuned backtracking | Single advisor build | Advisor-guided backtracking |
|---|---|---|---|---|
| Super Mario Bros., 500 columns | 5.62 s | 0.92 s | **0.46 s** | 0.74 s |
| Super Mario Land, 500 columns | 2.99 s | 1.27 s | **0.40 s** | 0.89 s |
| Mario with a designer constraint, 200 columns | ≥ 171 s | 0.38 s | 0.34 s | **0.27 s** |
| Kid Icarus, 200 rows | ≥ 596 s | 2.74 s | 15.2 s | **0.86 s** |

At 100 columns the improved advisor (λ = 4) finishes 90% of single builds with a C2ST of 0.512, inside the noise floor of 0.522. At 500 columns every fast method can be told apart from rejection sampling (C2ST 0.64 to 0.65). Backtracking leaves more pits than rejection and the advisor slightly fewer. In the Mario AI Framework, Baumgarten's A* agent finished 79% of advisor levels and 60% of rejection levels at 200 columns.

In Kid Icarus at 200 rows the single-build advisor produced a playable level for only two of the three seeds, so its cost averages those two. A ≥ marks a lower bound where rejection runs hit the time limit. Times are CPU seconds per playable level on a 2-core cloud machine; compare them within one machine only.

## Running it

You need a C compiler, `make` and Python 3.10 or newer.

```bash
pip install -r requirements.txt
scripts/get_data.sh
make -C generator
python -m pytest
```

The tests build the generator and check that it is deterministic, that rejection and backtracking only return completable levels, that the check agrees with itself on saved levels, that the advisor beats plain WFC, and that the shipped model files can be rebuilt from the corpus.

A short run of the main comparison (about a minute on two cores) prints a results table and writes a cost plot to `runs/quickstart_summary/cost.png`:

```bash
scripts/quickstart.sh
```

### With Docker

```bash
docker build -t wfc-advisor .
docker run --rm wfc-advisor
docker run --rm -v "$PWD/runs:/app/runs" wfc-advisor scripts/quickstart.sh
```

The first `run` executes the test suite. The second runs the quick comparison and leaves its output in `./runs`.

### Generating levels

The trained advisors are included, so you can generate levels straight away. The commands below are run from the repository root.

```bash
python -m wfc_advisor experiment --methods advM4s1 --widths 300 --levels 20 --out runs/demo
python -m wfc_advisor render --levels runs/demo/advM4s1_w300.levels --index 0 --out level.png
```

The C generator can also be called directly, for example `generator/bin/wfc_smb models/smb/model.txt adv 300 20 1 runs/demo/adv mlp=models/smb/improved_s1.mlp lambda=4 rows=3`. Its modes are `plain`, `reject`, `rule`, `adv`, `advrej`, `search`, `advsearch`, `smc`, `data` and `check`. Each run writes a `.levels` file and a `.jsonl` file with one line of statistics per level.

Method names in `experiment` follow the paper: `plain`, `reject`, `reject2` (the independent reference sample), `searchT`, `rule`, `advM4s1` (λ = 4, seed 1), `advM2s1`, `advsearchM4s1` and `smcMs1`. Use `--game sml` or `--game ki` for the other games and `--constraint 20` for the designer constraint.

### Training advisors

```bash
python -m wfc_advisor make-data --seed 1 --out runs/data
python -m wfc_advisor train --seed 1 --data runs/data --out runs/advisors
```

`make-data` samples training states from 15,000 plain runs plus comparison data from 6,000 more, about 500 MB per seed. `train` fits the improved, local-label and whole-level advisors and reports their test scores. `scripts/train_advisors.sh` repeats this for all three seeds.

### Reproducing the paper

`scripts/reproduce_paper.sh` runs every setting in the results table. It takes several hours on four cores; set `LEVELS` to a smaller number for a quicker pass. Each `summarize` step writes `summary.json` and `table.csv` with success rates, Wilson intervals, costs, C2ST scores, noise floors and Cliff's delta against rejection sampling.

### Playtesting in the Mario AI Framework

`python -m wfc_advisor playtest --levels runs/demo/advM4s1_w300.levels` converts levels to the [Mario AI Framework](https://github.com/amidos2006/Mario-AI-Framework) format. `playtest/Runner.java` plays them with Robin Baumgarten's A* agent; compile it against the framework (we used commit `b0f01f2`) and run `java Runner NAME manifest.tsv 400 out.jsonl`.

## Citing

If you use this code, please cite the repository:

```bibtex
@software{mekuria2026wfcadvisor,
  author  = {Mekuria, Nathan and Vidyarthi, Aditi},
  title   = {{WFC} Completability Advisor: Steering {WaveFunctionCollapse} toward Completable Platformer Levels},
  year    = {2026},
  version = {1.0.0},
  license = {MIT}
}
```

GitHub also reads `CITATION.cff` and shows a "Cite this repository" button.

## License

MIT, see [LICENSE](LICENSE). The VGLC levels and the Mario AI Framework have their own licenses. The tile art in the renders was drawn in code for this project and does not use any game's graphics.
