cmake_minimum_required(VERSION 3.31)
project(SeaBattle)

set(CMAKE_CXX_STANDARD 23)

add_executable(SeaBattle main.cpp
        GameTypes.h
        GameTypes.cpp
        Ship.cpp
        Ship.h
        Board.cpp
        Board.h
        FleetPlacement.cpp
        FleetPlacement.h
        Player.cpp
        Player.h
        HumanPlayer.cpp
        HumanPlayer.h
        Game.cpp
        Game.h
        ComputerPlayer.cpp
        ComputerPlayer.h
        visual_main.cpp)

include(CTest)
if(BUILD_TESTING)
    add_executable(SeaBattleAuditTests
            tests/audit_tests.cpp
            GameTypes.cpp Ship.cpp Board.cpp FleetPlacement.cpp
            Player.cpp HumanPlayer.cpp Game.cpp ComputerPlayer.cpp)
    target_include_directories(SeaBattleAuditTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    foreach(scenario IN ITEMS
            coordinates bounds ship placement composition shots invalid_shots victory
            copy_player human_input human_eof random_fleet game_script game_sunk_turn
            game_second_wins game_choose_error bot_unique bot_sunk bot_knowledge integration
            placement_after_shots manual_placement generation_exhaustion)
        add_test(NAME audit.${scenario} COMMAND SeaBattleAuditTests ${scenario})
        set_tests_properties(audit.${scenario} PROPERTIES TIMEOUT 30 SKIP_RETURN_CODE 77)
    endforeach()
endif()
