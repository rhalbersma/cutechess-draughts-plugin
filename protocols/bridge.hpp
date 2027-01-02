//          Copyright Rein Halbersma 2027.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef PROTOCOLS_BRIDGE_HPP
#define PROTOCOLS_BRIDGE_HPP

#include "mailbox.hpp"          // mailbox
#include <dref/game.hpp>        // entry, find_variant, game
#include <ludi/dctl/ui/hub.hpp> // line, quoted, read_number, read_seconds
#include <algorithm>            // contains, find, max
#include <chrono>               // milliseconds, seconds, steady_clock
#include <cmath>                // lround
#include <cstdlib>              // strtod
#include <deque>                // deque
#include <exception>            // exception
#include <format>               // format
#include <functional>           // function
#include <iterator>             // istream_iterator
#include <map>                  // map
#include <memory>               // unique_ptr
#include <optional>             // nullopt, optional
#include <sstream>              // istringstream
#include <string>               // string
#include <string_view>          // string_view
#include <utility>              // exchange, move
#include <variant>              // variant, visit
#include <vector>               // vector

namespace protocols {

namespace hub = ludi::dctl::hub;

using clock      = std::chrono::steady_clock;
using words_type = std::vector<std::string>;

struct from_caller
{
        std::string text;
};

struct from_engine
{
        std::string text;
};

// The engine has ended, and so has what it writes.
struct gone
{};

using news = std::variant<from_caller, from_engine, gone>;

// Does something, and returns why it failed, if it did.
[[nodiscard]] inline auto failure_of(std::function<void()> const& task)
        -> std::optional<std::string>
{
        auto reason = std::optional<std::string>();
        try {
                task();
        } catch (std::exception const& e) {
                reason = e.what();
        }
        return reason;
}

// Makes a move, if it is legal. Returns the same move as the referee writes it for an engine, or nothing.
[[nodiscard]] inline auto make(dref::game& game, std::string_view move)
        -> std::string
{
        auto const index = game.find(move);
        if (not index) {
                return "";
        }
        auto text = game.hub(*index);
        game.make(*index);
        return text;
}

class bridge
{
        using speaker = std::function<void(std::string_view)>;

        speaker m_tell; // the engine
        speaker m_say;  // to the caller
        bool m_needs_limit;

        std::map<std::string, std::string> m_parameters; // as the engine has them
        dref::entry const* m_variant = nullptr;          // of the referee
        bool m_has_variants          = false;
        bool m_is_changed            = true;  // since the last init
        bool m_has_started           = false; // with an init
        bool m_is_waiting            = false; // for the engine to be ready
        bool m_is_thinking           = false;
        bool m_has_quit              = false;
        bool m_has_reason            = false; // an error that the engine told
        std::unique_ptr<dref::game> m_game;
        std::optional<clock::time_point> m_limit; // when the engine has to stop
        std::deque<std::string> m_postponed;      // until the engine is ready

        static constexpr auto ponder = std::string_view("Ponder");

        void tell(std::string_view text)
        {
                m_tell(text);
        }

        void say(std::string_view text) const
        {
                m_say(text);
        }

        // ------------------------------------------------------------- what the engine says

        void offer_variants(hub::line const& l)
        {
                auto in    = std::istringstream(std::string(l.find("values").value_or("")));
                auto names = std::string();
                m_variant  = nullptr;
                for (auto const& value : words_type(std::istream_iterator<std::string>(in), {})) {
                        if (auto const* const v = dref::find_variant(value); v != nullptr) {
                                m_variant = m_variant == nullptr or value == l.find("value") ? v : m_variant;
                                names += std::format(" var {}", v->name);
                        }
                }
                if (m_variant != nullptr) {
                        m_has_variants = true;
                        say(std::format("option name UCI_Variant type combo default {}{}", m_variant->name, names));
                }
        }

