//          Copyright Rein Halbersma 2027.
// Distributed under the GNU General Public License, version 3 or later.

// Has a draughts engine play for a program that speaks UCI.
//
// usage: hub_to_uci_bridge hub ENGINE [ARGUMENT]...
//        hub_to_uci_bridge cb LIBRARY
//        hub_to_uci_bridge dxp HOST[:PORT] | COM1 | /dev/DEVICE | DAM.EXE
//
// The engine speaks Hub, or one of the two other protocols of draughts engines, for which there is a bridge to Hub in the folder
// of this program.

#include "child_process.hpp"     // child_process
#include "draughts_game.hpp"     // draughts_game
#include "mailbox.hpp"           // mailbox
#include "time_manager.hpp"      // clock_state, time_manager
#include <ludi/dctl/ui/hub.hpp>  // line, quoted, read_number, read_seconds
#include <ludi/dref.h>           // dref_*
#include <algorithm>             // any_of, equal, max, replace
#include <array>                 // array
#include <cctype>                // isdigit, tolower
#include <chrono>                // milliseconds, steady_clock
#include <cmath>                 // lround
#include <cstdlib>               // EXIT_FAILURE, EXIT_SUCCESS, _Exit, strtod
#include <deque>                 // deque
#include <exception>             // exception
#include <filesystem>            // absolute, current_path, exists, path
#include <format>                // format
#include <fstream>               // ifstream
#include <iostream>              // cerr, cin, cout, flush
#include <iterator>              // istream_iterator
#include <map>                   // map
#include <optional>              // optional
#include <span>                  // span
#include <sstream>               // istringstream
#include <stdexcept>             // runtime_error
#include <string>                // getline, string, to_string
#include <string_view>           // string_view
#include <thread>                // jthread
#include <utility>               // exchange, move
#include <variant>               // variant, visit
#include <vector>                // vector

namespace {

namespace fs  = std::filesystem;
namespace hub = ludi::dctl::hub;

using clock      = std::chrono::steady_clock;
using words_type = std::vector<std::string>;

void say(std::string_view text)
{
        std::cout << text << '\n' << std::flush;
}

[[nodiscard]] auto same_text(std::string_view a, std::string_view b)
        -> bool
{
        auto const lower = [](unsigned char c) -> int { return std::tolower(c); };
        return std::ranges::equal(a, b, {}, lower, lower);
}

// What to start, and how to treat it.
struct program
{
        fs::path command;
        std::vector<fs::path> arguments;
        fs::path directory   = fs::current_path();
        bool divides_time    = false; // for an engine that does not know how to do that itself
};

// A bridge to Hub in the folder of this program.
[[nodiscard]] auto find_bridge(fs::path const& folder, std::string const& name)
        -> fs::path
{
#ifdef _WIN32
        auto const bridge = folder / (name + ".exe");
#else
        // There are Linux versions of some, and Wine runs the others.
        auto const bridge = fs::exists(folder / name) ? folder / name : folder / (name + ".exe");
#endif
        if (not fs::exists(bridge)) {
                throw std::runtime_error(std::format("this engine needs {}, which is not in {}", bridge.filename().string(), folder.string()));
        }
        return bridge;
}

// On Linux a Windows program goes through Wine.
[[nodiscard]] auto with_wine(program p)
        -> program
{
#ifndef _WIN32
        if (same_text(p.command.extension().string(), ".exe")) {
                p.arguments.insert(p.arguments.begin(), p.command);
                // Wine has the files of Linux on drive Z.
                for (auto& a : p.arguments) {
                        a = a.is_absolute() and not a.string().starts_with("/dev/") ? fs::path("Z:" + a.string()) : a;
                }
                p.command = "wine";
        }
#endif
        return p;
}

// Whether a DLL is for 32 bits, going by the header that all of them have.
[[nodiscard]] auto is_for_32_bits(fs::path const& library)
        -> bool
{
        constexpr auto place_of_offset = 0x3c;
        constexpr auto size_of_mark    = 4;
        constexpr auto i386            = 0x14c;

        auto file       = std::ifstream(library, std::ios::binary);
        auto const byte = [&] -> int { return file.get(); };
        file.seekg(place_of_offset);
        auto offset = 0;
        for (auto shift = 0; shift < 32; shift += 8) { // NOLINT(readability-magic-numbers): the bits of four bytes
                offset |= byte() << shift;
        }
        file.seekg(offset + size_of_mark);
        auto const low = byte();
        return file.good() and (low | (byte() << 8)) == i386; // NOLINT(readability-magic-numbers): the bits of a byte
}

// An engine for CheckerBoard looks for its files in the folder of CheckerBoard, of which its own may be the folder engines.
[[nodiscard]] auto checkerboard_engine(fs::path const& folder, fs::path const& command)
        -> program
{
        auto const library = fs::absolute(command);
        if (not fs::exists(library)) {
                throw std::runtime_error("there is no engine " + library.string());
        }
        auto p         = program();
        p.command      = find_bridge(folder, is_for_32_bits(library) ? "cb-32_to_hub_bridge" : "cb_to_hub_bridge");
        p.arguments    = {library};
        p.divides_time = true;
        // Without a folder of its own the caller has this program start in that for temporary files.
        if (fs::equivalent(fs::current_path(), fs::temp_directory_path())) {
                auto const own = library.parent_path();
                p.directory    = same_text(own.filename().string(), "engines") ? own.parent_path() : own;
        }
        return with_wine(std::move(p));
}

[[nodiscard]] auto dxp_follower(fs::path const& folder, std::string command)
        -> program
{
        constexpr auto default_port = "27531";

        auto p            = program();
        auto const is_com = command.size() > 3 and same_text(command.substr(0, 3), "COM") and std::isdigit(static_cast<unsigned char>(command[3])) != 0;
        if (same_text(fs::path(command).filename().string(), "dam.exe")) {
                p.command   = find_bridge(folder, "dam-v2.2_to_hub_bridge");
                p.arguments = {fs::absolute(command)};
                return with_wine(std::move(p));
        }
        p.command = find_bridge(folder, "dxp_to_hub_bridge");
        if (is_com or command.starts_with("/dev/")) {
                if (command.ends_with(':')) {
                        command.pop_back();
                }
                p.arguments = {"serial=" + command};
        } else {
                auto const colon = command.find(':');
                auto const port  = colon == std::string::npos ? std::string(default_port) : command.substr(colon + 1);
                if (command.find_first_of("/\\") != std::string::npos or not hub::read_number<unsigned short>(port)) {
                        throw std::runtime_error("with protocol dxp the command is where the program waits, such as localhost:27531 or COM2, or Dam's DAM.EXE, and not " + command);
                }
                p.arguments = {command.substr(0, colon), port};
        }
        return with_wine(std::move(p));
}

[[nodiscard]] auto find_program(fs::path const& folder, std::string const& protocol, std::vector<fs::path> const& command)
        -> program
{
        auto p = program();
        if (protocol == "hub") {
                p.command = command.front();
                p         = with_wine(std::move(p));
        } else if (protocol == "cb") {
                p = checkerboard_engine(folder, command.front());
        } else if (protocol == "dxp") {
                p = dxp_follower(folder, command.front().string());
        } else {
                throw std::runtime_error("there is no protocol " + protocol);
        }
        p.arguments.insert(p.arguments.end(), command.begin() + 1, command.end());
        return p;
}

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

class bridge
{
        mailbox<news>* m_inbox;
        child_process* m_engine;
        std::optional<time_manager> m_time;

