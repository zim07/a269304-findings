#!/bin/bash
# family comparison (7 orbits, with lag tables) and positive controls (orbit of 1 vs R1 / R2, no orbit-history features)
cd "$(dirname "$0")"
F="data/m0_1.bin data/m0_336798560.bin data/m0_99979167389.bin data/m0_99986238743.bin data/m0_99987938086.bin data/m0_99989261175.bin data/m0_99999498488.bin"
case "$1" in
  fam)  ./ana 1 0 out/fam $F > out/fam_nb.txt && python3 stats.py out/fam > out/fam_stats.txt ;;
  r1)   ./ana 0 786432 out/ctl_r1 data/m0_1.bin data/m1_1.bin > out/ctl_r1_nb.txt && python3 stats.py out/ctl_r1 18,19 > out/ctl_r1_stats.txt ;;
  r2)   ./ana 0 786432 out/ctl_r2 data/m0_1.bin data/m2_1.bin > out/ctl_r2_nb.txt && python3 stats.py out/ctl_r2 18,19 > out/ctl_r2_stats.txt ;;
esac
