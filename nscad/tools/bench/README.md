# Kernel benchmark harness

Opt-in. The default configure does not build it and does not register it with ctest.

```
cmake -S . -B build/bench -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DNSCAD_BUILD_TESTS=ON -DNSCAD_BUILD_BENCH=ON
cmake --build build/bench -j 6 --target kernel_bench --target kernel_bench_alloc
build/bench/kernel_bench --smoke
build/bench/kernel_bench_alloc --smoke
```

`kernel_bench` measures time. It does not replace `operator new`. Its allocation columns are empty.

`kernel_bench_alloc` runs the same scenarios with a counting `operator new` linked only into that program. It reports `allocs`, `alloc_bytes` (the sum of requested sizes, not the allocator header), and `peak_live_bytes` from the run whose own clock is the median. Its time columns are empty.

`--smoke` runs four scenarios at a fixed tiny N (comb boolean 2, comb offset 2, serialize round trip 4, simplify ring 8). It exits 0 when each run returns a result and the size and checksum agree across the five measured runs. One warmup run is not reported. It is the only mode ctest runs, and only when `NSCAD_BUILD_BENCH` is ON together with the tests option. The test does not compare times.

`--full` doubles N from 1 up to 32 for the comb scenarios, up to 64 for the round trip, and up to 16384 for the simplify ring. Run it by hand. It is not a gate.

`--scenario NAME` limits the run to one of `boolean_comb`, `offset_comb`, `round_trip`, `simplify_ring`. It still needs `--smoke` or `--full`.

Stdout is one format. The default is CSV, one row per scenario and N, no header:

```
scenario,n,median_ns,min_ns,max_ns,allocs,peak_live_bytes,result_size,result_checksum,alloc_bytes,mean_ns,p95_ns,mad_ns,cv
```

`p95_ns` is empty when a row has fewer than 20 repetitions. Smoke uses 5, so that field is empty. A second run of the same program matches on `scenario`, `n`, `allocs`, `alloc_bytes`, `peak_live_bytes`, `result_size`, and `result_checksum`. Time and `cv` are not compared.

```
cut -d, -f1,2,6,7,8,9
```

still selects scenario, n, allocs, peak, size, and checksum.

`--format jsonl` writes a header line (`nscad-bench-run/1`, whether the counter is linked, pointer bits, and the mode) and then one object per row. `result_checksum` is a decimal string, not a JSON number. The header carries no clock and no machine name.

`tools/bench/scripts/compare.py` reads two JSONL files from the same program. It uses only the Python standard library and is not part of the build. It exits 1 when a row is missing or when a deterministic field differs. Time and `cv` do not change the exit status.
