//          Copyright Rein Halbersma 2027.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef PROTOCOLS_RUN_HPP
#define PROTOCOLS_RUN_HPP

#include "bridge.hpp"  // failure_of, from_caller, news
#include "mailbox.hpp" // mailbox
#include <cstdlib>     // EXIT_FAILURE
#include <filesystem>  // absolute, path
#include <functional>  // function
#include <iostream>    // cerr, cin, cout
#include <memory>      // make_shared, shared_ptr
#include <span>        // span
#include <string>      // getline, string
#include <string_view> // string_view
#include <thread>      // thread
#include <vector>      // vector

// What the main functions of the bridges have in common.
namespace protocols {

inline void say(std::string_view text)
{
        std::cout << text << '\n';
        std::cout.flush();
}

// The lines of the caller.
[[nodiscard]] inline auto listen()
        -> std::shared_ptr<mailbox<news>>
{
        // The thread that waits for the caller keeps it. The caller may say nothing more when the engine ends, and so nobody waits
        // for that thread.
        auto inbox = std::make_shared<mailbox<news>>();
        std::thread([inbox] -> void {
                for (auto text = std::string(); std::getline(std::cin, text);) {
                        inbox->push(from_caller(text));
                }
                inbox->push(from_caller("quit"));
        }).detach();
        return inbox;
}

// Has a bridge play, which gets the folder of this program and its arguments, and returns the exit status. A bridge ends with that
// by _Exit, and not by returning it, as one thread may still wait for the caller, and another for the engine.
[[nodiscard]] inline auto play(std::span<char* const> args, std::string_view usage, std::function<int(std::filesystem::path const&, std::vector<std::filesystem::path> const&)> const& bridge)
        -> int
{
        if (args.size() < 2) {
                std::cerr << "usage: " << usage << '\n';
                return EXIT_FAILURE;
        }
        auto status        = EXIT_FAILURE;
        auto const failure = failure_of([&] -> void { status = bridge(std::filesystem::absolute(args.front()).parent_path(), {args.begin() + 1, args.end()}); });
        if (failure) {
                // The caller shows one of them to its user.
                say("info string " + *failure);
                std::cerr << *failure << '\n';
        }
        return status;
}

} // namespace protocols

#endif // PROTOCOLS_RUN_HPP
