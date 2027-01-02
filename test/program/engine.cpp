//          Copyright Rein Halbersma 2027.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <chrono>   // seconds
#include <cstdlib>  // EXIT_FAILURE, EXIT_SUCCESS
#include <iostream> // cin, cout, endl
#include <string>   // getline, string
#include <thread>   // sleep_for

// A Hub engine that always plays 32-28. With an argument it does something wrong: deaf does not end, slow thinks until it
// has to stop, and short ends when it gets a position.
auto main(int argc, char* argv[]) -> int
{
        auto const fault = std::string(argc > 1 ? argv[1] : "");
        auto const say   = [](char const* text) -> void { std::cout << text << std::endl; }; // NOLINT(performance-avoid-endl): the other side waits for it
        auto const play  = [&] -> void { say("done move=32-28"); };
        for (auto line = std::string(); std::getline(std::cin, line);) {
                if (line == "hub") {
                        say("id name=Test version=1\r"); // as some Windows programs on Linux
                        say("param name=variant value=normal type=enum values=normal");
                        say("wait");
                } else if (line == "init") {
                        say("ready");
                } else if (line == "ping") {
                        say("pong");
                } else if (line.starts_with("pos") and fault == "short") {
                        return EXIT_FAILURE;
                } else if ((line == "go think" and fault != "slow") or line == "stop") {
                        play();
                } else if (line == "quit" and fault != "deaf") {
                        return EXIT_SUCCESS;
                }
        }
        while (fault == "deaf") {
                std::this_thread::sleep_for(std::chrono::seconds(1)); // without it the compiler may leave out the loop
        }
}
