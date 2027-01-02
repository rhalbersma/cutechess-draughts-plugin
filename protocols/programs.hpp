//          Copyright Rein Halbersma 2027.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef PROTOCOLS_PROGRAMS_HPP
#define PROTOCOLS_PROGRAMS_HPP

#include <ludi/dctl/ui/hub.hpp> // read_number
#include <algorithm>            // equal
#include <cctype>               // isdigit, tolower
#include <cstdint>              // uint16_t, uint32_t
#include <filesystem>           // absolute, canonical, current_path, exists, path, temp_directory_path
#include <format>               // format
#include <fstream>              // ifstream
#include <ios>                  // binary, streamoff
#include <optional>             // nullopt, optional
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

// What to start, and where.
struct program
{
        fs::path command;
        std::vector<fs::path> arguments;
        fs::path directory = fs::current_path();
};

// Another bridge in the folder of this program, which only runs on Windows, or else with Wine.
[[nodiscard]] inline auto find_bridge(fs::path const& folder, std::string const& name)
        -> fs::path
{
        auto const bridge = folder / (name + ".exe");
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

[[nodiscard]] inline auto hub_engine(std::vector<fs::path> const& command)
        -> program
{
        auto p      = program();
        p.command   = command.front();
        p.arguments = {command.begin() + 1, command.end()};
        return with_wine(std::move(p));
}

[[nodiscard]] inline auto existing_library(fs::path const& file)
        -> fs::path
{
        auto library = fs::absolute(file);
        if (not fs::exists(library)) {
                throw std::runtime_error("there is no engine " + library.string());
        }
        return library;
}

// An engine for CheckerBoard looks for its files in the folder of CheckerBoard, of which its own may be the folder engines. Without
// a folder of its own the caller has this program start in that for temporary files.
[[nodiscard]] inline auto checkerboard_folder(fs::path const& library)
        -> fs::path
{
        if (fs::canonical(fs::current_path()) != fs::canonical(fs::temp_directory_path())) {
                return fs::current_path();
        }
        auto const own = library.parent_path();
        return same_text(own.filename().string(), "engines") ? own.parent_path() : own;
}

// A program can only load a library of its own system, and of as many bits. Returns the one for this library, if it is not this
// program.
[[nodiscard]] inline auto other_checkerboard_bridge(fs::path const& library, std::vector<fs::path> const& options, fs::path const& folder)
        -> std::optional<program>
{
        auto const is_32_bits = is_for_32_bits(library);
#ifdef _WIN32
        if (is_32_bits == (sizeof(void*) == sizeof(std::uint32_t))) {
                return std::nullopt;
        }
#else
        if (not same_text(library.extension().string(), ".dll")) {
                return std::nullopt;
        }
#endif
        auto p    = program();
        p.command = find_bridge(folder, is_32_bits ? "cb-32_to_uci_bridge" : "cb_to_uci_bridge");
        p.arguments.push_back(library);
        p.arguments.insert(p.arguments.end(), options.begin(), options.end());
        return with_wine(std::move(p));
}

[[nodiscard]] inline auto is_serial_port(std::string_view name)
        -> bool
{
        constexpr auto com = std::string_view("COM");
        auto const is_com  = name.size() > com.size() and same_text(name.substr(0, com.size()), com) and std::isdigit(static_cast<unsigned char>(name[com.size()])) != 0;
        return is_com or name.starts_with("/dev/");
}

// The bridge that starts Dam 2.2, if the command is that program.
[[nodiscard]] inline auto dam_bridge(fs::path const& folder, std::vector<fs::path> const& command)
        -> std::optional<program>
{
        if (not same_text(command.front().filename().string(), "dam.exe")) {
                return std::nullopt;
        }
        auto p    = program();
        p.command = find_bridge(folder, "dam-v2.2_to_uci_bridge");
        p.arguments.push_back(fs::absolute(command.front()));
        return with_wine(std::move(p));
}

// Where a program waits for a connection: a host and a port, or a device.
struct address
{
        std::string host;
        std::uint16_t port = 27'531;
        std::string device;
};

[[nodiscard]] inline auto address_of(std::string command)
        -> address
{
        auto result = address();
        if (is_serial_port(command)) {
                if (command.ends_with(':')) {
                        command.pop_back();
                }
                result.device = std::move(command);
                return result;
        }
        auto const colon = command.find(':');
        auto port        = std::optional(result.port);
        if (colon != std::string::npos) {
                port = ludi::dctl::hub::read_number<std::uint16_t>(std::string_view(command).substr(colon + 1));
        }
        result.host = command.substr(0, colon);
        if (result.host.find_first_of("/\\") != std::string::npos or not port) {
                throw std::runtime_error("with protocol dxp the command is where the program waits, such as localhost:27531 or COM2, or Dam's DAM.EXE, and not " + command);
        }
        result.port = *port;
        return result;
}

// Whether the other program asks for the games, or plays those that it is asked for.
[[nodiscard]] inline auto is_initiator(std::vector<fs::path> const& options)
        -> bool
{
        if (options.empty()) {
                return false;
        }
        auto const role = options.front().string();
        if (role != "follower" and role != "initiator") {
                throw std::runtime_error("with protocol dxp the argument is follower or initiator, and not " + role);
        }
        return role == "initiator";
}

} // namespace protocols

#endif // PROTOCOLS_PROGRAMS_HPP
