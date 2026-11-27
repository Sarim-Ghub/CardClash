# CardClash

A colourful multiplayer card game, inspired by UNO, made for a university **Data Structures** project.
Written in **C++17** with **Qt 6 Widgets**. Every piece of game data lives in hand-written
linked lists, stacks and queues (no `std::list` or `std::stack`), and the game can show those
structures live while you play.

![Game table](screenshots/18_lan_table_host.png)

## Features

- **Play Now**: you against two computer players (Easy or Normal).
- **Local Multiplayer**: 2 to 4 players on one computer. Cards are hidden between turns.
- **LAN multiplayer**: create a room on one PC and join it from others on the same Wi-Fi.
  The room is found automatically by its 6-letter code, or you can type the host's IP address.
  The host checks every move, other players only ever see their own cards, and a dropped
  player can reconnect.
- **Bluetooth page**: checks the adapter, scans for nearby PCs and tests a connection.
- **Real-table feel**: painted cards, a messy discard pile where older cards peek out,
  cards that spin through the air when thrown, a gold arrow that points at whoever's turn it is,
  and a "liquid glass" look on a colourful background.
- **Sound effects** for playing, drawing, CLASH, your turn and winning.
- **Match history**: every match is saved as JSON and can be watched again step by step.
- **Data Structure Inspector** and **Academic Sandbox**: see each list, stack and queue,
  and add, delete, search and update records yourself.

## Data structures

| Data structure | File | Used for |
|---|---|---|
| Singly linked list | `src/datastructures/SinglyLinkedList` | each player's hand |
| Doubly linked list | `src/datastructures/DoublyLinkedList` | move history and replay (forward and back) |
| Circular linked list | `src/datastructures/CircularLinkedList` | turn order, reverse direction |
| Stack | `src/datastructures/CardStack` | draw pile and discard pile |
| Queue | `src/datastructures/PlayerQueue` | players waiting to join a full LAN room |

## Screenshots

| Main menu | Slide-out history |
|---|---|
| ![Main menu](screenshots/01_main_menu.png) | ![History](screenshots/07b_game_table_history.png) |
| **LAN lobby** | **Data Structure Inspector** |
| ![Lobby](screenshots/16_lan_lobby_host.png) | ![Inspector](screenshots/09_inspector_match_tab1.png) |
| **Replay** | **Academic Sandbox** |
| ![Replay](screenshots/10_replay.png) | ![Sandbox](screenshots/13_sandbox_tab1.png) |

## Building on Windows (Qt 6.8.3, MinGW)

1. Install Qt 6.8.3 with the **MinGW 64-bit** kit and the **Qt Multimedia** module
   (Multimedia is optional; without it the game runs silently). Qt Bluetooth is optional too.
2. Open a terminal and put Qt's tools on the PATH:

   ```bat
   set PATH=C:\Qt\6.8.3\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;%PATH%
   ```

3. Configure, build and test:

   ```bat
   cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/mingw_64
   cmake --build build
   cd build && ctest --output-on-failure
   ```

4. Run `build\CardClash.exe`.

You can also open `CMakeLists.txt` in **Qt Creator** and press Run.

### Linux

```bash
sudo apt install qt6-base-dev qt6-multimedia-dev cmake g++
cmake -S . -B build && cmake --build build && (cd build && ctest)
```

### Only the data structures and tests (no Qt needed)

```bash
cmake -S . -B build -DCARDCLASH_BUILD_GUI=OFF
cmake --build build && (cd build && ctest --output-on-failure)
```

## Sharing the game (portable zip)

Other people do not need Qt. Make a folder with everything the game needs:

```bat
mkdir CardClash_Portable
copy build\CardClash.exe CardClash_Portable\
windeployqt --release --compiler-runtime --no-translations CardClash_Portable\CardClash.exe
```

Zip that folder and send it. The other person unzips it and double-clicks `CardClash.exe`.
If Windows SmartScreen says "Windows protected your PC", click **More info** and then **Run anyway**.

## Playing together

### Over LAN / Wi-Fi

1. Both PCs must be on the **same Wi-Fi** (a phone hotspot works too).
2. The host clicks **Create Room**. When Windows Firewall asks, tick **Private networks** and click **Allow**.
3. The host tells the others the **room code** (or the IP address shown, port 45454).
4. The others click **Join Room** and type the code, then press **I'm Ready**.
5. The host can add computer players and presses **Start Match**. Up to 4 players sit at the table;
   extra players wait in the queue.

University and public Wi-Fi networks often block PCs from talking to each other. Use a phone hotspot there.

### Bluetooth

The Bluetooth page checks that both PCs have Bluetooth, scans for nearby devices and tests a
connection (one PC clicks **Wait for connection**, the other **Scan** and then **Connect**).
The match itself is always played over LAN / Wi-Fi.

## Tests

`ctest` runs 8 test programs with no window: the five data structures, the game engine
(including 200 random full matches), the computer players, the controller and a real LAN match
on localhost (privacy, reconnect, illegal moves).

## Project layout

```
src/datastructures  linked lists, stack, queue
src/models          Card, Player
src/engine          rules, deck, game engine, computer players
src/controllers     GameController (turns, timer, saving, LAN)
src/network         LAN host/client, room discovery, Bluetooth
src/ui              every screen, card painting, animations
tests/              test programs
resources/          icons and sounds
docs/WORKFLOW.md    phase plan and game rules
PROJECT_STATUS.md   what is done, verified tests, known limitations
```
