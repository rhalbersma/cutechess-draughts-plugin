//          Copyright Rein Halbersma 2027.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef PROTOCOLS_DRAUGHTS_GAME_HPP
#define PROTOCOLS_DRAUGHTS_GAME_HPP

#include <ludi/dref.h> // dref_*
#include <cstddef>     // size_t
#include <memory>      // unique_ptr
#include <string>      // string
#include <vector>      // vector

namespace protocols {

// A game of the referee, for its moves and its positions in the notation of Hub.
class draughts_game
{
        struct destroy
        {
                void operator()(dref_game* g) const
                {
                        dref_destroy(g);
                }
        };

        std::unique_ptr<dref_game, destroy> m_game;

        [[nodiscard]] static auto text_of(auto const& write)
                -> std::string
        {
                auto const size = write(nullptr, 0) + 1;
                auto text       = std::vector<char>(static_cast<std::size_t>(size));
                static_cast<void>(write(text.data(), size));
                return {text.data()};
        }

public:
        explicit draughts_game(int variant)
                : m_game(dref_create(variant))
        {}

        draughts_game(draughts_game const& other)
                : m_game(dref_clone(other.m_game.get()))
        {}

        draughts_game(draughts_game&&)                         = default;
        auto operator=(draughts_game const&) -> draughts_game& = delete;
        auto operator=(draughts_game&&) -> draughts_game&      = default;
        ~draughts_game()                                       = default;

        [[nodiscard]] auto set_fen(std::string const& fen)
                -> bool
        {
                return dref_set_fen(m_game.get(), fen.c_str()) == 1;
        }

        // Makes a move, if it is legal. Returns the same move as the referee writes it, or nothing.
        [[nodiscard]] auto make(std::string const& move)
                -> std::string
        {
                auto const index = dref_find_move(m_game.get(), move.c_str());
                if (index < 0) {
                        return "";
                }
                auto text = text_of([&](char* t, int size) -> int { return dref_move_text(m_game.get(), index, DREF_HUB, t, size); });
                static_cast<void>(dref_make(m_game.get(), index));
                return text;
        }

        // The argument of pos.
        [[nodiscard]] auto hub_position() const
                -> std::string
        {
                return text_of([&](char* t, int size) -> int { return dref_hub_position(m_game.get(), t, size); });
        }

        [[nodiscard]] auto is_white_to_move() const
                -> bool
        {
                return text_of([&](char* t, int size) -> int { return dref_squares(m_game.get(), t, size); }).starts_with('W');
        }
};

} // namespace protocols

#endif // PROTOCOLS_DRAUGHTS_GAME_HPP
