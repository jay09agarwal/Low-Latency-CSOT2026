#include <benchmark/benchmark.h>
#include "strategy.hpp"
#include <string>

// Declare the factory function from your strategy file
extern "C" csot::Strategy *create_strategy();

static void BM_StrategyOnTick(benchmark::State &state)
{
    // 1. Setup Phase (Not timed)
    csot::Strategy *strategy = create_strategy();
    strategy->on_init();

    // Create a dummy tick
    csot::Tick t;
    std::string sym = "SYM0";
    t.symbol = sym; // Ensure it's a stable string_view
    t.bid_px = 100.0;
    t.ask_px = 100.1;

    // 2. The Hot Loop (This is what gets timed)
    for (auto _ : state)
    {
        // Slightly mutate the price so the CPU's branch predictor
        // doesn't just memorize a perfectly static state
        t.bid_px += 0.0001;
        t.ask_px += 0.0001;

        // Call the strategy and force the compiler to keep the result
        auto orders = strategy->on_tick(t);
        benchmark::DoNotOptimize(orders);
    }

    // 3. Teardown
    delete strategy;
}

// Register the function as a benchmark
BENCHMARK(BM_StrategyOnTick);

// Generate the main() function
BENCHMARK_MAIN();