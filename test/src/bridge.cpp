//          Copyright Rein Halbersma 2027.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <boost/test/unit_test.hpp> // BOOST_AUTO_TEST_CASE, BOOST_AUTO_TEST_SUITE, BOOST_AUTO_TEST_SUITE_END, BOOST_CHECK, BOOST_CHECK_EQUAL, BOOST_CHECK_THROW
#include <bridge.hpp>               // bridge, clock, failure_of, from_caller, from_engine, gone
#include <chrono>                   // seconds
#include <exception>                // exception_ptr, make_exception_ptr, rethrow_exception
#include <stdexcept>                // runtime_error
#include <string>                   // string
#include <string_view>              // string_view
#include <utility>                  // exchange, pair

namespace {

// A bridge with nothing at its two ends, which keeps what it says to each.
class conversation
{
        std::string m_to_engine;
        std::string m_to_caller;
        protocols::bridge m_bridge;

public:
        explicit conversation(bool needs_limit = false)
                : m_bridge([this](std::string_view text) -> void { (m_to_engine += text) += '\n'; }, [this](std::string_view text) -> void { (m_to_caller += text) += '\n'; }, needs_limit)
        {}

        [[nodiscard]] auto bridge()
                -> protocols::bridge&
        {
                return m_bridge;
        }

        void caller(std::string const& text)
        {
                m_bridge.receive(protocols::from_caller(text));
        }

        void engine(std::string const& text)
        {
                m_bridge.receive(protocols::from_engine(text));
        }

        // What the engine, or the caller, got since the last time.
        [[nodiscard]] auto to_engine()
                -> std::string
        {
                return std::exchange(m_to_engine, {});
        }

        [[nodiscard]] auto to_caller()
                -> std::string
        {
                return std::exchange(m_to_caller, {});
        }

        // Up to where it can play the variant.
        void start(std::string const& variant = "international")
        {
                caller("uci");
                engine("param name=variant value=normal type=enum values=\"normal killer bt frisian losing other\"");
                engine("param name=threads value=1 type=int min=1 max=16");
                engine("wait");
                caller("setoption name UCI_Variant value " + variant);
                caller("ucinewgame");
                engine("ready");
                static_cast<void>(to_engine());
                static_cast<void>(to_caller());
        }
};

} // namespace

BOOST_AUTO_TEST_SUITE(Bridge)

BOOST_AUTO_TEST_CASE(WhyATaskFails)
{
        auto const failure_of = [](std::exception_ptr const& e) -> std::string {
                return protocols::failure_of([&] -> void {
                               if (e) {
                                       std::rethrow_exception(e);
                               }
                       })
                        .value_or("none");
        };
        BOOST_CHECK_EQUAL(failure_of(nullptr), "none");
        BOOST_CHECK_EQUAL(failure_of(std::make_exception_ptr(std::runtime_error("no engine"))), "no engine");
        BOOST_CHECK_THROW(static_cast<void>(failure_of(std::make_exception_ptr(0))), int);
}

BOOST_AUTO_TEST_CASE(OptionsHaveTheirTypes)
{
        auto c = conversation();
        c.caller("uci");
        BOOST_CHECK_EQUAL(c.to_engine(), "hub\n");
        c.engine("id name=Scan version=3.1 author=\"Fabien Letouzey\" country=France");
        c.engine("id name=Nameless");
        c.engine("param name=variant value=losing type=enum values=\"normal losing unheard-of\"");
        c.engine("param name=book value=true type=bool");
        c.engine("param name=threads value=1 type=int min=1 max=16");
        c.engine("param name=any value=5 type=int");
        c.engine("param name=style value=calm type=enum values=\"calm wild\"");
        c.engine("param name=path value=\"my data\" type=string");
        c.engine("param name=ponder value=true type=bool");
        c.engine("wait");
        BOOST_CHECK_EQUAL(c.to_caller(), "id name Scan 3.1\n"
                                         "id author Fabien Letouzey\n"
                                         "id name Nameless\n"
                                         "option name UCI_Variant type combo default international-giveaway var international var international-giveaway\n"
                                         "option name book type check default true\n"
                                         "option name threads type spin default 1 min 1 max 16\n"
                                         "option name any type spin default 5 min -2147483648 max 2147483647\n"
                                         "option name style type combo default calm var calm var wild\n"
                                         "option name path type string default my data\n"
                                         "option name Ponder type check default false\n"
                                         "uciok\n");
        BOOST_CHECK_EQUAL(c.to_engine(), "set-param name=ponder value=false\n");
}

BOOST_AUTO_TEST_CASE(AnEngineWithoutVariantsPlaysInternational)
{
        auto c = conversation();
        c.engine("wait");
        BOOST_CHECK_EQUAL(c.to_caller(), "option name UCI_Variant type combo default international var international\noption name Ponder type check default false\nuciok\n");
        c.caller("ucinewgame");
        BOOST_CHECK_EQUAL(c.to_engine(), "init\n");
}

