#pragma once

#include "strategy.hpp"
#include <vector>
#include <string>

namespace csot
{
    std::vector<csot::Tick> load_ticks(const std::string &path);

    void measure_time(const std::vector<csot::Tick>& ticks, Strategy* strategy);
}