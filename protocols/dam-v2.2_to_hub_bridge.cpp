//          Copyright Rein Halbersma 2027.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

/*
 * Does for Dam 2.2, by Harm Jetten, what its user would do by hand.
 *
 * usage: dam-v2.2_to_hub_bridge DAM.EXE [OPTION]...
 *        dam-v2.2_to_hub_bridge -install SETUP.EXE FOLDER
 *
 * The first starts Dam, has it wait for a DamExchange connection and accepts
 * the games that it is asked for. Dam plays them through dxp_to_hub_bridge, in the
 * folder of this program, which gets the options and speaks Hub with whoever
 * started this. The second installs Dam, whose setup program has no way to do
 * that without questions.
 */

#define WIN32_LEAN_AND_MEAN
#ifdef _MSC_VER
#include <WinSock2.h> // as the SDK spells them
#include <Windows.h>
#else
#include <winsock2.h> // as MinGW does
#include <windows.h>
#endif

#include <cstdio>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

// The numbers that Dam has for these, whatever its language
enum Command
{
        WaitForConnection = 4011,
        PlayerComputer    = 4024
};

enum Control
{
        Accept  = IDOK,
        Moves   = 3004,
        Minutes = 3005,
        Version = 3014
};

const wchar_t* const s_settings = L"Software\\Harm Jetten\\Dam";
const wchar_t* const s_protocol = L"Protocol";
const DWORD s_startTimeout      = 20000;
const DWORD s_installTimeout    = 120000;

struct CloseHandleOf
{
        HANDLE handle;

        explicit CloseHandleOf(HANDLE h)
                : handle(h)
        {}

        ~CloseHandleOf()
        {
                if (handle != nullptr)
                        CloseHandle(handle);
        }

        CloseHandleOf(const CloseHandleOf&)            = delete;
        CloseHandleOf& operator=(const CloseHandleOf&) = delete;
};

std::string utf8(const std::wstring& text)
{
        const int size = WideCharToMultiByte(CP_UTF8, 0, text.data(), int(text.size()), nullptr, 0, nullptr, nullptr);
        std::string result(size_t(size), '\0');
        WideCharToMultiByte(CP_UTF8, 0, text.data(), int(text.size()), &result[0], size, nullptr, nullptr);
        return result;
}

[[noreturn]] void fail(const std::wstring& message)
{
        throw std::runtime_error(utf8(message));
}

// As the C run-time library of the program takes it apart again
std::wstring quoted(const std::wstring& argument)
{
        if (!argument.empty() && argument.find_first_of(L" \t\"") == std::wstring::npos)
                return argument;
        std::wstring result = L"\"";
        size_t backslashes  = 0;
        for (const wchar_t c : argument) {
                if (c == L'"')
                        result.append(backslashes + 1, L'\\');
                backslashes = c == L'\\' ? backslashes + 1 : 0;
                result += c;
        }
        result.append(backslashes, L'\\');
        return result + L'"';
}

// A desktop that nobody sees. A Dam doesn't start if it finds the window of
// another, which it only looks for on its own desktop. Messages don't go from one
// desktop to another either, so this program goes there too.
class HiddenDesktop
{
public:
        HiddenDesktop()
                : m_name(L"cutechess_dam22_bridge_" + std::to_wstring(GetCurrentProcessId()))
                , m_desktop(CreateDesktopW(m_name.c_str(), nullptr, nullptr, 0, GENERIC_ALL, nullptr))
        {
                if (m_desktop == nullptr || !SetThreadDesktop(m_desktop))
                        fail(L"cannot make a desktop for Dam");
        }

        // It is gone when this program and those that it started are.
        ~HiddenDesktop()
        {
                CloseDesktop(m_desktop);
        }

        HiddenDesktop(const HiddenDesktop&)            = delete;
        HiddenDesktop& operator=(const HiddenDesktop&) = delete;

        const std::wstring& name() const
        {
                return m_name;
        }

private:
        std::wstring m_name;
        HDESK m_desktop;
};

// The programs that this one starts, which end with it, however it ends.
class Job
{
public:
        Job()
                : m_job(CreateJobObjectW(nullptr, nullptr))
        {
                JOBOBJECT_EXTENDED_LIMIT_INFORMATION info = {};
                info.BasicLimitInformation.LimitFlags     = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
                SetInformationJobObject(m_job.handle, JobObjectExtendedLimitInformation, &info, sizeof(info));
        }