        std::map<std::string, std::string> m_parameters; // as the engine has them
        int m_variant         = -1;                       // of the referee
        bool m_has_variants   = false;
        bool m_is_changed     = true;  // since the last init
        bool m_has_started    = false; // with an init
        bool m_is_waiting     = false; // for the engine to be ready
        bool m_is_thinking    = false;
        bool m_has_quit       = false;
        std::optional<draughts_game> m_game;
        std::optional<clock::time_point> m_limit; // when the engine has to stop
        std::deque<std::string> m_postponed;      // until the engine is ready

        static constexpr auto ponder = std::string_view("Ponder");

        void tell(std::string_view text)
        {
                m_engine->send(text);
        }

        // ------------------------------------------------------------- what the engine says

        void offer_variants(hub::line const& l)
        {
                auto in    = std::istringstream(std::string(l.find("values").value_or("")));
                auto names = std::string();
                m_variant  = -1;
                for (auto const& value : words_type(std::istream_iterator<std::string>(in), {})) {
                        if (auto const v = dref_find_variant(value.c_str()); v >= 0) {
                                m_variant = m_variant < 0 or value == l.find("value") ? v : m_variant;
                                names += std::format(" var {}", dref_variant_name(v));
                        }
                }
                if (m_variant >= 0) {
                        m_has_variants = true;
                        say(std::format("option name UCI_Variant type combo default {}{}", dref_variant_name(m_variant), names));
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
                        m_variant = dref_find_variant("international");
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
                if (not m_is_thinking or not m_game) {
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
                auto pv   = std::istringstream(std::string(l.find("pv").value_or("")));
                auto line = std::string();
                auto game = *m_game;
                for (auto const& word : words_type(std::istream_iterator<std::string>(pv), {})) {
                        auto const move = game.make(word);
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
                auto const move   = m_game->make(found);
                if (move.empty()) {
                        // The caller is to see what the engine said, if it did.
                        say("bestmove " + (found.empty() ? "0000" : found));
                        return;
                }
                auto const reply = m_game->make(answer);
                say("bestmove " + move + (reply.empty() ? "" : " ponder " + reply));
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
                }
        }

        void hear(gone)
        {
                if (not m_has_quit) {
                        say("info string the engine has ended");
                        m_has_quit = true;
                }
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
                auto const rest  = text.substr(start + name_word.size());
                auto const end   = rest.find(value_word);
                auto const value = end == std::string::npos or end + value_word.size() + 1 > rest.size() ? "" : rest.substr(end + value_word.size() + 1);
                auto name        = rest.substr(0, end);
                if (name == "UCI_Variant") {
                        if (auto const v = dref_find_variant(value.c_str()); v >= 0 and v != m_variant) {
                                m_variant    = v;
                                m_is_changed = true;
                        }
                        return;
                }
                name = name == ponder ? "ponder" : name;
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
                        tell(std::format("set-param name=variant value={}", dref_hub_name(m_variant)));
                }
                tell("init");
                m_is_changed  = false;
                m_has_started = true;
                m_is_waiting  = true;
        }

        void set_position(words_type const& words)
        {
                m_game.emplace(m_variant);
                auto word = words.begin() + 1;
                if (word != words.end() and *word == "fen" and ++word != words.end() and not m_game->set_fen(*word)) {
                        say("info string there is no such position: " + *word);
                        m_game.reset();
                        return;
                }
                if (word != words.end()) {
                        ++word;
                }
                if (word == words.end()) {
                        return;
                }
                for (++word; word != words.end(); ++word) {
                        if (m_game->make(*word).empty()) {
                                say("info string this move is not legal: " + *word);
                                m_game.reset();
                                return;
                        }
                }
        }

        // The level of Hub, from the arguments of go.
        [[nodiscard]] auto level(words_type const& words)
                -> std::string
        {
                auto const number = [&](std::string_view name) -> std::optional<int> {
                        auto const it = std::ranges::find(words, name);
                        return it != words.end() and it + 1 != words.end() ? hub::read_number<int>(*(it + 1)) : std::nullopt;
                };
                auto const seconds = [](int milliseconds) -> std::string {
                        constexpr auto thousand = 1000;
                        auto const ms           = std::max(milliseconds, 0);
                        return std::format("{}.{:03}", ms / thousand, ms % thousand);
                };
                auto const is_white  = m_game->is_white_to_move();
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
                } else if (time and m_time) {
                        auto const other = number(is_white ? "btime" : "wtime").value_or(*time);
                        auto const plan  = (*m_time)({.time_left = *time, .increment = increment, .moves_left = moves, .opponent_time_left = other, .ply_count = m_game->ply_count()});
                        result += " average=" + seconds(plan.optimum);
                        // An engine that gets very little time is not stopped, as it may not have found any move yet.
                        constexpr auto shortest_limit = 20;
                        if (plan.limit >= shortest_limit) {
                                m_limit = clock::now() + std::chrono::milliseconds(plan.limit);
                        }
                } else if (time) {
                        if (moves > 0) {
                                result += std::format(" moves={}", moves);
                        }
                        // The engine adds the increment for this move itself.
                        result += " time=" + seconds(*time - increment);
                        if (increment > 0) {
                                result += " inc=" + seconds(increment);
                        }
                }
                return result == "level" ? "level infinite" : result;
        }