        void offer(hub::line const& l)
        {
                auto const name  = std::string(l.find("name").value_or(""));
                auto const value = std::string(l.find("value").value_or(""));
                auto const type  = l.find("type").value_or("string");
                if (name == "variant") {
                        offer_variants(l);
                        return;
                }
                m_parameters[name] = value;
                if (name == "ponder") {
                        return; // in introduce
                }
                if (type == "int") {
                        say(std::format("option name {} type spin default {} min {} max {}", name, value, l.find("min").value_or("-2147483648"), l.find("max").value_or("2147483647")));
                } else if (type == "bool") {
                        say(std::format("option name {} type check default {}", name, value));
                } else if (type == "enum") {
                        auto in      = std::istringstream(std::string(l.find("values").value_or("")));
                        auto choices = std::string();
                        for (auto const& choice : words_type(std::istream_iterator<std::string>(in), {})) {
                                choices += " var " + choice;
                        }
                        say(std::format("option name {} type combo default {}{}", name, value, choices));
                } else {
                        say(std::format("option name {} type string default {}", name, value));
                }
        }

        void introduce()
        {
                if (not m_has_variants) {
                        m_variant = dref::find_variant("international");
                        say("option name UCI_Variant type combo default international var international");
                }
                // An engine that ponders by itself does so in the time of the other.
                if (auto const it = m_parameters.find("ponder"); it != m_parameters.end() and it->second != "false") {
                        it->second   = "false";
                        m_is_changed = true;
                        tell("set-param name=ponder value=false");
                }
                say(std::format("option name {} type check default false", ponder));
                say("uciok");
        }

        void report(hub::line const& l) const
        {
                if (not m_is_thinking or m_game == nullptr) {
                        return;
                }
                auto text = std::string("info");
                if (auto const depth = l.find("depth"); depth and hub::read_number<int>(*depth)) {
                        text += std::format(" depth {}", *depth);
                }
                if (auto const score = l.find("score"); score) {
                        constexpr auto man = 100;
                        text += std::format(" score cp {}", std::lround(std::strtod(std::string(*score).c_str(), nullptr) * man));
                }
                if (auto const time = hub::read_seconds(l.find("time").value_or("")); time) {
                        text += std::format(" time {}", time->count());
                }
                if (auto const nodes = l.find("nodes"); nodes and hub::read_number<unsigned long long>(*nodes)) {
                        text += std::format(" nodes {}", *nodes);
                }
                auto pv         = std::istringstream(std::string(l.find("pv").value_or("")));
                auto line       = std::string();
                auto const game = m_game->clone();
                for (auto const& word : words_type(std::istream_iterator<std::string>(pv), {})) {
                        auto const move = make(*game, word);
                        if (move.empty()) {
                                break;
                        }
                        line += ' ' + move;
                }
                if (not line.empty()) {
                        say(text + " pv" + line);
                }
        }

        void finish(hub::line const& l)
        {
                if (not std::exchange(m_is_thinking, false)) {
                        return;
                }
                m_limit.reset();
                auto const found  = std::string(l.find("move").value_or(""));
                auto const answer = std::string(l.find("ponder").value_or(""));
                auto const move   = m_game == nullptr ? std::string() : make(*m_game, found);
                auto const reply  = m_game == nullptr ? std::string() : make(*m_game, answer);
                if (auto const claim = l.find("claim"); claim) {
                        say(std::format("bestmove {}", *claim)); // the engine ends the game: resign, draw or win
                } else if (found.empty()) {
                        say("bestmove 0000");
                } else if (move.empty()) {
                        say(std::format("bestmove {}", found)); // for the caller to see
                } else if (not reply.empty()) {
                        say(std::format("bestmove {} ponder {}", move, reply));
                } else {
                        say(std::format("bestmove {}", move));
                }
        }

        void hear(from_engine const& x)
        {
                auto const l = hub::line(x.text);
                if (l.command == "id") {
                        auto const version = l.find("version").value_or("");
                        say(std::format("id name {}{}{}", l.find("name").value_or("?"), version.empty() ? "" : " ", version));
                        if (auto const author = l.find("author"); author) {
                                say(std::format("id author {}", *author));
                        }
                } else if (l.command == "param") {
                        offer(l);
                } else if (l.command == "wait") {
                        introduce();
                } else if (l.command == "ready") {
                        m_is_waiting = false;
                } else if (l.command == "pong") {
                        say("readyok");
                } else if (l.command == "info") {
                        report(l);
                } else if (l.command == "done") {
                        finish(l);
                } else if (l.command == "error") {
                        say(std::format("info string {}", l.find("message").value_or("")));
                        m_has_reason = true;
                }
        }

