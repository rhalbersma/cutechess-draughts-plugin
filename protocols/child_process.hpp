//          Copyright Rein Halbersma 2027.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef PROTOCOLS_CHILD_PROCESS_HPP
#define PROTOCOLS_CHILD_PROCESS_HPP

#include <cstddef>      // size_t
#include <filesystem>   // path
#include <optional>     // nullopt, optional
#include <stdexcept>    // runtime_error
#include <string>       // string, wstring
#include <string_view>  // string_view
#include <system_error> // error_code, generic_category, system_category
#include <vector>       // vector
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>     // EINTR, errno
#include <csignal>    // SIGKILL, SIGPIPE, SIG_DFL, SIG_IGN, signal
#include <fcntl.h>    // FD_CLOEXEC, F_SETFD, fcntl
#include <sys/wait.h> // waitpid
#include <unistd.h>   // _exit, chdir, close, dup2, execvp, fork, pipe, read, write
#ifdef __linux__
#include <sys/prctl.h> // PR_SET_PDEATHSIG, prctl
#endif
#endif

// Another program, which gets lines on its standard input, and of which the standard output is read line by line. Its standard
// error is that of this program. It ends no later than this one.
class child_process
{
#ifdef _WIN32
        using handle = HANDLE;

        static constexpr handle none = nullptr;

        HANDLE m_job     = nullptr;
        HANDLE m_process = nullptr;

        static void close(HANDLE h)
        {
                CloseHandle(h);
        }

        [[noreturn]] static void fail(std::string const& what)
        {
                auto const code = std::error_code(static_cast<int>(GetLastError()), std::system_category());
                throw std::runtime_error(what + ": " + code.message());
        }

        // As CommandLineToArgvW takes it apart again.
        [[nodiscard]] static auto quoted(std::wstring const& argument)
                -> std::wstring
        {
                if (not argument.empty() and argument.find_first_of(L" \t\"") == std::wstring::npos) {
                        return argument;
                }
                auto text        = std::wstring(L"\"");
                auto backslashes = std::size_t(0);
                for (auto const c : argument) {
                        if (c == L'\\') {
                                ++backslashes;
                                continue;
                        }
                        text.append(c == L'"' ? (2 * backslashes) + 1 : backslashes, L'\\');
                        backslashes = 0;
                        text += c;
                }
                text.append(2 * backslashes, L'\\');
                return text + L'"';
        }
#else
        using handle = int;

        static constexpr handle none = -1;

        pid_t m_process = -1;

        static void close(int h)
        {
                ::close(h);
        }
#endif

        handle m_input  = none;
        handle m_output = none;
        std::string m_text; // read, but not yet a whole line