        PROCESS_INFORMATION start(const std::vector<std::wstring>& command, const std::wstring& folder, bool inherit)
        {
                std::wstring line;
                for (const auto& word : command)
                        line += (line.empty() ? L"" : L" ") + quoted(word);

                STARTUPINFOW startup        = {};
                startup.cb                  = sizeof(startup);
                std::wstring desktop        = m_desktop.name();
                startup.lpDesktop           = &desktop[0];
                startup.dwFlags             = STARTF_USESHOWWINDOW;
                startup.wShowWindow         = SW_SHOWNOACTIVATE;
                PROCESS_INFORMATION process = {};
                if (!CreateProcessW(command.front().c_str(), &line[0], nullptr, nullptr, inherit, CREATE_SUSPENDED, nullptr, folder.empty() ? nullptr : folder.c_str(), &startup, &process))
                        fail(L"cannot start " + command.front());
                AssignProcessToJobObject(m_job.handle, process.hProcess);
                ResumeThread(process.hThread);
                CloseHandle(process.hThread);
                return process;
        }

        bool has(HWND window) const
        {
                DWORD id = 0;
                GetWindowThreadProcessId(window, &id);
                const CloseHandleOf process(OpenProcess(PROCESS_QUERY_INFORMATION, FALSE, id));
                BOOL result = FALSE;
                return process.handle != nullptr && IsProcessInJob(process.handle, m_job.handle, &result) && result;
        }

private:
        HiddenDesktop m_desktop;
        CloseHandleOf m_job;
};

std::wstring textOf(HWND window)
{
        // Not GetWindowText, which doesn't read the controls of other programs
        wchar_t text[500] = {};
        DWORD_PTR size    = 0;
        SendMessageTimeoutW(window, WM_GETTEXT, 499, LPARAM(text), SMTO_ABORTIFHUNG, 1000, &size);
        return text;
}

std::wstring classOf(HWND window)
{
        wchar_t name[100] = {};
        GetClassNameW(window, name, 100);
        return name;
}

BOOL CALLBACK collect(HWND window, LPARAM list)
{
        reinterpret_cast<std::vector<HWND>*>(list)->push_back(window);
        return TRUE;
}

std::vector<HWND> childrenOf(HWND window)
{
        std::vector<HWND> children;
        EnumChildWindows(window, collect, LPARAM(&children));
        return children;
}

std::vector<HWND> windowsOf(const Job& job)
{
        std::vector<HWND> all;
        EnumWindows(collect, LPARAM(&all));

        std::vector<HWND> result;
        for (HWND window : all) {
                if (IsWindowVisible(window) && job.has(window))
                        result.push_back(window);
        }
        return result;
}

// What a message box says
std::wstring messageOf(HWND dialog)
{
        std::wstring message;
        for (HWND child : childrenOf(dialog)) {
                if (classOf(child) == L"Static")
                        message += textOf(child);
        }
        return message;
}

// Dam reads its port from its settings, which the user finds back as they were.
class OwnPort
{
public:
        explicit OwnPort(unsigned short port)
                : m_mutex(CreateMutexW(nullptr, FALSE, L"Local\\cutechess_dam22_bridge"))
        {
                // One at a time, as all Dams have the same settings
                WaitForSingleObject(m_mutex.handle, INFINITE);
                if (RegCreateKeyExW(HKEY_CURRENT_USER, s_settings, 0, nullptr, 0, KEY_READ | KEY_WRITE, nullptr, &m_key, nullptr) != ERROR_SUCCESS)
                        fail(L"cannot change the settings of Dam");

                wchar_t text[100] = {};
                DWORD size        = sizeof(text) - sizeof(wchar_t);
                if (RegQueryValueExW(m_key, s_protocol, nullptr, nullptr, LPBYTE(text), &size) == ERROR_SUCCESS)
                        m_old = text;

                // Whether the protocol is an old one, the number of a
                // serial port, 1 for that and 2 for TCP/IP, and its port
                write(L"0 1 2 " + std::to_wstring(unsigned{port}));
        }

        ~OwnPort()
        {
                if (m_old)
                        write(*m_old);
                else
                        RegDeleteValueW(m_key, s_protocol);
                RegCloseKey(m_key);
                ReleaseMutex(m_mutex.handle);
        }