        void hear(gone)
        {
                // Cute Chess shows the last thing that it heard, and a reason is better.
                if (not m_has_quit and not m_has_reason) {
                        say("info string the engine has ended");
                }
                m_has_quit = true;
        }

        // ------------------------------------------------------------- what the caller says

        void set_option(std::string const& text)
        {
                constexpr auto name_word  = std::string_view(" name ");
                constexpr auto value_word = std::string_view(" value");

                auto const start = text.find(name_word);
                if (start == std::string::npos) {
                        return;
                }
                auto const rest = text.substr(start + name_word.size());
                auto const end  = rest.find(value_word);
                // There may be no value, or nothing behind the word, and not even a space.
                auto value = std::string();
                if (auto const begin = end + value_word.size() + 1; end != std::string::npos and begin < rest.size()) {
                        value = rest.substr(begin);
                }
                auto name = rest.substr(0, end);
                if (name == "UCI_Variant") {
                        if (auto const* const v = dref::find_variant(value); v != nullptr and v != m_variant) {
                                m_variant    = v;
                                m_is_changed = true;
                        }
                        return;
                }
                if (name == ponder) {
                        name = "ponder";
                }
                // The value of a button or an unknown option is not for the engine.
                auto const it = m_parameters.find(name);
                if (it != m_parameters.end() and it->second != value) {
                        it->second   = value;
                        m_is_changed = true;
                        tell(std::format("set-param name={} value={}", name, hub::quoted(value)));
                }
        }

        // An engine may take long for an init, when it reads endgame databases.
        void initialize()
        {
                if (not m_is_changed) {
                        return;
                }
                if (m_has_variants) {
                        tell(std::format("set-param name=variant value={}", m_variant->hub_name));
                }
                tell("init");
                m_is_changed  = false;
                m_has_started = true;
                m_is_waiting  = true;
        }

        void set_position(words_type const& words)
        {
                m_game    = m_variant->create();
                auto word = words.begin() + 1;
                if (word != words.end() and *word == "fen") {
                        ++word;
                        if (word != words.end() and not m_game->set_fen(*word)) {
                                say("info string there is no such position: " + *word);
                                m_game.reset();
                                return;
                        }
                }
                if (word != words.end()) {
                        ++word;
                }
                if (word == words.end()) {
                        return;
                }
                for (++word; word != words.end(); ++word) {
                        if (make(*m_game, *word).empty()) {
                                say("info string this move is not legal: " + *word);
                                m_game.reset();
                                return;
                        }
                }
        }

        // The level of Hub, from the arguments of go.
        [[nodiscard]] auto level(dref::game const& game, words_type const& words)
                -> std::string
        {
                auto const number = [&](std::string_view name) -> std::optional<long long> {
                        auto const it = std::ranges::find(words, name);
                        return it != words.end() and it + 1 != words.end() ? hub::read_number<long long>(*(it + 1)) : std::nullopt;
                };
                auto const seconds = [](long long milliseconds) -> std::string {
                        constexpr auto thousand = 1000LL;
                        auto const ms           = std::max(milliseconds, 0LL);
                        return std::format("{}.{:03}", ms / thousand, ms % thousand);
                };
                auto const is_white  = game.squares().starts_with('W');
                auto const time      = number(is_white ? "wtime" : "btime");
                auto const increment = number(is_white ? "winc" : "binc").value_or(0);
                auto const moves     = number("movestogo").value_or(0);

                auto result = std::string("level");
                if (auto const depth = number("depth"); depth) {
                        result += std::format(" depth={}", *depth);
                }
                if (auto const nodes = number("nodes"); nodes) {
                        result += std::format(" nodes={}", *nodes);
                }
                if (auto const move_time = number("movetime"); move_time) {
                        result += " move-time=" + seconds(*move_time);
                } else if (time) {
                        if (moves > 0) {
                                result += std::format(" moves={}", moves);
                        }
                        // The engine adds the increment for this move itself.
                        result += " time=" + seconds(*time - increment);
                        if (increment > 0) {
                                result += " inc=" + seconds(increment);
                        }
                        // One move takes at most three quarters of what is left. An engine that gets very little time is not stopped,
                        // as it may not have found any move yet.
                        constexpr auto shortest_limit = 20;
                        if (auto const limit = *time - (*time / 4); m_needs_limit and limit >= shortest_limit) {
                                m_limit = clock::now() + std::chrono::milliseconds(limit);
                        }
                }
                if (result == "level") {
                        result += " infinite";
                }
                return result;
        }

