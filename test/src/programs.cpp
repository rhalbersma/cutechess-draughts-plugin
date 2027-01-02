//          Copyright Rein Halbersma 2027.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <boost/test/unit_test.hpp> // BOOST_AUTO_TEST_CASE, BOOST_CHECK, BOOST_CHECK_EQUAL, BOOST_CHECK_THROW, BOOST_FIXTURE_TEST_SUITE, BOOST_AUTO_TEST_SUITE_END
#include <programs.hpp>             // address_of, checkerboard_folder, dam_bridge, existing_library, hub_engine, is_initiator, other_checkerboard_bridge, program, same_text
#include <filesystem>               // create_directories, current_path, path, remove_all, temp_directory_path
#include <format>                   // format
#include <fstream>                  // ofstream
#include <ios>                      // binary
#include <stdexcept>                // runtime_error
#include <string>                   // string
#include <vector>                   // vector
#ifdef _WIN32
#include <cstdint> // uint32_t
#endif

namespace {

namespace fs = std::filesystem;

// A folder with all bridges, as Windows programs, and one with engines. What is in the files does not matter.
class folders
{
        fs::path m_old = fs::current_path();
        fs::path m_top = fs::canonical(fs::temp_directory_path()) / "cutechess-draughts-extension.test";

        static void write(fs::path const& file, std::string const& text)
        {
                std::ofstream(file, std::ios::binary) << text;
        }

        // The start of a DLL, up to the machine it is for.
        [[nodiscard]] static auto library(std::string const& machine)
                -> std::string
        {
                return std::string(0x3c, '.') + std::string("\x40\0\0\0", 4) + std::string("PE\0\0", 4) + machine + "..";
        }

public:
        folders()
        {
                fs::remove_all(m_top);
                fs::create_directories(protocols());
                fs::create_directories(m_top / "cb" / "Engines");
                for (auto const* const name : {"cb_to_uci_bridge.exe", "cb-32_to_uci_bridge.exe", "dam-v2.2_to_uci_bridge.exe"}) {
                        write(protocols() / name, "");
                }
                write(engines() / "of32.dll", library("\x4c\x01"));
                write(engines() / "of64.dll", library("\x64\x86"));
                write(engines() / "empty.dll", "");
                write(m_top / "cb" / "own.dll", library("\x64\x86"));
        }

        ~folders()
        {
                fs::current_path(m_old);
                fs::remove_all(m_top);
        }

        folders(folders const&)                    = delete;
        folders(folders&&)                         = delete;
        auto operator=(folders const&) -> folders& = delete;
        auto operator=(folders&&) -> folders&      = delete;

        [[nodiscard]] auto protocols() const
                -> fs::path
        {
                return m_top / "protocols";
        }

        [[nodiscard]] auto engines() const
                -> fs::path
        {
                return m_top / "cb" / "Engines";
        }

        // The other bridge that a library needs, and nothing if there is none.
        [[nodiscard]] auto cb(fs::path const& library, std::vector<fs::path> const& options = {}) const
                -> std::string
        {
                auto const other = protocols::other_checkerboard_bridge(library, options, protocols());
                return other ? text_of(*other) : "";
        }

        [[nodiscard]] auto dam(fs::path const& command) const
                -> std::string
        {
                auto const other = protocols::dam_bridge(protocols(), {command});
                return other ? text_of(*other) : "";
        }

        // The Windows program and its arguments, without the Wine that runs it on other systems.
        [[nodiscard]] static auto text_of(protocols::program const& p)
                -> std::string
        {
                auto words = p.arguments;
#ifdef _WIN32
                words.insert(words.begin(), p.command);
#else
                BOOST_CHECK_EQUAL(p.command, "wine");
                BOOST_CHECK(words.front().string().starts_with("Z:"));
#endif
                auto text = std::string();
                for (auto const& word : words) {
                        text += (text.empty() ? "" : " ") + word.filename().string();
                }
                return text;
        }
};

} // namespace

BOOST_FIXTURE_TEST_SUITE(Programs, folders)

BOOST_AUTO_TEST_CASE(ASameTextInCapitalsOrNot)
{
        BOOST_CHECK(protocols::same_text("DAM.exe", "dam.EXE"));
        BOOST_CHECK(not protocols::same_text("dam", "dam2"));
        BOOST_CHECK(not protocols::same_text("dam", "dxp"));
}