        void go(words_type const& words)
        {
                if (not m_game) {
                        say("bestmove 0000");
                        return;
                }
                tell("pos " + m_game->hub_position());
                tell(level(words));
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
                        tell("new-game");
                        if (m_time) {
                                m_time->new_game();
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

public:
        bridge(mailbox<news>* inbox, child_process* engine, bool divides_time)
                : m_inbox(inbox)
                , m_engine(engine)
        {
                constexpr auto overhead = 10;
                if (divides_time) {
                        m_time.emplace(overhead);
                }
        }

        void run()
        {
                while (not m_has_quit) {
                        auto const item = m_limit ? m_inbox->receive_until(*m_limit) : m_inbox->receive();
                        if (item) {
                                std::visit([&](auto const& x) -> void { hear(x); }, *item);
                        } else if (std::exchange(m_limit, std::nullopt)) {
                                tell("stop");
                        } else {
                                break;
                        }
                        while (not m_is_waiting and not m_postponed.empty()) {
                                auto const next = std::move(m_postponed.front());
                                m_postponed.pop_front();
                                obey(next);
                        }
                }
        }
};

void play(program const& p)
{
        auto engine       = child_process(p.command, p.arguments, p.directory);
        auto inbox        = mailbox<news>();
        auto const talker = std::jthread([&] -> void {
                while (auto text = engine.receive()) {
                        inbox.push(from_engine(*std::move(text)));
                }
                inbox.push(gone());
        });
        // It waits for the caller, who may say nothing more when the engine ends, and so nobody waits for it.
        std::thread([&inbox] -> void {
                for (auto text = std::string(); std::getline(std::cin, text);) {
                        inbox.push(from_caller(text));
                }
                inbox.push(from_caller("quit"));
        }).detach();

        bridge(&inbox, &engine, p.divides_time).run();

        constexpr auto patience = 2000U;
        engine.send("quit");
        engine.close_input();
        engine.end(patience);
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
                play(find_program(fs::absolute(args[0]).parent_path(), args[1], {args.begin() + 2, args.end()}));
        } catch (std::exception const& e) {
                // The caller shows one of them to its user.
                say(std::format("info string {}", e.what()));
                std::cerr << e.what() << '\n';
                status = EXIT_FAILURE;
        }
        // Not by returning, as one thread may still wait for the caller.
        std::_Exit(status);
}
