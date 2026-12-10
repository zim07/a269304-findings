#!/bin/bash
# final.sh: final data pass (features for any unprocessed run, matched baselines, analyses). Outputs in logs/.
cd "$(dirname "$0")"
for f in logs/mz_*.txt; do r=${f#logs/mz_}; r=${r%.txt}; [ "$r" = "" ] && continue; grep -q "^# done" $f || { echo "skip unfinished $f"; rm -f logs/fm_$r.txt; continue; }; [ -s logs/fm_$r.txt ] || ./feat m < $f > logs/fm_$r.txt; done
rm -f logs/bl_*.txt; for c in 0 1 2 3; do python3 mkbase.py $c 4 2000 & done; wait
python3 analyze.py > logs/analyze_out.txt 2>&1
python3 q14.py > logs/q14_out.txt 2>&1
python3 mfit.py logs/mz_L9_s1.txt logs/mz_L10_s1.txt logs/mz_L11_s1.txt logs/mz_L12_s1.txt $(ls logs/mz_k*.txt logs/mz_h*.txt | sort -V) > logs/mfit_out.txt 2>&1
echo done > logs/final.done
