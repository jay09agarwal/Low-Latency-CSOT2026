# Week 1 Submission - Reference Mean-Reversion Strategy

## Build Instructions
Compiled using GCC (C++20) with O3 optimization. The strategy is built as a dynamically loaded shared object (`.so`), and the engine is linked with `dl`:

# Build Strategy Plugin
g++ -O3 -std=c++20 -fPIC -shared -I include strategies/spec_strategy.cpp -o spec_strategy.so

# Build Main Engine
g++ -O3 -std=c++20 -I include src/main.cpp src/engine.cpp -ldl -lpthread -o quant_runner


## Hardware
* **CPU:** 4x aarch64 Virtual CPUs (Apple Silicon Host)
* **RAM:** 2.6 GiB
* **OS / Kernel:** Linux aarch64

## Headline Latency Numbers
Tested on the reference implementation using `spec_strategy.cpp` and `tiny.csv` (10,000 ticks):
* **Median (p50):** <= 64 ns
* **p99:** <= 256 ns
* **p999:** <= 512 ns
*(Note: Micro-benchmarking isolated `on_tick` achieved ~4.11 ns natively).*

## Correctness
My order stream perfectly matches the reference spec on both `tiny.csv` and `synthetic_small.csv`.

## Performance Profiling (Valgrind / Cachegrind)
*(Note: Executed in an Apple Silicon VM environment where hardware PMUs are restricted; utilizing Cachegrind for instruction reference approximation).*


--- Telemetry Metrics ---<br>
count = 10000<br>
p50  <= 1024 ns<br>
p90  <= 1024 ns<br>
p99  <= 1024 ns<br>
p999 <= 65536 ns<br>
==6959==<br>
==6959== I refs:      64,240,999<br><br>

*(Note: The latency metrics in this specific snippet are heavily inflated due to Valgrind's software simulation overhead).*
