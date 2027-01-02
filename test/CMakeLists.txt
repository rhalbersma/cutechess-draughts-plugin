#          Copyright Rein Halbersma 2027.
# Distributed under the Boost Software License, Version 1.0.
#    (See accompanying file LICENSE_1_0.txt or copy at
#          http://www.boost.org/LICENSE_1_0.txt)

if(NOT DEFINED Boost_USE_STATIC_LIBS)
    set(Boost_USE_STATIC_LIBS ON)
endif()
find_package(
    Boost CONFIG REQUIRED COMPONENTS
    unit_test_framework
)

add_library(cutechess_draughts_extension_test_options INTERFACE)
target_compile_definitions(
    cutechess_draughts_extension_test_options INTERFACE
    BOOST_CONFIG_SUPPRESS_OUTDATED_MESSAGE  # https://github.com/boostorg/config/issues/207
    BOOST_ALL_NO_LIB
    BOOST_TEST_MAIN
    # The programs that the tests start
    HUB_BRIDGE="$<TARGET_FILE:hub_to_uci_bridge>"
    CB_BRIDGE="$<TARGET_FILE:cb_to_uci_bridge>"
    DXP_BRIDGE="$<TARGET_FILE:dxp_to_uci_bridge>"
    ENGINE="$<TARGET_FILE:engine>"
    CB_ENGINE="$<TARGET_FILE:cb_engine>"
)
target_link_libraries(
    cutechess_draughts_extension_test_options INTERFACE
    cutechess_draughts_extension_protocols
    cutechess_draughts_extension_warnings
    Boost::unit_test_framework
)

# A Hub engine that plays the same move in every position.
add_executable(engine program/engine.cpp)
target_compile_features(engine PRIVATE cxx_std_23)
target_link_libraries(engine PRIVATE cutechess_draughts_extension_warnings)

# An engine for CheckerBoard that always starts with the same move.
add_library(cb_engine MODULE program/cb_engine.cpp)
target_compile_features(cb_engine PRIVATE cxx_std_23)
target_link_libraries(cb_engine PRIVATE cutechess_draughts_extension_warnings)

foreach(t bridge mailbox programs session)
    add_executable(test.${t} src/${t}.cpp)
    target_link_libraries(test.${t} PRIVATE cutechess_draughts_extension_test_options)
    add_dependencies(test.${t} hub_to_uci_bridge cb_to_uci_bridge dxp_to_uci_bridge engine cb_engine)
    add_test(NAME ${t} COMMAND test.${t} --log_level=test_suite)
    set_tests_properties(${t} PROPERTIES TIMEOUT 120)
endforeach()
