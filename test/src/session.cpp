//          Copyright Rein Halbersma 2027.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <bridge.hpp>               // from_caller, news, serve
#include <boost/test/unit_test.hpp> // BOOST_AUTO_TEST_CASE, BOOST_AUTO_TEST_SUITE, BOOST_AUTO_TEST_SUITE_END, BOOST_CHECK, BOOST_CHECK_EQUAL, BOOST_CHECK_THROW, BOOST_REQUIRE, BOOST_REQUIRE_EQUAL
#include <child_process.hpp>        // child_process
#include <engines.hpp>              // engine_program, engine_thread
#include <mailbox.hpp>              // mailbox
#include <programs.hpp>             // hub_engine
#include <run.hpp>                  // listen, play
#include <chrono>                   // milliseconds, seconds, steady_clock
#include <cstdlib>                  // EXIT_FAILURE, EXIT_SUCCESS
#include <filesystem>               // current_path, path
#include <functional>               // function
#include <initializer_list>         // initializer_list
#include <iostream>                 // cerr, cin, cout
#include <memory>                   // make_shared, make_unique, unique_ptr
#include <sstream>                  // istringstream, ostringstream
#include <stdexcept>                // runtime_error
#include <streambuf>                // streambuf
#include <string>                   // string
#include <string_view>              // string_view
#include <utility>                  // move
#include <variant>                  // get_if
#include <vector>                   // vector
#ifndef _WIN32
#include <sys/resource.h> // RLIMIT_NOFILE, getrlimit, rlimit, rlim_t, setrlimit
#include <unistd.h>       // close, dup
#endif

namespace {

namespace fs = std::filesystem;

using processes::child_process;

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

auto bridge_to(std::vector<fs::path> const& arguments)
        -> child_process
{
        return {HUB_BRIDGE, arguments, fs::current_path()};
}

void send(child_process& program, std::initializer_list<std::string_view> lines)
{
        for (auto const line : lines) {
                program.send(line);
        }
}

using mailbox = protocols::mailbox<protocols::news>;

// What the caller hears of an engine, which it tells to quit after the first move.
template<class Engine>
auto hear_of(Engine& engine, mailbox& inbox)
        -> std::string
{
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
        protocols::serve(engine, inbox, say);
        return said;
}

auto hear_of_thread(std::function<void(protocols::engine_thread::listener, protocols::engine_thread::speaker)> run)
        -> std::string
{
        auto const inbox = std::make_shared<mailbox>();
        auto engine      = protocols::engine_thread(std::move(run), inbox);
        return hear_of(engine, *inbox);
}

// What this program writes meanwhile, and reads if there is input.
class streams
{
        std::istringstream m_input;
        std::ostringstream m_output;
        std::ostringstream m_errors;
        std::streambuf* m_cin;
        std::streambuf* m_cout;
        std::streambuf* m_cerr;

public:
        explicit streams(std::string const& input = "")
                : m_input(input)
                , m_cin(std::cin.rdbuf(m_input.rdbuf()))
                , m_cout(std::cout.rdbuf(m_output.rdbuf()))
                , m_cerr(std::cerr.rdbuf(m_errors.rdbuf()))
        {}

        ~streams()
        {
                std::cin.rdbuf(m_cin);
                std::cin.clear();
                std::cout.rdbuf(m_cout);
                std::cerr.rdbuf(m_cerr);
        }

        streams(streams const&)                    = delete;
        streams(streams&&)                         = delete;
        auto operator=(streams const&) -> streams& = delete;
        auto operator=(streams&&) -> streams&      = delete;

        [[nodiscard]] auto output() const
                -> std::string
        {
                return m_output.str();
        }

