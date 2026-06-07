#pragma once
#include "strategy.hpp"

namespace csot
{
    class NullStrategy : public Strategy
    {
    public:
        std::vector<Order> on_tick(const Tick &tick) override
        {
            (void)tick;
            return std::vector<Order>();
        }
    };
}