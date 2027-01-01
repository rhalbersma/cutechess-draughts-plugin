//          Copyright Rein Halbersma 2027.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <boost/test/unit_test.hpp> // BOOST_AUTO_TEST_CASE, BOOST_AUTO_TEST_SUITE, BOOST_AUTO_TEST_SUITE_END, BOOST_CHECK, BOOST_CHECK_EQUAL
#include <mailbox.hpp>              // mailbox
#include <chrono>                   // milliseconds, minutes, steady_clock
#include <thread>                   // jthread

BOOST_AUTO_TEST_SUITE(Mailbox)

BOOST_AUTO_TEST_CASE(ItemsComeInTheOrderInWhichTheyWerePut)
{
        constexpr auto count = 1000;
        auto box             = protocols::mailbox<int>();
        auto const sender    = std::jthread([&] -> void {
                for (auto i = 0; i < count; ++i) {
                        box.push(i);
                }
        });
        for (auto i = 0; i < count; ++i) {
                BOOST_CHECK_EQUAL(box.receive().value_or(-1), i);
        }
}

BOOST_AUTO_TEST_CASE(WaitingEndsAtATime)
{
        auto box       = protocols::mailbox<int>();
        auto const now = std::chrono::steady_clock::now();
        BOOST_CHECK(not box.receive_until(now + std::chrono::milliseconds(20)));
        BOOST_CHECK(std::chrono::steady_clock::now() >= now + std::chrono::milliseconds(20));
        box.push(1);
        BOOST_CHECK_EQUAL(box.receive_until(now + std::chrono::minutes(1)).value_or(-1), 1);
}

BOOST_AUTO_TEST_SUITE_END()