        [[nodiscard]] auto errors() const
                -> std::string
        {
                return m_errors.str();
        }
};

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

BOOST_AUTO_TEST_CASE(AnEngineThatIsAnotherProgram)
{
        auto inbox  = mailbox();
        auto engine = protocols::engine_program(protocols::hub_engine({ENGINE}), inbox);
        BOOST_CHECK(hear_of(engine, inbox).ends_with("|bestmove 32-28|"));
}

BOOST_AUTO_TEST_CASE(TheCallerIsHeardUntilItLeaves)
{
        auto const redirected = streams("uci\nisready\n");
        auto const inbox      = protocols::listen();
        for (auto const* const text : {"uci", "isready", "quit"}) {
                auto const heard       = inbox->receive();
                auto const* const from = heard ? std::get_if<protocols::from_caller>(&*heard) : nullptr;
                BOOST_REQUIRE(from != nullptr);
                BOOST_CHECK_EQUAL(from->text, text);
        }
}

BOOST_AUTO_TEST_CASE(ABridgeGetsItsFolderAndItsArguments)
{
        auto const play = [](std::vector<std::string> arguments, std::function<int(std::filesystem::path const&, std::vector<std::filesystem::path> const&)> const& bridge) -> int {
                auto args = std::vector<char*>();
                for (auto& a : arguments) {
                        args.push_back(a.data());
                }
                return protocols::play(args, "bridge ENGINE", bridge);
        };
        constexpr auto status = 7;
        auto const redirected = streams();
        auto const ends       = play({"folder/bridge", "engine", "hub"}, [](std::filesystem::path const& folder, std::vector<std::filesystem::path> const& command) -> int {
                return folder == std::filesystem::current_path() / "folder" and command == std::vector<std::filesystem::path>{"engine", "hub"} ? status : 0;
        });
        BOOST_CHECK_EQUAL(ends, status);
        BOOST_CHECK_EQUAL(redirected.output() + redirected.errors(), "");

        BOOST_CHECK_EQUAL(play({"bridge", "engine"}, [](auto const&, auto const& command) -> int { return command.empty() ? EXIT_SUCCESS : throw std::runtime_error("no engine"); }), EXIT_FAILURE);
        BOOST_CHECK_EQUAL(redirected.output(), "info string no engine\n");
        BOOST_CHECK_EQUAL(redirected.errors(), "no engine\n");

        BOOST_CHECK_EQUAL(play({"bridge"}, {}), EXIT_FAILURE);
        BOOST_CHECK_EQUAL(redirected.errors(), "no engine\nusage: bridge ENGINE\n");
}

BOOST_AUTO_TEST_CASE(AnEngineWithoutAClockIsStopped)
{
        auto const said = hear_of_thread([](protocols::engine_thread::listener const& listen, protocols::engine_thread::speaker const& speak) -> void {
                while (auto const line = listen()) {
                        if (*line == "hub") {
                                speak("wait");
                        } else if (*line == "init") {
                                speak("ready");
                        } else if (*line == "stop") {
                                speak("done move=32-28");
                        } else if (*line == "quit") {
                                return;
                        }
                }
        });
        BOOST_CHECK(said.ends_with("uciok|bestmove 32-28|"));
}

BOOST_AUTO_TEST_CASE(AnEngineInAThreadThatFails)
{
        auto const said = hear_of_thread([](protocols::engine_thread::listener const& listen, protocols::engine_thread::speaker const&) -> void {
                if (listen()) {
                        throw std::runtime_error("it cannot play");
                }
        });
        BOOST_CHECK_EQUAL(said, "info string it cannot play|");
}

BOOST_AUTO_TEST_CASE(AnEngineForCheckerBoard)
{
        auto bridge = child_process(CB_BRIDGE, {CB_ENGINE, "checkers"}, fs::current_path());
        bridge.send("uci");
        BOOST_CHECK(until(bridge, "uciok").contains("option name UCI_Variant type combo default checkers "));
        send(bridge, {"ucinewgame", "position startpos", "go wtime 1000 btime 1000"});
        BOOST_CHECK(until(bridge, "bestmove 11-15").ends_with("bestmove 11-15|"));
        bridge.send("quit");
        BOOST_CHECK_EQUAL(until(bridge, ""), "");
}

// Two bridges, each of which has the other for its engine. One asks for the game, and the other waits for that.
BOOST_AUTO_TEST_CASE(BothSidesOfAConnection)
{
        constexpr auto place     = "localhost:27599";
        constexpr auto max_tries = 100;
        auto black               = child_process(DXP_BRIDGE, {place, "initiator"}, fs::current_path());
        black.send("uci");
        // The bridge of white connects to that of black, and ends if that one is not ready yet.
        auto connected = std::unique_ptr<child_process>();
        auto said      = std::string();
        for (auto i = 0; i < max_tries and not said.ends_with("uciok|"); ++i) {
                connected = std::make_unique<child_process>(DXP_BRIDGE, std::vector<fs::path>{place, "follower"}, fs::current_path());
                connected->send("uci");
                said = until(*connected, "uciok");
        }
        BOOST_REQUIRE(said.ends_with("uciok|"));
        auto& white = *connected;
        // The engine of white has the first move, which is that of the caller of black. That bridge says nothing until it is asked
        // for the game, and so white goes first.
        auto const start = [](child_process& side) -> void { send(side, {"setoption name UCI_Variant value international", "ucinewgame"}); };
        start(white);
        send(white, {"position startpos", "go wtime 60000 btime 60000"});
        BOOST_CHECK(until(black, "uciok").ends_with("uciok|"));
        start(black);
        send(black, {"position startpos moves 32-28", "go wtime 60000 btime 60000"});
        BOOST_CHECK(until(white, "bestmove 32-28").ends_with("bestmove 32-28|"));
        white.send("position startpos moves 32-28 19-23");
        white.send("go wtime 60000 btime 60000");
        BOOST_CHECK(until(black, "bestmove 19-23").ends_with("bestmove 19-23|"));
        for (auto const* const side : {&white, &black}) {
                side->send("quit");
        }
        for (auto* const side : {&white, &black}) {
                static_cast<void>(until(*side, ""));
        }
}

BOOST_AUTO_TEST_CASE(ABridgeSaysWhatIsWrong)
{
        auto const say_of = [](char const* program, std::vector<fs::path> const& arguments) -> std::string {
                auto bridge = child_process(program, arguments, fs::current_path());
                return until(bridge, "");
        };
        BOOST_CHECK_EQUAL(say_of(HUB_BRIDGE, {}), ""); // but for how to use it, which is not for the caller
        BOOST_CHECK(say_of(CB_BRIDGE, {"none.dll"}).starts_with("info string there is no engine "));
        BOOST_CHECK(say_of(DXP_BRIDGE, {"localhost:"}).starts_with("info string with protocol dxp the command is where the program waits"));
        BOOST_CHECK(say_of(DXP_BRIDGE, {"localhost", "wait"}).starts_with("info string with protocol dxp the argument is follower or initiator"));
        BOOST_CHECK(say_of(DXP_BRIDGE, {"DAM.EXE"}).starts_with("info string this engine needs dam-v2.2_to_uci_bridge.exe"));
}

BOOST_AUTO_TEST_SUITE_END()
