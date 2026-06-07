#include <iostream>
#include <vector>
#include <dlfcn.h> // Required for dynamic library loading primitives on Linux
#include "engine.hpp"
#include "strategy.hpp"

int main(int argc, char *argv[])
{
    // Enforce CLI arguments as stated in the comment block rule
    if (argc < 3)
    {
        std::cerr << "Usage: ./quant_runner <path_to_strategy.so> <path_to_data.csv>\n";
        return 1;
    }

    std::string strategy_so_path = argv[1];
    std::string data_path = argv[2];

    // 1. Ingest market tick data stream
    std::vector<csot::Tick> ticks = csot::load_ticks(data_path);
    if (ticks.empty())
    {
        std::cerr << "[-] Error: Loaded dataset is empty or invalid.\n";
        return 1;
    }

    // 2. Open the Shared Object module at runtime
    void *handle = dlopen(strategy_so_path.c_str(), RTLD_NOW);
    if (!handle)
    {
        std::cerr << "[-] Error loading shared object binary: " << dlerror() << "\n";
        return 1;
    }

    // 3. Resolve the runtime factory symbol location address
    typedef csot::Strategy *(*create_strategy_t)();
    create_strategy_t create_strat_func = reinterpret_cast<create_strategy_t>(dlsym(handle, "create_strategy"));

    const char *dlsym_error = dlerror();
    if (dlsym_error)
    {
        std::cerr << "[-] Error: Cannot load export symbol 'create_strategy': " << dlsym_error << "\n";
        dlclose(handle);
        return 1;
    }

    // 4. Construct strategy context state allocation
    csot::Strategy *strategy = create_strat_func();

    // 5. Initialize internal data structures and spin up the replay tracker loop
    strategy->on_init();
    csot::measure_time(ticks, strategy);

    // 6. Graceful destruction phase
    delete strategy;
    dlclose(handle);
    return 0;
}