//          Copyright Rein Halbersma 2027.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef PROTOCOLS_ENGINES_HPP
#define PROTOCOLS_ENGINES_HPP

#include "bridge.hpp"           // failure_of, from_engine, gone, news
#include "mailbox.hpp"          // mailbox
#include "programs.hpp"         // program
#include <child_process.hpp>    // child_process
#include <ludi/dctl/ui/hub.hpp> // quoted
#include <chrono>               // milliseconds
#include <format>               // format
#include <functional>           // function
#include <future>               // future, promise
#include <memory>               // make_shared, shared_ptr
#include <optional>             // optional
#include <string>               // string
#include <string_view>          // string_view
#include <thread>               // jthread, thread
#include <utility>              // move

namespace protocols {

// An engine that is another program.
class engine_program
{
        processes::child_process m_process;
        std::jthread m_listener;

public:
        static constexpr auto needs_limit = false;

        engine_program(program const& p, mailbox<news>& inbox)
                : m_process(p.command, p.arguments, p.directory)
                , m_listener([this, &inbox] -> void {
                        while (auto text = m_process.receive()) {
                                inbox.push(from_engine(*std::move(text)));
                        }
                        inbox.push(gone());
                })
        {}

        void send(std::string_view text) const
        {
                m_process.send(text);
        }

        void end(std::chrono::milliseconds patience)
        {
                m_process.send("quit");
                m_process.close_input();
                m_process.end(patience);
        }
};

// An engine that is played by this program itself, in a thread of its own, which speaks Hub with the rest.
class engine_thread
{
public:
        using listener = std::function<std::optional<std::string>()>;
        using speaker  = std::function<void(std::string_view)>;

private:
        std::shared_ptr<mailbox<std::string>> m_lines = std::make_shared<mailbox<std::string>>();
        std::future<void> m_end;

        // What the thread does.
        static void play(std::function<void(listener, speaker)> const& run, std::shared_ptr<mailbox<std::string>> const& lines, std::shared_ptr<mailbox<news>> const& inbox, std::promise<void> ended)
        {
                auto const say     = [&](std::string_view text) -> void { inbox->push(from_engine(std::string(text))); };
                auto const failure = failure_of([&] -> void { run([&] -> std::optional<std::string> { return lines->receive(); }, say); });
                if (failure) {
                        say(std::format("error message={}", hub::quoted(*failure)));
                }
                inbox->push(gone());
                ended.set_value();
        }

public:
        static constexpr auto needs_limit = true; // as these engines do not watch their clock

        // The thread keeps what it needs. An engine may never end, and then the program ends without it.
        engine_thread(std::function<void(listener, speaker)> run, std::shared_ptr<mailbox<news>> inbox)
        {
                auto ended = std::promise<void>();
                m_end      = ended.get_future();
                std::thread(play, std::move(run), m_lines, std::move(inbox), std::move(ended)).detach();
        }

        void send(std::string_view text) const
        {
                m_lines->push(std::string(text));
        }

        void end(std::chrono::milliseconds patience) const
        {
                send("quit");
                m_end.wait_for(patience);
        }
};

} // namespace protocols

#endif // PROTOCOLS_ENGINES_HPP
