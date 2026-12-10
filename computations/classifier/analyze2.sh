#!/bin/bash
# round 2: feature set 2 family comparison (diagonal lag tables) and control R3 (orbit of 1 vs terms of random orbits)
cd "$(dirname "$0")"
S="data/s2_1.bin data/s2_336798560.bin data/s2_99979167389.bin data/s2_99986238743.bin data/s2_99987938086.bin data/s2_99989261175.bin data/s2_99999498488.bin"
case "$1" in
  fam2) cp names2.txt out/fam2.names; ./ana35 2 0 out/fam2 $S > out/fam2_nb.txt && python3 stats.py out/fam2 > out/fam2_stats.txt
        python3 robust.py 20000 --names names2.txt $S > out/fam2_robust_B20000.txt ;;
  famperm) python3 stats.py out/fam > out/fam_stats.txt ;;
  r3)   for k in 10; do ./ana 0 786432 out/ctl_r3k$k data/m0_1.bin data/m3k${k}_1.bin > out/ctl_r3k${k}_nb.txt && python3 stats.py out/ctl_r3k$k 18,19 > out/ctl_r3k${k}_stats.txt; done ;;
esac
