# WFC Completability Advisor

Course project for CMPUT 652 (procedural content generation via machine learning).

WaveFunctionCollapse builds Mario levels that look like the originals but often cannot be finished. The plan is to
learn a small advisor that tells WFC which choices keep the level completable, and to compare it with rejection
sampling and backtracking search.

## Building

```bash
pip install -r requirements.txt
scripts/get_data.sh
make -C generator
python -m pytest
```
