//          Copyright Rein Halbersma 2027.
// Distributed under the GNU General Public License, version 3 or later.

#ifndef PROTOCOLS_TIME_MANAGER_HPP
#define PROTOCOLS_TIME_MANAGER_HPP

#include <algorithm> // max, min
#include <cmath>     // floor, log10, pow

// The state of the clocks, in milliseconds.
struct clock_state
{
        int time_left;
        int increment;
        int moves_left; // until the next time control, or 0 if there is none
        int opponent_time_left;
        int ply_count;
};

// Divides the time of a game for an engine that only knows how long to think about one move. This is how Stockfish does it
// (https://github.com/official-stockfish/Stockfish/blob/master/src/timeman.cpp, GNU General Public License, version 3).
class time_manager
{
        int m_overhead;
        double m_adjustment = -1.0; // depends on the time at the first move

public:
        struct plan
        {
                int optimum; // to use on average
                int limit;   // after which the engine has to stop
        };

        explicit time_manager(int overhead)
                : m_overhead(overhead)
        {}

        void new_game()
        {
                m_adjustment = -1.0;
        }

        // NOLINTBEGIN(readability-magic-numbers): those of Stockfish
        [[nodiscard]] auto operator()(clock_state const& c)
                -> plan
        {
                auto const time = std::max(c.time_left, 1);

                // The number of moves to plan for, which is less in the last second.
                auto moves = c.moves_left > 0 ? std::min(c.moves_left, 50) : 50;
                if (time < 1000 and c.moves_left == 0) {
                        moves = static_cast<int>(time * 0.05);
                }
                auto const overhead  = m_overhead * (2 + moves);
                auto const time_left = static_cast<double>(std::max(1, time + (c.increment * (moves - 1)) - overhead));

                auto scale = 0.0;
                if (c.moves_left == 0) {
                        if (m_adjustment < 0) {
                                m_adjustment = (0.3272 * std::log10(time_left)) - 0.4141;
                        }
                        auto const constant = std::min(0.0029869 + (0.00033554 * std::log10(time / 1000.0)), 0.004905);
                        scale               = std::min(0.012112 + (std::pow(c.ply_count + 3.22713, 0.46866) * constant), 0.19404 * time / time_left) * m_adjustment;
                } else {
                        scale = std::min((0.88 + (c.ply_count / 116.4)) / moves, 0.88 * time / time_left);
                }
                // Less for a player who is behind on the clock.
                if (c.moves_left != 1) {
                        auto const advantage = (time - c.opponent_time_left) / (1.0 + time + c.opponent_time_left);
                        scale *= 1 + (0.9 * std::min(advantage, 0.0));
                }
                auto const optimum = std::max(1.0, std::floor(scale * time_left));
                auto const limit   = std::max(optimum, (0.8097 * time) - m_overhead);
                return {.optimum = static_cast<int>(optimum), .limit = static_cast<int>(limit)};
        }
        // NOLINTEND(readability-magic-numbers)
};

#endif // PROTOCOLS_TIME_MANAGER_HPP