BOOST_AUTO_TEST_CASE(AHubEngineIsStartedItself)
{
        auto const p = protocols::hub_engine({"scan", "hub"});
        BOOST_CHECK_EQUAL(p.command, "scan");
        BOOST_CHECK(p.arguments == std::vector<fs::path>{"hub"});
        BOOST_CHECK_EQUAL(text_of(protocols::hub_engine({fs::absolute("scan.exe"), "hub"})), "scan.exe hub");
}

BOOST_AUTO_TEST_CASE(ALibraryNeedsTheBridgeOfItsSize)
{
#ifdef _WIN32
        constexpr auto is_32_bits = sizeof(void*) == sizeof(std::uint32_t);
        BOOST_CHECK_EQUAL(cb(engines() / "of32.dll"), is_32_bits ? "" : "cb-32_to_uci_bridge.exe of32.dll");
        BOOST_CHECK_EQUAL(cb(engines() / "of64.dll", {"x"}), is_32_bits ? "cb_to_uci_bridge.exe of64.dll x" : "");
#else
        BOOST_CHECK_EQUAL(cb(engines() / "of32.dll"), "cb-32_to_uci_bridge.exe of32.dll");
        BOOST_CHECK_EQUAL(cb(engines() / "of64.dll", {"x"}), "cb_to_uci_bridge.exe of64.dll x");
        BOOST_CHECK_EQUAL(cb(engines() / "empty.dll"), "cb_to_uci_bridge.exe empty.dll");
        BOOST_CHECK_EQUAL(cb(engines() / "engine.so"), "");
#endif
}

BOOST_AUTO_TEST_CASE(ALibraryThatIsNotThere)
{
        BOOST_CHECK_EQUAL(protocols::existing_library(engines() / "of64.dll"), engines() / "of64.dll");
        BOOST_CHECK_THROW(static_cast<void>(protocols::existing_library(engines() / "none.dll")), std::runtime_error);
}

BOOST_AUTO_TEST_CASE(ACheckerBoardEngineStartsInItsFolderIfThereIsNoOther)
{
        fs::current_path(protocols());
        BOOST_CHECK_EQUAL(protocols::checkerboard_folder(engines() / "of64.dll"), protocols());
        fs::current_path(fs::temp_directory_path());
        BOOST_CHECK_EQUAL(protocols::checkerboard_folder(engines() / "of64.dll"), engines().parent_path());
        BOOST_CHECK_EQUAL(protocols::checkerboard_folder(engines().parent_path() / "own.dll"), engines().parent_path());
}

BOOST_AUTO_TEST_CASE(WhereAProgramWaitsForAConnection)
{
        auto const text = [](std::string const& command) -> std::string {
                auto const a = protocols::address_of(command);
                return a.device.empty() ? std::format("{} {}", a.host, a.port) : a.device;
        };
        BOOST_CHECK_EQUAL(text("localhost"), "localhost 27531");
        BOOST_CHECK_EQUAL(text("localhost:27532"), "localhost 27532");
        BOOST_CHECK_EQUAL(text("com2:"), "com2");
        BOOST_CHECK_EQUAL(text("COM2"), "COM2");
        BOOST_CHECK_EQUAL(text("/dev/ttyS0"), "/dev/ttyS0");
        BOOST_CHECK_EQUAL(text("com"), "com 27531");
        BOOST_CHECK_EQUAL(text("company"), "company 27531");
        BOOST_CHECK_EQUAL(text("port1"), "port1 27531");
        for (auto const* const command : {"engines/scan", "engines\\scan", "localhost:", "localhost:65536"}) {
                BOOST_CHECK_THROW(static_cast<void>(protocols::address_of(command)), std::runtime_error);
        }
}

BOOST_AUTO_TEST_CASE(TheRoleOfTheOtherProgram)
{
        BOOST_CHECK(not protocols::is_initiator({}));
        BOOST_CHECK(not protocols::is_initiator({"follower"}));
        BOOST_CHECK(protocols::is_initiator({"initiator"}));
        BOOST_CHECK_THROW(static_cast<void>(protocols::is_initiator({"wait"})), std::runtime_error);
}

BOOST_AUTO_TEST_CASE(DamHasABridgeOfItsOwn)
{
        BOOST_CHECK_EQUAL(dam("dam/DAM.EXE"), "dam-v2.2_to_uci_bridge.exe DAM.EXE");
        BOOST_CHECK_EQUAL(dam("localhost"), "");
        fs::remove(protocols() / "dam-v2.2_to_uci_bridge.exe");
        BOOST_CHECK_THROW(static_cast<void>(dam("dam/DAM.EXE")), std::runtime_error);
}

BOOST_AUTO_TEST_SUITE_END()