        OwnPort(const OwnPort&)            = delete;
        OwnPort& operator=(const OwnPort&) = delete;

private:
        void write(const std::wstring& value)
        {
                RegSetValueExW(m_key, s_protocol, 0, REG_SZ, reinterpret_cast<const BYTE*>(value.c_str()), DWORD((value.size() + 1) * sizeof(wchar_t)));
        }

        CloseHandleOf m_mutex;
        HKEY m_key = nullptr;
        std::optional<std::wstring> m_old;
};

class Network
{
public:
        Network()
        {
                WSADATA data;
                if (WSAStartup(MAKEWORD(2, 2), &data) != 0)
                        throw std::runtime_error("Windows has no network");
        }

        ~Network()
        {
                WSACleanup();
        }

        // Port 0 is any that is free. Returns the port, or 0 if it is taken.
        static unsigned short bind(unsigned short port)
        {
                const SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
                const BOOL yes = TRUE;
                setsockopt(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, reinterpret_cast<const char*>(&yes), sizeof(yes));
                sockaddr_in address = {};
                address.sin_family  = AF_INET;
                address.sin_port    = htons(port);
                int size            = sizeof(address);
                const bool ok       = ::bind(s, reinterpret_cast<sockaddr*>(&address), size) == 0 && getsockname(s, reinterpret_cast<sockaddr*>(&address), &size) == 0;
                closesocket(s);
                return ok ? ntohs(address.sin_port) : 0;
        }
};

// Answers the dialogs of Dam, as they appear.
class Dam
{
public:
        explicit Dam(const std::wstring& program)
                : m_port(Network::bind(0))
        {
                const OwnPort settings(m_port);
                const std::wstring folder = program.substr(0, program.find_last_of(L"\\/") + 1);
                m_process                 = m_job.start({program}, folder, false);
                s_dam                     = this;
                m_hook                    = SetWinEventHook(EVENT_OBJECT_SHOW, EVENT_OBJECT_SHOW, nullptr, onShow, m_process.dwProcessId, 0, WINEVENT_OUTOFCONTEXT);

                const ULONGLONG end = GetTickCount64() + s_startTimeout;
                bool isWaiting      = false;
                while (!isWaiting || Network::bind(m_port) != 0) {
                        if (!m_message.empty())
                                fail(L"Dam says: " + m_message);
                        if (GetTickCount64() > end)
                                fail(L"Dam does not wait for a connection");
                        if (!wait(50, {m_process.hProcess}))
                                fail(L"Dam has stopped");
                        if (!isWaiting && m_window != nullptr)
                                isWaiting = PostMessageW(m_window, WM_COMMAND, WaitForConnection, 0);
                }
        }

        ~Dam()
        {
                UnhookWinEvent(m_hook);
                s_dam = nullptr;
                // Not by closing its window: it would save its settings.
                TerminateProcess(m_process.hProcess, 0);
                CloseHandle(m_process.hProcess);
        }

        Dam(const Dam&)            = delete;
        Dam& operator=(const Dam&) = delete;

        int play(const std::wstring& bridge, const std::vector<std::wstring>& options)
        {
                std::vector<std::wstring> command = {bridge, L"localhost", std::to_wstring(unsigned{m_port})};
                command.insert(command.end(), options.begin(), options.end());
                const PROCESS_INFORMATION process = m_job.start(command, std::wstring(), true);
                const CloseHandleOf closer(process.hProcess);
                while (wait(INFINITE, {process.hProcess, m_process.hProcess})) {
                }
                DWORD code = 1;
                GetExitCodeProcess(process.hProcess, &code);
                return code == STILL_ACTIVE ? 1 : int(code);
        }

private:
        // Returns false when one of the processes has ended.
        static bool wait(DWORD milliseconds, const std::vector<HANDLE>& processes)
        {
                const DWORD count  = DWORD(processes.size());
                const DWORD result = MsgWaitForMultipleObjects(count, processes.data(), FALSE, milliseconds, QS_ALLINPUT);
                MSG message;
                while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
                        DispatchMessageW(&message);
                return result >= WAIT_OBJECT_0 + count;
        }

        static void CALLBACK onShow(HWINEVENTHOOK, DWORD, HWND window, LONG object, LONG, DWORD, DWORD)
        {
                if (s_dam != nullptr && object == OBJID_WINDOW && window != nullptr)
                        s_dam->answer(window);
        }

