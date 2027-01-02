//          Copyright Rein Halbersma 2027.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <boost/test/unit_test.hpp> // BOOST_AUTO_TEST_CASE, BOOST_AUTO_TEST_SUITE, BOOST_AUTO_TEST_SUITE_END, BOOST_CHECK, BOOST_CHECK_EQUAL, BOOST_CHECK_THROW, BOOST_REQUIRE_EQUAL
#include <child_process.hpp>        // child_process
#include <hub_to_uci_bridge.hpp>    // from_caller, news, serve
#include <mailbox.hpp>              // mailbox
#include <chrono>                   // milliseconds, seconds, steady_clock
#include <filesystem>               // current_path, path
#include <stdexcept>                // runtime_error
#include <string>                   // string
#include <string_view>              // string_view
#include <vector>                   // vector
#ifndef _WIN32
#include <sys/resource.h> // RLIMIT_NOFILE, getrlimit, rlimit, rlim_t, setrlimit
#include <unistd.h>       // close, dup
#endif

namespace {

namespace fs = std::filesystem;

using protocols::child_process;

// What the program says until this line, and the line itself, each followed by a bar; and at its end, what there was.
auto until(child_process& program, std::string_view last)
        -> std::string
{
        auto all = std::string();
        while (auto const line = program.receive()) {
                all += *line + '|';
                if (*line == last) {
                        break;
                }
        }
        return all;
}

auto bridge_to(std::vector<fs::path> arguments)
        -> child_process
{
        arguments.insert(arguments.begin(), "hub");
        return {BRIDGE, arguments, fs::current_path()};
}

} // namespace

BOOST_AUTO_TEST_SUITE(Session)

BOOST_AUTO_TEST_CASE(AGameOfOneMove)
{
        auto bridge = bridge_to({ENGINE});
        bridge.send("uci");
        BOOST_CHECK_EQUAL(until(bridge, "uciok"), "id name Test 1|option name UCI_Variant type combo default international var international|option name Ponder type check default false|uciok|");
        bridge.send("ucinewgame");
        bridge.send("isready");
        BOOST_CHECK_EQUAL(until(bridge, "readyok"), "readyok|");
        bridge.send("position startpos");
        bridge.send("go wtime 1000 btime 1000");
        BOOST_CHECK_EQUAL(until(bridge, "bestmove 32-28"), "bestmove 32-28|");
        bridge.send("quit");
        BOOST_CHECK_EQUAL(until(bridge, ""), "");
}

BOOST_AUTO_TEST_CASE(TheEndOfTheInputIsTheEnd)
{
        auto bridge = bridge_to({ENGINE});
        bridge.close_input();
        bridge.close_input();
        bridge.send("uci"); // to nobody
        BOOST_CHECK(not until(bridge, "").contains("uciok"));
}

BOOST_AUTO_TEST_CASE(AnEngineThatEndsIsReported)
{
        auto bridge = bridge_to({ENGINE, "short"});
        bridge.send("uci");
        bridge.send("ucinewgame");
        bridge.send("position startpos");
        bridge.send("go depth 1");
        BOOST_CHECK(until(bridge, "").ends_with("uciok|info string the engine has ended|"));
}

BOOST_AUTO_TEST_CASE(AnEngineThatDoesNotEndIsEnded)
{
        auto const start = std::chrono::steady_clock::now();
        auto bridge      = bridge_to({ENGINE, "deaf"});
        bridge.send("uci");
        static_cast<void>(until(bridge, "uciok"));
        bridge.send("quit");
        BOOST_CHECK_EQUAL(until(bridge, ""), "");
        BOOST_CHECK(std::chrono::steady_clock::now() > start + std::chrono::seconds(1));
}

BOOST_AUTO_TEST_CASE(AProgramEndsWhenItIsToldToOrAfterATime)
{
        for (auto const* const fault : {"", "deaf"}) {
                auto engine = child_process(ENGINE, {fault}, fs::current_path());
                engine.send("hub");
                BOOST_CHECK(until(engine, "wait").ends_with("wait|"));
                engine.send("quit");
                engine.end(std::chrono::milliseconds(200));
                BOOST_CHECK_EQUAL(until(engine, ""), "");
                engine.send("hub"); // which nobody reads
        }
}

BOOST_AUTO_TEST_CASE(AnEngineThatIsNotThere)
{
        BOOST_CHECK_THROW(child_process("no-such-engine", {}, fs::current_path()), std::runtime_error);
        BOOST_CHECK_THROW(child_process(ENGINE, {}, "no-such-folder"), std::runtime_error);

        auto bridge = bridge_to({"no-such-engine"});
        BOOST_CHECK(until(bridge, "").starts_with("info string cannot start no-such-engine: "));
}

#ifndef _WIN32
BOOST_AUTO_TEST_CASE(ThereIsNoRoomForPipes)
{
        auto old = rlimit();
        BOOST_REQUIRE_EQUAL(getrlimit(RLIMIT_NOFILE, &old), 0);
        auto const next = dup(0); // the first that is free
        close(next);
        for (auto const room : {0, 2}) {
                auto const limit = rlimit{.rlim_cur = static_cast<rlim_t>(next + room), .rlim_max = old.rlim_max};
                BOOST_REQUIRE_EQUAL(setrlimit(RLIMIT_NOFILE, &limit), 0);
                BOOST_CHECK_THROW(child_process(ENGINE, {}, fs::current_path()), std::runtime_error);
                BOOST_REQUIRE_EQUAL(setrlimit(RLIMIT_NOFILE, &old), 0);
        }
}
#endif

BOOST_AUTO_TEST_CASE(AnEngineWithoutAClockIsStopped)
{
        auto inbox     = protocols::mailbox<protocols::news>();
        auto said      = std::string();
        auto const say = [&](std::string_view text) -> void {
                said += text;
                said += '|';
                if (text.starts_with("bestmove")) {
                        inbox.push(protocols::from_caller("quit"));
                }
        };
        for (auto const* const text : {"uci", "ucinewgame", "position startpos", "go wtime 100 btime 100"}) {
                inbox.push(protocols::from_caller(text));
        }
        protocols::serve({.command = ENGINE, .arguments = {"slow"}, .directory = fs::current_path(), .needs_limit = true}, inbox, say);
        BOOST_CHECK(said.ends_with("uciok|bestmove 32-28|"));
}

BOOST_AUTO_TEST_SUITE_END()