        [[nodiscard]] auto read_some(char* data, std::size_t size) const
                -> std::size_t
        {
#ifdef _WIN32
                auto count = DWORD(0);
                return ReadFile(m_output, data, static_cast<DWORD>(size), &count, nullptr) != 0 ? count : 0;
#else
                while (true) {
                        auto const count = ::read(m_output, data, size);
                        if (count >= 0 or errno != EINTR) {
                                return count > 0 ? static_cast<std::size_t>(count) : 0;
                        }
                }
#endif
        }

public:
        // The command is a path, or else the name of a program that is installed.
        child_process(std::filesystem::path const& command, std::vector<std::filesystem::path> const& arguments, std::filesystem::path const& directory)
        {
#ifdef _WIN32
                auto inheritable = SECURITY_ATTRIBUTES{.nLength = sizeof(SECURITY_ATTRIBUTES), .lpSecurityDescriptor = nullptr, .bInheritHandle = TRUE};
                auto its_input   = HANDLE();
                auto its_output  = HANDLE();
                if (CreatePipe(&its_input, &m_input, &inheritable, 0) == 0 or CreatePipe(&m_output, &its_output, &inheritable, 0) == 0) {
                        fail("no pipe");
                }
                SetHandleInformation(m_input, HANDLE_FLAG_INHERIT, 0);
                SetHandleInformation(m_output, HANDLE_FLAG_INHERIT, 0);

                // The child belongs to a job that ends with its last handle, and so with this program, however that ends.
                m_job       = CreateJobObjectW(nullptr, nullptr);
                auto limits = JOBOBJECT_EXTENDED_LIMIT_INFORMATION();
                limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
                SetInformationJobObject(m_job, JobObjectExtendedLimitInformation, &limits, sizeof(limits));

                auto line = quoted(command.native());
                for (auto const& a : arguments) {
                        line += L' ' + quoted(a.native());
                }
                auto startup       = STARTUPINFOW();
                startup.cb         = sizeof(startup);
                startup.dwFlags    = STARTF_USESTDHANDLES;
                startup.hStdInput  = its_input;
                startup.hStdOutput = its_output;
                startup.hStdError  = GetStdHandle(STD_ERROR_HANDLE);
                auto process       = PROCESS_INFORMATION();
                auto const started = CreateProcessW(nullptr, line.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED, nullptr, directory.c_str(), &startup, &process);
                auto const error   = GetLastError();
                close(its_input);
                close(its_output);
                if (started == 0) {
                        SetLastError(error);
                        fail("cannot start " + command.string());
                }
                AssignProcessToJobObject(m_job, process.hProcess);
                ResumeThread(process.hThread);
                close(process.hThread);
                m_process = process.hProcess;
#else
                int input[2];
                int output[2];
                int failure[2];
                if (::pipe(input) != 0 or ::pipe(output) != 0 or ::pipe(failure) != 0) {
                        throw std::runtime_error("no pipe");
                }
                for (auto const h : {input[1], output[0], failure[0], failure[1]}) {
                        ::fcntl(h, F_SETFD, FD_CLOEXEC);
                }
                auto texts = std::vector<std::string>{command.string()};
                for (auto const& a : arguments) {
                        texts.push_back(a.string());
                }
                auto argv = std::vector<char*>();
                for (auto& t : texts) {
                        argv.push_back(t.data());
                }
                argv.push_back(nullptr);

                // A program that is gone is noticed when its output ends, and not by writing to it.
                std::signal(SIGPIPE, SIG_IGN);
                m_process = ::fork();
                if (m_process == 0) {
#ifdef __linux__
                        ::prctl(PR_SET_PDEATHSIG, SIGKILL);
#endif
                        std::signal(SIGPIPE, SIG_DFL);
                        ::dup2(input[0], 0);
                        ::dup2(output[1], 1);
                        ::close(input[0]);
                        ::close(output[1]);
                        if (::chdir(directory.c_str()) == 0) {
                                ::execvp(argv.front(), argv.data());
                        }
                        auto const error = errno;
                        ::_exit(::write(failure[1], &error, sizeof(error)) < 0 ? 2 : 1);
                }
                ::close(input[0]);
                ::close(output[1]);
                ::close(failure[1]);
                m_input          = input[1];
                m_output         = output[0];
                auto error       = 0;
                auto const count = ::read(failure[0], &error, sizeof(error));
                ::close(failure[0]);
                if (m_process < 0 or count > 0) {
                        throw std::runtime_error("cannot start " + command.string() + ": " + std::error_code(error, std::generic_category()).message());
                }
#endif
        }

        ~child_process()
        {
                close_input();
                close(m_output);
#ifdef _WIN32
                close(m_process);
                close(m_job);
#else
                ::waitpid(m_process, nullptr, 0);
#endif
        }

        child_process(child_process const&)                    = delete;
        child_process(child_process&&)                         = delete;
        auto operator=(child_process const&) -> child_process& = delete;
        auto operator=(child_process&&) -> child_process&      = delete;

        void send(std::string_view line)
        {
                auto text = std::string(line) + '\n';
                for (auto rest = std::string_view(text); m_input != none and not rest.empty();) {
#ifdef _WIN32
                        auto count = DWORD(0);
                        if (WriteFile(m_input, rest.data(), static_cast<DWORD>(rest.size()), &count, nullptr) == 0) {
                                return;
                        }
#else
                        auto const count = ::write(m_input, rest.data(), rest.size());
                        if (count < 0 and errno == EINTR) {
                                continue;
                        }
                        if (count < 0) {
                                return;
                        }
#endif
                        rest.remove_prefix(static_cast<std::size_t>(count));
                }
        }

        // Some engines do not end before there is nothing more to read.
        void close_input()
        {
                if (m_input != none) {
                        close(m_input);
                        m_input = none;
                }
        }

        // The next line that the program writes, or none after the last one.
        [[nodiscard]] auto receive()
                -> std::optional<std::string>
        {
                constexpr auto size = std::size_t(4096);
                while (true) {
                        if (auto const end = m_text.find('\n'); end != std::string::npos) {
                                auto line = m_text.substr(0, end);
                                m_text.erase(0, end + 1);
                                if (line.ends_with('\r')) {
                                        line.pop_back();
                                }
                                return line;
                        }
                        auto const old = m_text.size();
                        m_text.resize(old + size);
                        auto const count = read_some(m_text.data() + old, size);
                        m_text.resize(old + count);
                        if (count == 0) {
                                return std::nullopt;
                        }
                }
        }

        // Ends it, if it did not end by itself in this time.
        void end(unsigned milliseconds)
        {
#ifdef _WIN32
                if (WaitForSingleObject(m_process, milliseconds) != WAIT_OBJECT_0) {
                        TerminateJobObject(m_job, 1);
                }
#else
                constexpr auto step = 10U;
                for (auto waited = 0U; waited < milliseconds; waited += step) {
                        if (::waitpid(m_process, nullptr, WNOHANG) != 0) {
                                return;
                        }
                        ::usleep(step * 1000);
                }
                ::kill(m_process, SIGKILL);
#endif
        }
};

#endif // PROTOCOLS_CHILD_PROCESS_HPP
