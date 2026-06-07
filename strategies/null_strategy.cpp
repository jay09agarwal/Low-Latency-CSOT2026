#include "strategy.hpp"
#include "null_strategy.hpp"

extern "C" csot::Strategy *create_strategy()
{
    return new csot::NullStrategy();
}