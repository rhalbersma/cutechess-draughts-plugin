cmake_minimum_required(VERSION 4.2)
project(
    cutechess-draughts-plugin
    VERSION 0.1.0
    DESCRIPTION "Draughts for Cute Chess"
    HOMEPAGE_URL https://github.com/rhalbersma/cutechess-draughts-plugin
    LANGUAGES CXX
)

# The programs are for a computer without the compiler's runtime.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(LUDI_DREF_SHARED OFF)
set(LUDI_DREF_PROGRAM ON)
set(LUDI_DREF_STATIC_RUNTIME ON)

include(FetchContent)
FetchContent_Declare(
    ludi-dref
    GIT_REPOSITORY https://github.com/rhalbersma/ludi-dref.git
    GIT_TAG f1454e5c1340e72d0940e8f4dacf98fd026551d8
    SYSTEM
)
FetchContent_MakeAvailable(ludi-dref)

find_package(Threads REQUIRED)
add_executable(hub_to_uci_bridge protocols/hub_to_uci_bridge.cpp)
set_target_properties(hub_to_uci_bridge PROPERTIES CXX_EXTENSIONS OFF)
target_link_libraries(hub_to_uci_bridge PRIVATE ludi::dref ludi::dctl Threads::Threads)
if(NOT MSVC AND NOT APPLE)
    target_link_options(hub_to_uci_bridge PRIVATE -static-libgcc -static-libstdc++)
endif()

if(WIN32)
    add_executable(dam-v2.2_to_hub_bridge protocols/dam-v2.2_to_hub_bridge.cpp)
    target_compile_features(dam-v2.2_to_hub_bridge PRIVATE cxx_std_17)
    target_link_libraries(dam-v2.2_to_hub_bridge PRIVATE ws2_32 user32 advapi32)
endif()