BOOST_AUTO_TEST_CASE(VariantsThatNobodyKnowsAreNotOffered)
{
        auto c = conversation();
        c.engine("param name=variant value=x type=enum values=\"x y\"");
        BOOST_CHECK_EQUAL(c.to_caller(), "");
        c.engine("wait");
        BOOST_CHECK(c.to_caller().starts_with("option name UCI_Variant type combo default international var international\n"));
}

BOOST_AUTO_TEST_CASE(TheEngineStartsOnceAndAgainAfterAChange)
{
        auto c = conversation();
        c.start("frisian");
        c.caller("isready");
        BOOST_CHECK_EQUAL(c.to_engine(), "ping\n");
        c.engine("pong");
        BOOST_CHECK_EQUAL(c.to_caller(), "readyok\n");
        c.caller("ucinewgame");
        BOOST_CHECK_EQUAL(c.to_engine(), "new-game\n");
        c.caller("setoption name threads value 1");
        c.caller("setoption name UCI_Variant value frisian");
        c.caller("setoption name unknown value 1");
        c.caller("setoption threads");
        BOOST_CHECK_EQUAL(c.to_engine(), "");
        c.caller("setoption name threads value 4");
        c.caller("setoption name Ponder value true"); // which the engine does not have
        c.caller("setoption name UCI_Variant value killer");
        c.caller("ucinewgame");
        BOOST_CHECK_EQUAL(c.to_engine(), "set-param name=threads value=4\nset-param name=variant value=killer\ninit\n");
        c.engine("ready");
        BOOST_CHECK_EQUAL(c.to_engine(), "new-game\n");
}

BOOST_AUTO_TEST_CASE(ThereIsNoWaitingForAnEngineThatHasNotStarted)
{
        auto c = conversation();
        c.caller("isready");
        BOOST_CHECK_EQUAL(c.to_caller(), "readyok\n");
        BOOST_CHECK_EQUAL(c.to_engine(), "");
}

BOOST_AUTO_TEST_CASE(CommandsWaitUntilTheEngineIsReady)
{
        auto c = conversation();
        c.engine("param name=variant value=normal type=enum values=normal");
        c.engine("wait");
        c.caller("position startpos");
        c.caller("go depth 3");
        BOOST_CHECK_EQUAL(c.to_engine(), "set-param name=variant value=normal\ninit\n");
        c.caller("isready");
        BOOST_CHECK_EQUAL(c.to_engine(), "");
        c.engine("ready");
        BOOST_CHECK_EQUAL(c.to_engine(), "pos pos=Wbbbbbbbbbbbbbbbbbbbbeeeeeeeeeewwwwwwwwwwwwwwwwwwww\nlevel depth=3\ngo think\nping\n");
}

BOOST_AUTO_TEST_CASE(AMoveIsWrittenAsTheRefereeDoes)
{
        auto c = conversation();
        c.start();
        c.caller("position startpos moves 32-28 19-23 28x19");
        c.caller("go movetime 1500");
        BOOST_CHECK(c.to_engine().ends_with("level move-time=1.500\ngo think\n"));
        c.engine("info depth=12 score=-0.37 time=0.25 nodes=1000 pv=\"14x23x19 31-27 1-50\"");
        BOOST_CHECK_EQUAL(c.to_caller(), "info depth 12 score cp -37 time 250 nodes 1000 pv 14x23x19 31-27\n");
        c.engine("info mean-depth=3 pv=14x23");
        c.engine("info depth=x nodes=y pv=14x23x19");
        BOOST_CHECK_EQUAL(c.to_caller(), "info pv 14x23x19\ninfo pv 14x23x19\n");
        c.engine("info depth=3");
        BOOST_CHECK_EQUAL(c.to_caller(), "");
        c.engine("done move=14x23x19 ponder=31-27");
        BOOST_CHECK_EQUAL(c.to_caller(), "bestmove 14x23x19 ponder 31-27\n");
        c.engine("info depth=12 pv=31-27");
        c.engine("done move=31-27");
        BOOST_CHECK_EQUAL(c.to_caller(), "");
}

BOOST_AUTO_TEST_CASE(AWrongMoveIsPassedOn)
{
        auto c = conversation();
        c.start();
        for (auto const& [said, passed] : {std::pair("done move=1-50", "bestmove 1-50\n"), std::pair("done", "bestmove 0000\n"), std::pair("done claim=draw", "bestmove draw\n")}) {
                c.caller("position startpos");
                c.caller("go infinite");
                BOOST_CHECK(c.to_engine().ends_with("level infinite\ngo think\n"));
                c.engine(said);
                BOOST_CHECK_EQUAL(c.to_caller(), passed);
        }
}

