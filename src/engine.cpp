#include "engine.hpp"
#include "strategy.hpp"
#include "histogram.hpp"
#include <vector>
#include <fstream>
#include <sstream>
#include <deque>
#include <unordered_map>
#include <string_view>
#include <iostream>
#include <chrono>

namespace csot
{
    std::vector<csot::Tick> load_ticks(const std::string &path)
    {
        std::vector<csot::Tick> ticks;

        std::ifstream file(path);
        std::string line;

        std::getline(file, line); // Read the header first

        static std::deque<std::string> symbol_pool;
        static std::unordered_map<std::string, std::string_view> symbol_lookup;

        csot::Tick current_tick;

        while (std::getline(file, line))
        {
            std::stringstream ss(line);
            std::string token;
            uint8_t it = 0;

            while (std::getline(ss, token, ','))
            {
                if (it == 0)
                {
                    current_tick.timestamp_ns = std::stoull(token);
                }
                else if (it == 1)
                {
                    if (!symbol_lookup.contains(token))
                    {
                        symbol_pool.push_back(token);
                        symbol_lookup[token] = symbol_pool.back();
                    }

                    current_tick.symbol = symbol_lookup[token];
                }
                else if (it == 2)
                {
                    current_tick.bid_px = std::stod(token);
                }
                else if (it == 3)
                {
                    current_tick.ask_px = std::stod(token);
                }
                else if (it == 4)
                {
                    current_tick.bid_qty = static_cast<uint32_t>(std::stoul(token));
                }
                else
                {
                    current_tick.ask_qty = static_cast<uint32_t>(std::stoul(token));
                }

                it++;
            }

            ticks.push_back(current_tick);
        }

        return ticks;
    }

    void measure_time(const std::vector<csot::Tick> &ticks, Strategy *strategy)
    {

        csot::LatencyHistogram histogram;
        uint64_t tick_index = 0;

        std::cout << "tick_index,timestamp_ns,symbol,side,price,qty\n";

        for (const csot::Tick &curr_tick : ticks)
        {

            auto start_time = std::chrono::steady_clock::now();

            std::vector<csot::Order> generated_orders = strategy->on_tick(curr_tick);

            auto end_time = std::chrono::steady_clock::now();

            auto latency = std::chrono::duration_cast<std::chrono::nanoseconds>(end_time - start_time).count();

            histogram.record(static_cast<uint64_t>(latency));

            if (!generated_orders.empty())
            {
                const auto &order = generated_orders[0];

                // 1. Print in CSV format required by the spec
                std::cout << tick_index << ","
                          << curr_tick.timestamp_ns << ","
                          << order.symbol << ","
                          << (order.side == csot::Order::Side::BUY ? "BUY" : "SELL") << ","
                          << order.price << ","
                          << order.qty << "\n";

                // 2. SIMULATE IMMEDIATE FILL (Per Section 8 of the spec)
                strategy->on_fill(order, order.price, order.qty);
            }

            tick_index++;
        }

        std::cerr << "\n--- Telemetry Metrics ---\n";
        histogram.print(std::cout);
    }
}