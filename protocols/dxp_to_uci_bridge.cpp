//          Copyright Rein Halbersma 2027.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

// Has a draughts program that speaks the DamExchange protocol play for one that speaks UCI. It is the follower, which plays
// the games that this one asks for, or the initiator, which connects to this one and asks for them itself.

#include "bridge.hpp"        // serve
#include "engines.hpp"       // engine_thread
#include "programs.hpp"      // address_of, dam_bridge, is_initiator
#include "run.hpp"           // listen, play, say
#include <child_process.hpp> // run_instead
#include <dxp_engine.hpp>    // run
#include <cstddef>           // size_t
#include <cstdlib>           // EXIT_SUCCESS, _Exit
#include <filesystem>        // path
#include <span>              // span
#include <utility>           // move
#include <vector>            // vector

auto main(int argc, char* argv[]) -> int
{
        std::_Exit(protocols::play(std::span(argv, static_cast<std::size_t>(argc)), "dxp_to_uci_bridge HOST[:PORT]|COM1|/dev/DEVICE [follower|initiator] | DAM.EXE", [](std::filesystem::path const& folder, std::vector<std::filesystem::path> const& command) -> int {
                if (auto const dam = protocols::dam_bridge(folder, command); dam) {
                        return processes::run_instead(dam->command, dam->arguments);
                }
                auto const address   = protocols::address_of(command.front().string());
                auto const is_to_ask = protocols::is_initiator({command.begin() + 1, command.end()});
                auto const inbox     = protocols::listen();
                auto engine          = protocols::engine_thread([=](protocols::engine_thread::listener listen, protocols::engine_thread::speaker speak) -> void {
                        dxp_engine::run({.host = address.host, .port = address.port, .device = address.device, .is_to_ask = is_to_ask}, std::move(listen), std::move(speak));
                },
                                                                inbox);
                protocols::serve(engine, *inbox, protocols::say);
                return EXIT_SUCCESS;
        }));
}