BOOST_AUTO_TEST_CASE(TheClockOfTheSideToMove)
{
        auto c = conversation();
        c.start();
        c.caller("position startpos");
        c.caller("go wtime 60000 btime 50000 winc 600 binc 500");
        BOOST_CHECK(c.to_engine().ends_with("level time=59.400 inc=0.600\ngo think\n"));
        c.engine("done move=32-28");
        c.caller("position fen B:W32:B19");
        c.caller("go ponder nodes 9 wtime 60000 btime 50000 movestogo 7");
        BOOST_CHECK(c.to_engine().ends_with("level nodes=9 moves=7 time=50.000\ngo ponder\n"));
        c.caller("ponderhit");
        c.caller("stop");
        BOOST_CHECK_EQUAL(c.to_engine(), "ponder-hit\nstop\n");
        BOOST_CHECK(not c.bridge().limit());
        c.engine("done move=19-23");
        c.caller("stop");
        BOOST_CHECK_EQUAL(c.to_engine(), "");
}

BOOST_AUTO_TEST_CASE(AnEngineWithoutAClockHasALimit)
{
        auto c = conversation(true);
        c.start();
        c.caller("position startpos");
        c.caller("go wtime 10 btime 10");
        BOOST_CHECK(not c.bridge().limit());
        c.engine("done move=32-28");
        auto const now = protocols::clock::now();
        c.caller("go wtime 100000 btime 100000");
        auto const limit = c.bridge().limit().value_or(now);
        BOOST_CHECK(limit >= now + std::chrono::seconds(75));
        BOOST_CHECK(limit < now + std::chrono::seconds(100));
        static_cast<void>(c.to_engine());
        c.bridge().stop();
        BOOST_CHECK_EQUAL(c.to_engine(), "stop\n");
        BOOST_CHECK(not c.bridge().limit());
}

BOOST_AUTO_TEST_CASE(APositionThatCannotBe)
{
        auto c = conversation();
        c.start();
        c.caller("go depth 1");
        BOOST_CHECK_EQUAL(c.to_caller(), "bestmove 0000\n");
        c.caller("position fen nonsense");
        c.caller("go depth 1");
        BOOST_CHECK_EQUAL(c.to_caller(), "info string there is no such position: nonsense\nbestmove 0000\n");
        c.caller("position startpos moves 32-28 1-50");
        BOOST_CHECK_EQUAL(c.to_caller(), "info string this move is not legal: 1-50\n");
        BOOST_CHECK_EQUAL(c.to_engine(), "");
}

BOOST_AUTO_TEST_CASE(ThePositionIsReplacedWhileTheEngineThinks)
{
        auto c = conversation();
        c.start();
        c.caller("position startpos");
        c.caller("go depth 1");
        c.caller("position fen");
        c.caller("position");
        c.caller("position fen nonsense");
        c.engine("info pv=32-28");
        c.engine("done move=32-28");
        BOOST_CHECK_EQUAL(c.to_caller(), "info string there is no such position: nonsense\nbestmove 32-28\n");
}

BOOST_AUTO_TEST_CASE(OptionsWithoutAValue)
{
        auto c = conversation();
        c.engine("param name=ponder value=false type=bool");
        c.engine("param name=path value=x type=string");
        c.engine("wait");
        BOOST_CHECK_EQUAL(c.to_engine(), "");
        c.caller("setoption name path value ");
        c.caller("setoption name UCI_Variant value chess");
        BOOST_CHECK_EQUAL(c.to_engine(), "set-param name=path value=\"\"\n");
        c.caller("setoption name path value");
        c.caller("setoption name path");
        BOOST_CHECK_EQUAL(c.to_engine(), "");
        c.caller("position startpos");
        c.caller("go wtime");
        c.engine("ready");
        BOOST_CHECK(c.to_engine().ends_with("level infinite\ngo think\n"));
}

BOOST_AUTO_TEST_CASE(TheEndIsSaidOnceWithItsReason)
{
        auto silent = conversation();
        silent.bridge().receive(protocols::gone());
        silent.bridge().receive(protocols::gone());
        BOOST_CHECK_EQUAL(silent.to_caller(), "info string the engine has ended\n");

        auto c = conversation();
        c.engine("error message=\"no such book\"");
        c.engine("gibberish");
        c.caller("");
        c.caller("gibberish");
        c.bridge().receive(protocols::gone());
        c.bridge().receive(protocols::gone());
        BOOST_CHECK_EQUAL(c.to_caller(), "info string no such book\n");
        BOOST_CHECK(c.bridge().has_quit());

        auto d = conversation();
        BOOST_CHECK(not d.bridge().has_quit());
        d.caller("quit");
        BOOST_CHECK(d.bridge().has_quit());
}

BOOST_AUTO_TEST_SUITE_END()
