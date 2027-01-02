//          Copyright Rein Halbersma 2027.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

// Has a draughts engine that speaks Hub play for a program that speaks UCI.

#include "bridge.hpp"   // serve
#include "engines.hpp"  // engine_program
#include "programs.hpp" // hub_engine
#include "run.hpp"      // listen, play, say
#include <cstddef>      // size_t
#include <cstdlib>      // EXIT_SUCCESS, _Exit
#include <filesystem>   // path
#include <span>         // span
#include <vector>       // vector

auto main(int argc, char* argv[]) -> int
{
        std::_Exit(protocols::play(std::span(argv, static_cast<std::size_t>(argc)), "hub_to_uci_bridge ENGINE [ARGUMENT]...", [](std::filesystem::path const&, std::vector<std::filesystem::path> const& command) -> int {
                auto const inbox = protocols::listen();
                auto engine      = protocols::engine_program(protocols::hub_engine(command), *inbox);
                protocols::serve(engine, *inbox, protocols::say);
                return EXIT_SUCCESS;
        }));
}