        void answer(HWND window)
        {
                const std::wstring name = classOf(window);
                if (name == L"Dam")
                        m_window = window;
                if (name != L"#32770")
                        return;

                if (GetDlgItem(window, Moves) != nullptr && GetDlgItem(window, Minutes) != nullptr) {
                        // It asks for a game, and has a human play it
                        // unless it is told otherwise.
                        PostMessageW(m_window, WM_COMMAND, PlayerComputer, 0);
                        PostMessageW(GetDlgItem(window, Accept), BM_CLICK, 0, 0);
                        return;
                }
                // At its very first start it introduces itself.
                if (GetDlgItem(window, Version) == nullptr) {
                        m_message = messageOf(window);
                        std::fprintf(stderr, "Dam says: %s\n", utf8(m_message).c_str());
                }
                PostMessageW(GetDlgItem(window, IDOK), BM_CLICK, 0, 0);
        }

        static Dam* s_dam;
        Job m_job;
        unsigned short m_port;
        PROCESS_INFORMATION m_process = {};
        HWINEVENTHOOK m_hook          = nullptr;
        HWND m_window                 = nullptr;
        std::wstring m_message;
};

Dam* Dam::s_dam = nullptr;

void install(const std::wstring& setup, const std::wstring& folder)
{
        // It is from before Windows asked for the rights of an administrator,
        // which it doesn't need for a folder of the user's own.
        SetEnvironmentVariableW(L"__COMPAT_LAYER", L"RunAsInvoker");
        Job job;
        const PROCESS_INFORMATION process = job.start({setup, L"/SP-", L"/DIR=" + folder}, std::wstring(), false);
        const CloseHandleOf closer(process.hProcess);

        const ULONGLONG end = GetTickCount64() + s_installTimeout;
        std::pair<HWND, std::wstring> last;
        // It ends after the program that it unpacks and runs.
        while (WaitForSingleObject(process.hProcess, 100) == WAIT_TIMEOUT) {
                if (GetTickCount64() > end)
                        fail(L"the setup program of Dam does not go on");
                for (HWND window : windowsOf(job)) {
                        const std::pair<HWND, std::wstring> page(window, textOf(window));
                        // The only question is whether to use a folder that exists.
                        if (HWND yes = classOf(window) == L"#32770" ? GetDlgItem(window, IDYES) : nullptr) {
                                PostMessageW(yes, BM_CLICK, 0, 0);
                                continue;
                        }
                        if (classOf(window) == L"#32770")
                                fail(L"the setup program of Dam says: " + messageOf(window));
                        if (classOf(window) != L"TWizardForm" || page == last)
                                continue;
                        for (HWND button : childrenOf(window)) {
                                const std::wstring text = textOf(button);
                                if (IsWindowVisible(button) && IsWindowEnabled(button) && (text == L"&Next >" || text == L"&Install" || text == L"&Finish")) {
                                        PostMessageW(button, BM_CLICK, 0, 0);
                                        last = page;
                                }
                        }
                }
        }
}

} // anonymous namespace

int wmain(int argc, wchar_t* argv[])
{
        const std::vector<std::wstring> arguments(argv + 1, argv + argc);
        const bool isInstall = !arguments.empty() && arguments[0] == L"-install";
        if (isInstall ? arguments.size() != 3 : arguments.empty()) {
                std::fprintf(stderr, "usage: dam-v2.2_to_hub_bridge DAM.EXE [OPTION]...\n"
                                     "       dam-v2.2_to_hub_bridge -install SETUP.EXE FOLDER\n");
                return 1;
        }
        try {
                if (isInstall) {
                        install(arguments[1], arguments[2]);
                        return 0;
                }
                std::wstring bridge(32768, L'\0');
                bridge.resize(GetModuleFileNameW(nullptr, bridge.data(), DWORD(bridge.size())));
                bridge = bridge.substr(0, bridge.find_last_of(L"\\/") + 1) + L"dxp_to_hub_bridge.exe";

                const Network network;
                Dam dam(arguments[0]);
                return dam.play(bridge, {arguments.begin() + 1, arguments.end()});
        } catch (const std::exception& e) {
                // In the words of Hub, for the one that started this
                if (!isInstall)
                        std::printf("error message=\"%s\"\n", e.what());
                std::fprintf(stderr, "%s\n", e.what());
                return 1;
        }
}
