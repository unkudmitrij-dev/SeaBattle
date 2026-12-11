cmake_minimum_required(VERSION 3.31)
project(SeaBattle)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Оба режима и тесты используют одни и те же правила.
add_library(GameCore GameTypes.cpp Ship.cpp Board.cpp FleetPlacement.cpp
        Player.cpp HumanPlayer.cpp ComputerPlayer.cpp Game.cpp FleetVisuals.cpp)
target_include_directories(GameCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(SeaBattle main.cpp)
target_link_libraries(SeaBattle PRIVATE GameCore)

include(CTest)
if(BUILD_TESTING)
    add_executable(SeaBattleAuditTests tests/audit_tests.cpp)
    target_link_libraries(SeaBattleAuditTests PRIVATE GameCore)
    foreach(scenario IN ITEMS
            coordinates bounds ship placement composition shots invalid_shots victory
            copy_player human_input human_eof random_fleet game_script game_sunk_turn
            game_second_wins game_choose_error bot_unique bot_sunk bot_knowledge integration
            placement_after_shots manual_placement generation_exhaustion)
        add_test(NAME audit.${scenario} COMMAND SeaBattleAuditTests ${scenario})
        set_tests_properties(audit.${scenario} PROPERTIES TIMEOUT 30)
    endforeach()
    set_tests_properties(audit.manual_placement PROPERTIES
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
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

# В едином файле сборки FreeType на macOS конфликтуют имена из разных модулей.
if(APPLE AND TARGET freetype)
    set_target_properties(freetype PROPERTIES UNITY_BUILD OFF)
endif()

add_library(GameViews BoardView.cpp ShipResources.cpp)
target_link_libraries(GameViews PUBLIC GameCore SFML::Graphics)
add_executable(SeaBattleVisual visual_main.cpp GameWindow.cpp)
target_link_libraries(SeaBattleVisual PRIVATE GameViews)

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
    add_executable(SeaBattleVisualDataTests tests/visual_data_tests.cpp)
    target_link_libraries(SeaBattleVisualDataTests PRIVATE GameCore)
    add_test(NAME visual.fleet_data COMMAND SeaBattleVisualDataTests)
    set_tests_properties(visual.fleet_data PROPERTIES TIMEOUT 30)

    add_executable(SeaBattleGameStepTests tests/game_step_tests.cpp)
    target_link_libraries(SeaBattleGameStepTests PRIVATE GameCore)
    add_test(NAME game.steps COMMAND SeaBattleGameStepTests)
    set_tests_properties(game.steps PROPERTIES TIMEOUT 30)

    add_executable(SeaBattleVisualGameTests tests/visual_game_tests.cpp)
    target_link_libraries(SeaBattleVisualGameTests PRIVATE GameViews)
    add_test(NAME visual.game COMMAND SeaBattleVisualGameTests ${CMAKE_CURRENT_SOURCE_DIR}/assets)
    set_tests_properties(visual.game PROPERTIES TIMEOUT 30 LABELS graphics)
endif()
