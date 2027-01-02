//          Copyright Rein Halbersma 2027.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

// Has a draughts engine for CheckerBoard play for a program that speaks UCI. GAME is for an engine that says it plays another one,
// such as brazilian.

#include "bridge.hpp"        // serve
#include "engines.hpp"       // engine_thread
#include "programs.hpp"      // checkerboard_folder, existing_library, other_checkerboard_bridge
#include "run.hpp"           // listen, play, say
#include <cb_engine.hpp>     // run
#include <child_process.hpp> // run_instead
#include <cstddef>           // size_t
#include <cstdlib>           // EXIT_SUCCESS, _Exit
#include <filesystem>        // current_path, path
#include <optional>          // nullopt, optional
#include <span>              // span
#include <string>            // string
#include <utility>           // move
#include <vector>            // vector

auto main(int argc, char* argv[]) -> int
{
        std::_Exit(protocols::play(std::span(argv, static_cast<std::size_t>(argc)), "cb_to_uci_bridge LIBRARY [GAME]", [](std::filesystem::path const& folder, std::vector<std::filesystem::path> const& command) -> int {
                auto const library = protocols::existing_library(command.front());
                if (auto const other = protocols::other_checkerboard_bridge(library, {command.begin() + 1, command.end()}, folder); other) {
                        return processes::run_instead(other->command, other->arguments);
                }
                std::filesystem::current_path(protocols::checkerboard_folder(library));
                auto const game  = command.size() > 1 ? std::optional(command[1].string()) : std::nullopt;
                auto const inbox = protocols::listen();
                auto engine      = protocols::engine_thread([=](protocols::engine_thread::listener listen, protocols::engine_thread::speaker speak) -> void {
                        cb_engine::run(library.string(), game, std::move(listen), std::move(speak));
                },
                                                            inbox);
                protocols::serve(engine, *inbox, protocols::say);
                return EXIT_SUCCESS;
        }));
}
