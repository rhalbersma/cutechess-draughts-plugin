//          Copyright Rein Halbersma 2027.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef PROTOCOLS_PROGRAMS_HPP
#define PROTOCOLS_PROGRAMS_HPP

#include <ludi/dctl/ui/hub.hpp> // read_number
#include <algorithm>            // equal
#include <cctype>               // isdigit, tolower
#include <cstdint>              // uint32_t
#include <filesystem>           // absolute, canonical, current_path, exists, path, temp_directory_path
#include <format>               // format
#include <fstream>              // ifstream
#include <ios>                  // binary, streamoff
#include <optional>             // optional
#include <stdexcept>            // runtime_error
#include <string>               // string
#include <string_view>          // string_view
#include <utility>              // move
#include <vector>               // vector

namespace protocols {

namespace fs = std::filesystem;

[[nodiscard]] inline auto same_text(std::string_view a, std::string_view b)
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
        fs::path directory = fs::current_path();
        bool needs_limit   = false; // for an engine that does not watch its clock
};

// A bridge to Hub in the folder of this program.
[[nodiscard]] inline auto find_bridge(fs::path const& folder, std::string const& name)
        -> fs::path
{
#ifdef _WIN32
        auto const bridge = folder / (name + ".exe");
#else
        // There are Linux versions of some, and Wine runs the others.
        auto bridge = folder / name;
        if (not fs::exists(bridge)) {
                bridge += ".exe";
        }
#endif
        if (not fs::exists(bridge)) {
                throw std::runtime_error(std::format("this engine needs {}, which is not in {}", bridge.filename().string(), folder.string()));
        }
        return bridge;
}

// On Linux a Windows program goes through Wine.
[[nodiscard]] inline auto with_wine(program p)
        -> program
{
#ifndef _WIN32
        if (same_text(p.command.extension().string(), ".exe")) {
                p.arguments.insert(p.arguments.begin(), p.command);
                // Wine has the files of Linux on drive Z.
                for (auto& a : p.arguments) {
                        if (auto const text = a.string(); text.starts_with('/')) {
                                a = "Z:" + text;
                        }
                }
                p.command = "wine";
        }
#endif
        return p;
}

// Whether a DLL is for 32 bits, going by the header that all of them have.
[[nodiscard]] inline auto is_for_32_bits(fs::path const& library)
        -> bool
{
        constexpr auto place_of_offset = 0x3c;
        constexpr auto size_of_mark    = 4;
        constexpr auto i386            = 0x14cU;

        auto file       = std::ifstream(library, std::ios::binary);
        auto const byte = [&] -> std::uint32_t { return static_cast<std::uint32_t>(file.get()); };
        file.seekg(place_of_offset);
        auto offset = static_cast<std::uint32_t>(0);
        for (auto shift = 0U; shift < 32U; shift += 8U) { // NOLINT(readability-magic-numbers): the bits of four bytes
                offset |= byte() << shift;
        }
        file.seekg(static_cast<std::streamoff>(offset) + size_of_mark);
        auto const low = byte();
        return file.good() and (low | (byte() << 8U)) == i386; // NOLINT(readability-magic-numbers): the bits of a byte
}

// An engine for CheckerBoard looks for its files in the folder of CheckerBoard, of which its own may be the folder engines.
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters): a folder and then what to run, as in all of these
[[nodiscard]] inline auto checkerboard_engine(fs::path const& folder, fs::path const& command)
        -> program
{
        auto const library = fs::absolute(command);
        if (not fs::exists(library)) {
                throw std::runtime_error("there is no engine " + library.string());
        }
        auto p    = program();
        p.command = find_bridge(folder, is_for_32_bits(library) ? "cb-32_to_hub_bridge" : "cb_to_hub_bridge");
        p.arguments.push_back(library);
        p.needs_limit = true;
        // Without a folder of its own the caller has this program start in that for temporary files.
        if (fs::canonical(fs::current_path()) == fs::canonical(fs::temp_directory_path())) {
                auto const own = library.parent_path();
                p.directory    = same_text(own.filename().string(), "engines") ? own.parent_path() : own;
        }
        return with_wine(std::move(p));
}

[[nodiscard]] inline auto is_serial_port(std::string_view name)
        -> bool
{
        constexpr auto com = std::string_view("COM");
        auto const is_com  = name.size() > com.size() and same_text(name.substr(0, com.size()), com) and std::isdigit(static_cast<unsigned char>(name[com.size()])) != 0;
        return is_com or name.starts_with("/dev/");
}

[[nodiscard]] inline auto dxp_follower(fs::path const& folder, std::string command)
        -> program
{
        constexpr auto default_port = "27531";

        auto p = program();
        if (same_text(fs::path(command).filename().string(), "dam.exe")) {
                p.command = find_bridge(folder, "dam-v2.2_to_hub_bridge");
                p.arguments.push_back(fs::absolute(command));
                return with_wine(std::move(p));
        }
        p.command = find_bridge(folder, "dxp_to_hub_bridge");
        if (is_serial_port(command)) {
                if (command.ends_with(':')) {
                        command.pop_back();
                }
                p.arguments.emplace_back("serial=" + command);
                return with_wine(std::move(p));
        }
        auto port = std::string(default_port);
        if (auto const colon = command.find(':'); colon != std::string::npos) {
                port = command.substr(colon + 1);
                command.resize(colon);
        }
        if (command.find_first_of("/\\") != std::string::npos or not ludi::dctl::hub::read_number<unsigned short>(port)) {
                throw std::runtime_error("with protocol dxp the command is where the program waits, such as localhost:27531 or COM2, or Dam's DAM.EXE, and not " + command);
        }
        p.arguments.emplace_back(command);
        p.arguments.emplace_back(port);
        return with_wine(std::move(p));
}

[[nodiscard]] inline auto find_program(fs::path const& folder, std::string const& protocol, std::vector<fs::path> const& command)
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

} // namespace protocols

#endif // PROTOCOLS_PROGRAMS_HPP
