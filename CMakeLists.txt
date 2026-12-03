cmake_minimum_required(VERSION 3.31)
project(SeaBattle)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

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
        ComputerPlayer.h)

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

include(FetchContent)

# Пока подключаем графику, без звука и сети.
set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
        SFML
        GIT_REPOSITORY https://github.com/SFML/SFML.git
        GIT_TAG 3.1.0
        GIT_SHALLOW ON
        PATCH_COMMAND ${CMAKE_COMMAND}
            -DSFML_SOURCE_DIR=<SOURCE_DIR>
            -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/EnableSfmlRetina.cmake
        EXCLUDE_FROM_ALL
        SYSTEM
)

FetchContent_MakeAvailable(SFML)

# Графика использует настоящие Board и FleetPlacement.
add_executable(SeaBattleVisual
        visual_main.cpp GameWindow.cpp GameWindow.h
        BoardView.cpp BoardView.h FleetVisuals.cpp FleetVisuals.h
        ShipResources.cpp ShipResources.h
        Board.cpp Ship.cpp GameTypes.cpp FleetPlacement.cpp
        Game.cpp Player.cpp HumanPlayer.cpp ComputerPlayer.cpp)

target_compile_features(SeaBattleVisual PRIVATE cxx_std_17)
target_link_libraries(SeaBattleVisual PRIVATE SFML::Graphics)

if(APPLE)
    set_target_properties(SeaBattleVisual PROPERTIES
            MACOSX_BUNDLE TRUE
            MACOSX_BUNDLE_GUI_IDENTIFIER "local.seabattle.visual"
            MACOSX_BUNDLE_BUNDLE_NAME "SeaBattleVisual")
endif()

add_custom_command(TARGET SeaBattleVisual POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:SeaBattleVisual>/assets"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/fleet.txt"
        "$<TARGET_FILE_DIR:SeaBattleVisual>/fleet.txt"
        VERBATIM)

if(BUILD_TESTING)
    add_executable(SeaBattleVisualDataTests
            tests/visual_data_tests.cpp FleetVisuals.cpp
            Board.cpp Ship.cpp GameTypes.cpp FleetPlacement.cpp)
    target_include_directories(SeaBattleVisualDataTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME visual.fleet_data COMMAND SeaBattleVisualDataTests)
    set_tests_properties(visual.fleet_data PROPERTIES TIMEOUT 30)

    add_executable(SeaBattleGameStepTests
            tests/game_step_tests.cpp Game.cpp Player.cpp HumanPlayer.cpp ComputerPlayer.cpp
            Board.cpp Ship.cpp GameTypes.cpp FleetPlacement.cpp FleetVisuals.cpp)
    target_include_directories(SeaBattleGameStepTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME game.steps COMMAND SeaBattleGameStepTests)
    set_tests_properties(game.steps PROPERTIES TIMEOUT 30)

    add_executable(SeaBattleVisualGameTests
            tests/visual_game_tests.cpp Game.cpp Player.cpp HumanPlayer.cpp ComputerPlayer.cpp
            BoardView.cpp ShipResources.cpp FleetVisuals.cpp Board.cpp Ship.cpp GameTypes.cpp)
    target_include_directories(SeaBattleVisualGameTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(SeaBattleVisualGameTests PRIVATE SFML::Graphics)
    add_test(NAME visual.game COMMAND SeaBattleVisualGameTests ${CMAKE_CURRENT_SOURCE_DIR}/assets)
    set_tests_properties(visual.game PROPERTIES TIMEOUT 30 LABELS graphics)
endif()
