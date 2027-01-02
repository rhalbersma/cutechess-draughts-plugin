#          Copyright Rein Halbersma 2027.
# Distributed under the Boost Software License, Version 1.0.
#    (See accompanying file LICENSE_1_0.txt or copy at
#          http://www.boost.org/LICENSE_1_0.txt)

cmake_minimum_required(VERSION 4.2)
project(
    cutechess-draughts-extension
    VERSION 0.1.0
    DESCRIPTION "Draughts for Cute Chess"
    HOMEPAGE_URL https://github.com/rhalbersma/cutechess-draughts-extension
    LANGUAGES CXX
)

# Keep every target created by this project in the strictly conforming C++ dialect.
set(CMAKE_CXX_EXTENSIONS OFF)

# For a release, so that the programs run on a machine without the compiler's runtime. Not the default, as the sanitizers
# cannot do it.
option(CUTECHESS_DRAUGHTS_EXTENSION_STATIC_RUNTIME "Link the C++ runtime into the programs" OFF)
if(CUTECHESS_DRAUGHTS_EXTENSION_STATIC_RUNTIME)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# The bridge, the tests and the engines of the tests are in one folder, as the bridges are in a release.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/bin)

# The referee, as a library for the bridge and as a program for Cute Chess.
set(LUDI_DREF_SHARED OFF)
set(LUDI_DREF_PROGRAM ON)
set(LUDI_DREF_STATIC_RUNTIME ${CUTECHESS_DRAUGHTS_EXTENSION_STATIC_RUNTIME})
if(MINGW)
    add_compile_options(-Wa,-mbig-obj) # the referee without optimization has more sections than an object file usually can
endif()
include(FetchContent)
FetchContent_Declare(
    ludi-dref
    GIT_REPOSITORY https://github.com/rhalbersma/ludi-dref.git
    GIT_TAG f21ab849cb855afcc0d8386f5e5256e194e0935e
    SYSTEM
)
FetchContent_MakeAvailable(ludi-dref)

include(CTest)
include(cmake/${PROJECT_NAME}Warnings.cmake)

find_package(Threads REQUIRED)
add_library(cutechess_draughts_extension_protocols INTERFACE)
target_compile_features(cutechess_draughts_extension_protocols INTERFACE cxx_std_23)
target_include_directories(cutechess_draughts_extension_protocols INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/protocols)
target_link_libraries(
    cutechess_draughts_extension_protocols INTERFACE
    ludi::dref
    ludi::dctl
    Threads::Threads
)

add_executable(hub_to_uci_bridge protocols/hub_to_uci_bridge.cpp)
target_link_libraries(hub_to_uci_bridge PRIVATE cutechess_draughts_extension_protocols cutechess_draughts_extension_warnings)
if(CUTECHESS_DRAUGHTS_EXTENSION_STATIC_RUNTIME AND NOT MSVC AND NOT APPLE)
    target_link_options(hub_to_uci_bridge PRIVATE -static-libgcc -static-libstdc++ $<$<PLATFORM_ID:Windows>:-static>)
endif()

if(WIN32)
    add_executable(dam-v2.2_to_hub_bridge protocols/dam-v2.2_to_hub_bridge.cpp)
    target_compile_features(dam-v2.2_to_hub_bridge PRIVATE cxx_std_23)
    target_link_libraries(dam-v2.2_to_hub_bridge PRIVATE cutechess_draughts_extension_warnings ws2_32 user32 advapi32)
    if(MINGW)
        target_link_options(dam-v2.2_to_hub_bridge PRIVATE -municode)
    endif()
    if(CUTECHESS_DRAUGHTS_EXTENSION_STATIC_RUNTIME AND MINGW)
        target_link_options(dam-v2.2_to_hub_bridge PRIVATE -static)
    endif()
endif()

if(BUILD_TESTING)
    add_subdirectory(test)
endif()
