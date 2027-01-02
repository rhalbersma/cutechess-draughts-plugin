#          Copyright Rein Halbersma 2027.
# Distributed under the Boost Software License, Version 1.0.
#    (See accompanying file LICENSE_1_0.txt or copy at
#          http://www.boost.org/LICENSE_1_0.txt)

# The warning flags of the library and its tests, which are built only when cutechess-draughts-extension is the top-level project.
add_library(cutechess_draughts_extension_warnings INTERFACE)
option(CUTECHESS_DRAUGHTS_EXTENSION_WARNINGS_AS_ERRORS "Treat warnings as errors in cutechess-draughts-extension" ${PROJECT_IS_TOP_LEVEL})

# clang-cl reports CXX_COMPILER_ID Clang but only understands its MSVC-style
# driver flags, not GNU-style ones like -pedantic-errors.
if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
    set(cutechess_draughts_extension_is_clang_cl ON)
else()
    set(cutechess_draughts_extension_is_clang_cl OFF)
endif()

set(cxx_compile_options_warnings
    $<$<CXX_COMPILER_ID:MSVC>:
        /W4
        /permissive-
    >
    $<$<CXX_COMPILER_ID:Clang>:
        -Weverything
        -Wno-unknown-warning-option         # forward compatibility for new Clang warnings
        -Wno-c++98-compat
        -Wno-c++98-compat-pedantic
        -Wno-c++20-extensions
        -Wno-covered-switch-default
        -Wno-padded
        -Wno-unsafe-buffer-usage
        -Wno-c2y-extensions                 # triggered by Boost.Test's use of __COUNTER__
        -Wno-disabled-macro-expansion       # triggered by Boost.Test
        -Wno-global-constructors            # triggered by Boost.Test
        -Wno-used-but-marked-unused         # triggered by Boost.Test
        -Wno-lifetime-safety-intra-tu-suggestions             # Clang 23 and 24-SVN; suggests [[clang::lifetimebound]], as in ludi-tree
        -Wno-lifetime-safety-intra-tu-constructor-suggestions # ditto, for the two functions that a bridge moves into itself
    >
    $<$<CXX_COMPILER_ID:GNU>:
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wshadow
        -Wsign-compare
        -Wsign-conversion
        -Wsign-promo
    >
    $<$<AND:$<OR:$<CXX_COMPILER_ID:Clang>,$<CXX_COMPILER_ID:GNU>>,$<NOT:$<BOOL:${cutechess_draughts_extension_is_clang_cl}>>>:
        -pedantic-errors
    >
)

target_compile_options(
    cutechess_draughts_extension_warnings INTERFACE
    ${cxx_compile_options_warnings}
    $<$<AND:$<BOOL:${CUTECHESS_DRAUGHTS_EXTENSION_WARNINGS_AS_ERRORS}>,$<CXX_COMPILER_ID:MSVC>>:/WX>
    $<$<AND:$<BOOL:${CUTECHESS_DRAUGHTS_EXTENSION_WARNINGS_AS_ERRORS}>,$<OR:$<CXX_COMPILER_ID:Clang>,$<CXX_COMPILER_ID:GNU>>>:-Werror>
    # Pre-empts MinGW's 32-byte aligned stores to a 16-byte aligned stack, which bite the
    # moment AVX is enabled. The assembler rewrites them unaligned, so 256-bit vectors
    # survive (rhalbersma/xstd-bits#54, GCC PR target/54412, binutils 2.38+).
    $<$<AND:$<CXX_COMPILER_ID:GNU>,$<PLATFORM_ID:Windows>>:-Wa$<COMMA>-muse-unaligned-vector-move>
)
