//          Copyright Rein Halbersma 2027.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

// Has a draughts engine play for a program that speaks UCI.
//
// usage: hub_to_uci_bridge hub ENGINE [ARGUMENT]...
//        hub_to_uci_bridge cb LIBRARY
//        hub_to_uci_bridge dxp HOST[:PORT] | COM1 | /dev/DEVICE | DAM.EXE
//
// The engine speaks Hub, or one of the two other protocols of draughts engines, for which there is a bridge to Hub in the folder
// of this program.

#include "hub_to_uci_bridge.hpp" // from_caller, news, serve
#include "mailbox.hpp"           // mailbox
#include "programs.hpp"          // find_program, program
#include <cstddef>               // size_t
#include <cstdlib>               // EXIT_FAILURE, EXIT_SUCCESS, _Exit
#include <exception>             // exception
#include <filesystem>            // absolute
#include <format>                // format
#include <iostream>              // cerr, cin, cout
#include <memory>                // make_shared
#include <span>                  // span
#include <string>                // getline, string
#include <string_view>           // string_view
#include <thread>                // thread

namespace {

using namespace protocols; // NOLINT(google-build-using-namespace): this is their program

void say(std::string_view text)
{
        std::cout << text << '\n';
        std::cout.flush();
}

void play(program const& p)
{
        // The thread that waits for the caller keeps it. The caller may say nothing more when the engine ends, and so nobody waits
        // for that thread.
        auto const inbox = std::make_shared<mailbox<news>>();
        std::thread([inbox] -> void {
                for (auto text = std::string(); std::getline(std::cin, text);) {
                        inbox->push(from_caller(text));
                }
                inbox->push(from_caller("quit"));
        }).detach();
        serve(p, *inbox, say);
}

} // namespace

// NOLINTNEXTLINE(bugprone-exception-escape): an error in reporting an error may end the program
auto main(int argc, char* argv[]) -> int
{
        auto const args = std::span(argv, static_cast<std::size_t>(argc));
        if (args.size() < 3) {
                std::cerr << "usage: hub_to_uci_bridge hub|cb|dxp ENGINE [ARGUMENT]...\n";
                return EXIT_FAILURE;
        }
        auto status = EXIT_SUCCESS;
        try {
                play(find_program(std::filesystem::absolute(args[0]).parent_path(), args[1], {args.begin() + 2, args.end()}));
        } catch (std::exception const& e) {
                // The caller shows one of them to its user.
                say(std::format("info string {}", e.what()));
                std::cerr << e.what() << '\n';
                status = EXIT_FAILURE;
        }
        // Not by returning, as one thread may still wait for the caller.
        std::_Exit(status);
}
