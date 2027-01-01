//          Copyright Rein Halbersma 2010-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef PROTOCOLS_MAILBOX_HPP
#define PROTOCOLS_MAILBOX_HPP

#include <chrono>             // steady_clock
#include <condition_variable> // condition_variable
#include <mutex>              // mutex, unique_lock
#include <optional>           // nullopt, optional
#include <queue>              // queue
#include <utility>            // move

// What some threads have for another, which waits for it.
template<class T>
class mailbox
{
        std::mutex m_mutex;
        std::condition_variable m_has_news;
        std::queue<T> m_items;
        bool m_is_at_end = false;

        [[nodiscard]] auto pop()
                -> std::optional<T>
        {
                if (m_items.empty()) {
                        return std::nullopt;
                }
                auto item = std::move(m_items.front());
                m_items.pop();
                return item;
        }

public:
        void push(T item)
        {
                auto const lock = std::unique_lock(m_mutex);
                m_items.push(std::move(item));
                m_has_news.notify_one();
        }

        // After this there is nothing more to come.
        void close()
        {
                auto const lock = std::unique_lock(m_mutex);
                m_is_at_end     = true;
                m_has_news.notify_one();
        }

        [[nodiscard]] auto receive()
                -> std::optional<T>
        {
                auto lock = std::unique_lock(m_mutex);
                m_has_news.wait(lock, [this] -> bool { return m_is_at_end or not m_items.empty(); });
                return pop();
        }

        // As above, and there is none either when the time comes first.
        [[nodiscard]] auto receive_until(std::chrono::steady_clock::time_point time)
                -> std::optional<T>
        {
                auto lock = std::unique_lock(m_mutex);
                m_has_news.wait_until(lock, time, [this] -> bool { return m_is_at_end or not m_items.empty(); });
                return pop();
        }
};

#endif // PROTOCOLS_MAILBOX_HPP