        void go(words_type const& words)
        {
                if (m_game == nullptr) {
                        say("bestmove 0000");
                        return;
                }
                auto const& game = *m_game;
                tell("pos " + game.hub_position());
                tell(level(game, words));
                tell(std::ranges::contains(words, "ponder") ? "go ponder" : "go think");
                m_is_thinking = true;
        }

        void obey(std::string const& text)
        {
                auto in          = std::istringstream(text);
                auto const words = words_type(std::istream_iterator<std::string>(in), {});
                auto const first = words.empty() ? std::string() : words.front();
                if (first == "uci") {
                        tell("hub");
                } else if (first == "setoption") {
                        set_option(text);
                } else if (first == "isready") {
                        // Before the first game the variant is not known yet, so the engine cannot start.
                        if (m_has_started) {
                                tell("ping");
                        } else {
                                say("readyok");
                        }
                } else if (first == "ucinewgame") {
                        initialize();
                        if (m_is_waiting) {
                                m_postponed.push_front(text);
                        } else {
                                tell("new-game");
                        }
                } else if (first == "position") {
                        set_position(words);
                } else if (first == "go") {
                        initialize();
                        if (m_is_waiting) {
                                m_postponed.push_front(text);
                        } else {
                                go(words);
                        }
                } else if (first == "ponderhit") {
                        tell("ponder-hit");
                } else if (first == "stop" and m_is_thinking) {
                        tell("stop");
                }
        }

        void hear(from_caller const& x)
        {
                if (x.text.starts_with("quit")) {
                        m_has_quit = true;
                } else {
                        m_postponed.push_back(x.text);
                }
        }

        // What came while the engine was not ready.
        void catch_up()
        {
                while (not m_is_waiting and not m_postponed.empty()) {
                        auto const next = std::move(m_postponed.front());
                        m_postponed.pop_front();
                        obey(next);
                }
        }

public:
        bridge(speaker tell, speaker say, bool needs_limit)
                : m_tell(std::move(tell))
                , m_say(std::move(say))
                , m_needs_limit(needs_limit)
        {}

        void receive(news const& item)
        {
                std::visit([&](auto const& x) -> void { hear(x); }, item);
                catch_up();
        }

        // When to stop the engine, unless it has answered by then.
        [[nodiscard]] auto limit() const
                -> std::optional<clock::time_point>
        {
                return m_limit;
        }

        void stop()
        {
                m_limit.reset();
                tell("stop");
        }

        [[nodiscard]] auto has_quit() const
                -> bool
        {
                return m_has_quit;
        }
};

// Translates between an engine and the caller, until one of them ends. Someone else puts what they say in the mailbox.
template<class Engine>
void serve(Engine& engine, mailbox<news>& inbox, std::function<void(std::string_view)> say)
{
        auto translator = bridge([&](std::string_view text) -> void { engine.send(text); }, std::move(say), Engine::needs_limit);
        while (not translator.has_quit()) {
                auto const limit = translator.limit();
                if (auto const item = limit ? inbox.receive_until(*limit) : inbox.receive(); item) {
                        translator.receive(*item);
                } else {
                        translator.stop();
                }
        }
        constexpr auto patience = std::chrono::seconds(2);
        engine.end(patience);
}

} // namespace protocols

#endif // PROTOCOLS_BRIDGE_HPP
