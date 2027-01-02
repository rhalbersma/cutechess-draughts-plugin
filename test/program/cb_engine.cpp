//          Copyright Rein Halbersma 2027.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifdef _WIN32
#define CB_EXPORT extern "C" __declspec(dllexport)
#define CB_CALL __stdcall
#else
#define CB_EXPORT extern "C"
#define CB_CALL
#endif

// An engine for CheckerBoard that plays 11-15, with no more than the one function that such an engine must have. It tells its move
// by what it leaves on the board.
CB_EXPORT auto CB_CALL getmove(int (*board)[8], int color, double seconds, char* text, int const* play_now, int info, int more_info, void* move) -> int;

CB_EXPORT auto CB_CALL getmove(int (*board)[8], int /* color */, double /* seconds */, char* /* text */, int const* /* play_now */, int /* info */, int /* more_info */, void* /* move */) -> int
{
        constexpr auto black_man = 2 + 4;
        constexpr auto unknown   = 3; // the result
        board[2][2]              = 0;
        board[3][3]              = black_man;
        return unknown;
}
