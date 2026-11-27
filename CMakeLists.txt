cmake_minimum_required(VERSION 3.16)

project(CardClash VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(CARDCLASH_BUILD_GUI   "Build the Qt desktop application" ON)
option(CARDCLASH_BUILD_TESTS "Build the unit tests"             ON)
option(CARDCLASH_SANITIZE    "Build with AddressSanitizer (memory checks, GCC/Clang only)" OFF)

if(CARDCLASH_SANITIZE AND NOT MSVC)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# Core library: custom data structures + models (+ engine in Phase 2).
# Plain C++ with no Qt dependency, so it can be tested on its own.
# ---------------------------------------------------------------------------
add_library(cardclash_core STATIC
    src/models/Card.cpp
    src/datastructures/SinglyLinkedList.cpp
    src/datastructures/DoublyLinkedList.cpp
    src/datastructures/CircularLinkedList.cpp
    src/datastructures/CardStack.cpp
    src/datastructures/PlayerQueue.cpp
    src/engine/DeckManager.cpp
    src/engine/RuleValidator.cpp
    src/engine/GameEngine.cpp
    src/engine/SampleMatch.cpp
    src/engine/ComputerPlayer.cpp
)
target_include_directories(cardclash_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

# ---------------------------------------------------------------------------
# Unit tests (run with: ctest --output-on-failure)
# ---------------------------------------------------------------------------
if(CARDCLASH_BUILD_TESTS)
    enable_testing()
    set(CARDCLASH_TESTS
        test_singly_linked_list
        test_doubly_linked_list
        test_circular_linked_list
        test_stack_queue
        test_game_engine
        test_computer_player
    )
    foreach(test_name ${CARDCLASH_TESTS})
        add_executable(${test_name} tests/${test_name}.cpp)
        target_link_libraries(${test_name} PRIVATE cardclash_core)
        add_test(NAME ${test_name} COMMAND ${test_name})
    endforeach()
endif()

# ---------------------------------------------------------------------------
# Qt GUI application
# ---------------------------------------------------------------------------
if(CARDCLASH_BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS Widgets Network)
    find_package(Qt6 QUIET COMPONENTS Bluetooth)   # optional, checked in Phase 6
    find_package(Qt6 QUIET COMPONENTS Multimedia)  # optional, sound effects

    set(CMAKE_AUTOMOC ON)

    # Controller + LAN layer: needs Qt Core and Qt Network, but no window,
    # so it can be tested from the command line.
    add_library(cardclash_controller STATIC
        src/utils/Settings.cpp
        src/utils/MatchHistoryStore.cpp
        src/network/Protocol.cpp
        src/network/NetworkHost.cpp
        src/network/NetworkClient.cpp
        src/network/RoomDiscovery.cpp
        src/controllers/GameController.cpp
    )
    set_target_properties(cardclash_controller PROPERTIES AUTOMOC ON)
    target_link_libraries(cardclash_controller PUBLIC cardclash_core Qt6::Core Qt6::Network)

    if(CARDCLASH_BUILD_TESTS)
        add_executable(test_game_controller tests/test_game_controller.cpp)
        target_link_libraries(test_game_controller PRIVATE cardclash_controller)
        add_test(NAME test_game_controller COMMAND test_game_controller)
        add_executable(test_network tests/test_network.cpp)
        target_link_libraries(test_network PRIVATE cardclash_controller)
        add_test(NAME test_network COMMAND test_network)
    endif()

    qt_add_executable(CardClash
        src/main.cpp
        src/ui/Theme.cpp
        src/ui/CardWidget.cpp
        src/ui/ColorPickerDialog.cpp
        src/ui/MainMenuPage.cpp
        src/ui/SetupPage.cpp
        src/ui/SettingsPage.cpp
        src/ui/HowToPlayPage.cpp
        src/ui/GameTablePage.cpp
        src/ui/HandoverPage.cpp
        src/ui/ResultsPage.cpp
        src/ui/MainWindow.cpp
        src/ui/AppBackground.cpp
        src/ui/StructureCanvas.cpp
        src/ui/StructureVisuals.cpp
        src/ui/DataStructureInspector.cpp
        src/ui/SandboxWindow.cpp
        src/ui/ReplayDialog.cpp
        src/ui/MatchHistoryPage.cpp
        src/ui/LanPage.cpp
        src/ui/LobbyPage.cpp
        src/ui/BluetoothPage.cpp
        src/ui/SoundPlayer.cpp
        src/network/BluetoothManager.cpp
    )
    # Small images used by the stylesheet (spin box arrows)
    qt_add_resources(CardClash "ui_images"
        PREFIX "/"
        BASE resources
        FILES resources/icons/arrow_up.png resources/icons/arrow_down.png resources/icons/cardclash_256.png
              resources/sounds/card_play.wav resources/sounds/card_draw.wav resources/sounds/clash.wav
              resources/sounds/win.wav resources/sounds/your_turn.wav
    )
    target_link_libraries(CardClash PRIVATE cardclash_controller Qt6::Widgets Qt6::Network)

    if(Qt6Multimedia_FOUND)
        target_link_libraries(CardClash PRIVATE Qt6::Multimedia)
        target_compile_definitions(CardClash PRIVATE CARDCLASH_HAS_SOUND=1)
    else()
        message(STATUS "Qt Multimedia not found: CardClash will build without sound effects")
    endif()

    if(Qt6Bluetooth_FOUND)
        target_link_libraries(CardClash PRIVATE Qt6::Bluetooth)
        target_compile_definitions(CardClash PRIVATE CARDCLASH_HAS_BLUETOOTH=1)
    endif()

    set_target_properties(CardClash PROPERTIES
        WIN32_EXECUTABLE ON      # no console window on Windows
    )
    # The .exe icon (Explorer, desktop shortcut). Same three-card logo as the main menu.
    if(WIN32)
        target_sources(CardClash PRIVATE resources/cardclash.rc)
    endif()
endif()
