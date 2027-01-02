//          Copyright Rein Halbersma 2027.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <boost/test/unit_test.hpp> // BOOST_AUTO_TEST_CASE, BOOST_CHECK, BOOST_CHECK_EQUAL, BOOST_CHECK_THROW, BOOST_FIXTURE_TEST_SUITE, BOOST_AUTO_TEST_SUITE_END
#include <programs.hpp>             // find_program, program, same_text
#include <filesystem>               // create_directories, current_path, path, remove_all, temp_directory_path
#include <fstream>                  // ofstream
#include <ios>                      // binary
#include <stdexcept>                // runtime_error
#include <string>                   // string
#include <vector>                   // vector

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
                for (auto const* const name : {"cb_to_hub_bridge.exe", "cb-32_to_hub_bridge.exe", "dxp_to_hub_bridge.exe", "dam-v2.2_to_hub_bridge.exe"}) {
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

        [[nodiscard]] auto find(std::string const& protocol, std::vector<fs::path> const& command) const
                -> protocols::program
        {
                return protocols::find_program(protocols(), protocol, command);
        }

        // The Windows program and its arguments, without the Wine that runs it on other systems.
        [[nodiscard]] auto command_of(std::string const& protocol, std::vector<fs::path> const& command) const
                -> std::string
        {
                auto const p = find(protocol, command);
                auto words   = p.arguments;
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
        auto const p = find("hub", {"scan", "hub"});
        BOOST_CHECK_EQUAL(p.command, "scan");
        BOOST_CHECK(p.arguments == std::vector<fs::path>{"hub"});
        BOOST_CHECK(not p.needs_limit);
        BOOST_CHECK_EQUAL(command_of("hub", {fs::absolute("scan.exe"), "hub"}), "scan.exe hub");
}

BOOST_AUTO_TEST_CASE(ACheckerBoardEngineHasTheBridgeOfItsSize)
{
        BOOST_CHECK_EQUAL(command_of("cb", {engines() / "of32.dll"}), "cb-32_to_hub_bridge.exe of32.dll");
        BOOST_CHECK_EQUAL(command_of("cb", {engines() / "of64.dll", "x"}), "cb_to_hub_bridge.exe of64.dll x");
        BOOST_CHECK_EQUAL(command_of("cb", {engines() / "empty.dll"}), "cb_to_hub_bridge.exe empty.dll");
        BOOST_CHECK(find("cb", {engines() / "of64.dll"}).needs_limit);
        BOOST_CHECK_THROW(static_cast<void>(find("cb", {engines() / "none.dll"})), std::runtime_error);
}

BOOST_AUTO_TEST_CASE(ACheckerBoardEngineStartsInItsFolderIfThereIsNoOther)
{
        fs::current_path(protocols());
        BOOST_CHECK_EQUAL(find("cb", {engines() / "of64.dll"}).directory, protocols());
        fs::current_path(fs::temp_directory_path());
        BOOST_CHECK_EQUAL(find("cb", {engines() / "of64.dll"}).directory, engines().parent_path());
        BOOST_CHECK_EQUAL(find("cb", {engines().parent_path() / "own.dll"}).directory, engines().parent_path());
}

BOOST_AUTO_TEST_CASE(AProgramThatWaitsForAConnection)
{
        BOOST_CHECK_EQUAL(command_of("dxp", {"localhost"}), "dxp_to_hub_bridge.exe localhost 27531");
        BOOST_CHECK_EQUAL(command_of("dxp", {"localhost:27532"}), "dxp_to_hub_bridge.exe localhost 27532");
        BOOST_CHECK_EQUAL(command_of("dxp", {"com2:"}), "dxp_to_hub_bridge.exe serial=com2");
        BOOST_CHECK_EQUAL(find("dxp", {"/dev/ttyS0"}).arguments.back(), "serial=/dev/ttyS0");
        BOOST_CHECK_EQUAL(command_of("dxp", {"dam/DAM.EXE"}), "dam-v2.2_to_hub_bridge.exe DAM.EXE");
        BOOST_CHECK_THROW(static_cast<void>(find("dxp", {"engines/scan"})), std::runtime_error);
        BOOST_CHECK_THROW(static_cast<void>(find("dxp", {"localhost:"})), std::runtime_error);
        BOOST_CHECK_THROW(static_cast<void>(find("dxp", {"localhost:65536"})), std::runtime_error);
        BOOST_CHECK_EQUAL(command_of("dxp", {"com"}), "dxp_to_hub_bridge.exe com 27531");
        BOOST_CHECK_EQUAL(command_of("dxp", {"company"}), "dxp_to_hub_bridge.exe company 27531");
}

BOOST_AUTO_TEST_CASE(WhatIsMissingIsSaid)
{
        fs::remove(protocols() / "dxp_to_hub_bridge.exe");
        BOOST_CHECK_THROW(static_cast<void>(find("dxp", {"localhost"})), std::runtime_error);
        BOOST_CHECK_THROW(static_cast<void>(find("uci", {"stockfish"})), std::runtime_error);
}

#ifndef _WIN32
BOOST_AUTO_TEST_CASE(ALinuxBridgeNeedsNoWine)
{
        fs::rename(protocols() / "dxp_to_hub_bridge.exe", protocols() / "dxp_to_hub_bridge");
        BOOST_CHECK_EQUAL(find("dxp", {"localhost"}).command, protocols() / "dxp_to_hub_bridge");
}
#endif

BOOST_AUTO_TEST_SUITE_END()
