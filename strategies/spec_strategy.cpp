#include "strategy.hpp"
#include <array>
#include <vector>
#include <string>
#include <string_view>
#include <cmath>

namespace csot
{
    struct alignas(64) SymbolState
    {
        double mids[64];  // rolling mid-price window
        uint32_t count;   // number of valid entries seen so far, capped at 64
        uint32_t head;    // index where the next mid-price will be written
        int32_t position; // -1, 0, or +1
        double sum;       // sum of mid prices of last 64 ticks
        double sq;        // sum of squares of mid prices of last 64 ticks
    };

    class SpecStrategy : public Strategy
    {

        const uint8_t WINDOW = 64, ORDER_QTY = 1, MAX_ABS_POSITION = 1;
        const double ENTRY_Z = 2.0, EXIT_Z = 0.5, EPSILON_STDDEV = 1E-9;

        std::array<SymbolState, 64> symbol_states;
        std::array<const char *, 64> seen_symbols;
        uint8_t symbol_count;

    public:
        void on_init()
        {
            symbol_count = 0;
        }

        std::vector<Order> on_tick(const Tick &t) override
        {
            const char *curr_symbol_ptr = t.symbol.data();
            uint8_t symbol_index = symbol_count;
            for (uint8_t i = 0; i < symbol_count; i++)
            {
                if (seen_symbols[i] == curr_symbol_ptr)
                {
                    symbol_index = i;
                    break;
                }
            }

            auto &st = symbol_states[symbol_index];

            if (symbol_index == symbol_count)
            {
                seen_symbols[symbol_count] = curr_symbol_ptr;
                symbol_count++;

                st.count = 0;
                st.head = 0;
                st.position = 0;
                st.sum = 0.0;
                st.sq = 0.0;
            }

            const double mid = (t.bid_px + t.ask_px) * 0.5;

            if (st.count < 64)
            {
                st.mids[st.head] = mid;
                st.sum += mid;
                st.sq += mid * mid;
                ++st.count;
            }
            else
            {
                const double oldest = st.mids[st.head];
                st.sum += mid - oldest;
                st.sq += mid * mid - oldest * oldest;
                st.mids[st.head] = mid;
            }

            st.head = (st.head + 1) & 63;

            if (st.count < WINDOW)
            {
                return {};
            }

            double mean = st.sum / 64;

            double variance = st.sq / 64 - mean * mean;
            double stddev = std::sqrt(variance);

            if (stddev < EPSILON_STDDEV)
            {
                return {};
            }

            double z = (mid - mean) / stddev;

            if (st.position == 0)
            {
                if (z >= ENTRY_Z)
                {
                    return {csot::Order{csot::Order::Side::SELL, t.symbol, t.bid_px, 1}};
                }
                else if (z <= -ENTRY_Z)
                {
                    return {csot::Order{csot::Order::Side::BUY, t.symbol, t.ask_px, 1}};
                }
                else
                {
                    return {};
                }
            }
            else if (st.position > 0 and std::abs(z) <= EXIT_Z)
            {
                return {csot::Order{csot::Order::Side::SELL, t.symbol, t.bid_px, static_cast<uint32_t>(st.position)}};
            }
            else if (st.position < 0 and std::abs(z) <= EXIT_Z)
            {
                return {csot::Order{csot::Order::Side::BUY, t.symbol, t.ask_px, static_cast<uint32_t>(-st.position)}};
            }

            return {};
            ;
        }

        void on_fill(const Order &o, double fill_price, uint32_t fill_qty)
        {
            const char *curr_symbol_ptr = o.symbol.data();
            uint8_t symbol_index;
            for (uint8_t i = 0; i < symbol_count; i++)
            {
                if (seen_symbols[i] == curr_symbol_ptr)
                {
                    symbol_index = i;
                    break;
                }
            }

            auto &st = symbol_states[symbol_index];

            if (o.side == csot::Order::Side::BUY)
            {
                st.position += static_cast<int32_t>(fill_qty);
            }
            else
            {
                st.position -= static_cast<int32_t>(fill_qty);
            }

            return;
        }
    };
}

extern "C" csot::Strategy *create_strategy()
{
    return new csot::SpecStrategy();
}