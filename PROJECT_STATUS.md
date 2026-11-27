# CardClash: Project Status

Last updated: 26 Nov 2026 · Current phase: **Phase 4 complete**, Phase 5 (LAN multiplayer) next.

## Implemented

| Area | Files | Status |
|---|---|---|
| Folder structure + CMake | `CMakeLists.txt` | Done. Core library is Qt-free; GUI target needs Qt 6 Widgets + Network; Bluetooth linked if found |
| Card / Player models | `src/models/` | Done |
| Singly linked list (hands) | `src/datastructures/SinglyLinkedList.*` | Done: insert begin/end/position, delete by id, search by id/colour/type, update, display, count, isEmpty, clear |
| Doubly linked list (history) | `src/datastructures/DoublyLinkedList.*` | Done: append, insert at beginning, delete (only when unlocked), search, update note, forward/backward traversal, replay cursor, lock for active match |
| Circular linked list (turns) | `src/datastructures/CircularLinkedList.*` | Done: add/remove/search/update/display, current, next, skip, reverse via predecessor, disconnect skipping, integrity check. Each node owns a hand list |
| Stack (draw/discard) | `src/datastructures/CardStack.*` | Done: push, pop, peek, isEmpty, size, clear, seeded Fisher-Yates shuffle |
| Queue (waiting players) | `src/datastructures/PlayerQueue.*` | Done: enqueue, dequeue, front, rear, isEmpty, size, remove by id |
| Operation tracking for Inspector | `OperationInfo.h` | Done: each structure stores its last operation, complexity, node id, success |
| DeckManager | `src/engine/DeckManager.*` | Done: 108-card deck into the draw stack, recycle discard pile (keeps top, resets wild colours, reshuffles) |
| RuleValidator | `src/engine/RuleValidator.*` | Done: colour / number / symbol matching, Wild Draw Four rule, stacking rule |
| GameEngine | `src/engine/GameEngine.*` | Done: setup validation, deal 7 via circular list, first-card rules, play/draw/pass, Skip, Reverse (2-player = Skip), Draw Two, Wild, Wild Draw Four, optional stacking, CLASH + 2-card penalty, out-of-turn / duplicate / invalid move rejection, winner + scoring, stats, rematch, disconnect/reconnect/leave, history with state snapshots, replay cursor, scenario start for demos |
| Sample match | `src/engine/SampleMatch.*` | Done: Ali, Sara, Hamza, Zoya with seed 2026 always plays the same game (Zoya wins in 32 turns) |
| Settings (JSON) | `src/utils/Settings.*` | Done: profile name, sound on/volume, animations, reduced motion, turn timer, stacking, playable hints, full screen. Saved to AppData/CardClash/settings.json; broken file falls back to defaults |
| GameController | `src/controllers/GameController.*` | Done: signals/slots bridge, GUI only reads engine via const reference; turn timer (auto draw + pass on timeout), computer players, hot-seat handover, pause, restart, rematch |
| GUI screens | `src/ui/` | Done: main menu with logo, Play Now (you vs 2 computer players), Local Multiplayer setup (2-4 seats, human/computer, validation), How to Play, Settings, game table, handover screen, wild colour picker, pause menu, results screen |
| Game table | `src/ui/GameTablePage.*` | Done: custom-painted cards, hover lift + selection, unplayable cards dimmed, double-click to play, draw pile click, discard pile, active colour, direction, current player, turn timer, CLASH button, notifications, history panel (reads the doubly linked list), opponents arranged by player count, opponent hands never shown |
| Data Structure Inspector | `src/ui/DataStructureInspector.*`, `StructureCanvas.*`, `StructureVisuals.*` | Done: draws the REAL nodes by walking the read-only pointers: hand (SLL with head/tail), history (DLL with prev/next arrows, head/tail/cursor), players (CLL drawn as a circle with tail->head arrow, current pointer, direction), draw/discard stacks (top), waiting queue (front/rear). Highlights the node touched by the last operation and shows operation name, complexity, node counts. Match mode (Inspector button on the table): only your own hand, draw pile face down, drawn card ids hidden, hand hidden during handover. Offline demo mode (main menu): deterministic sample match stepped one turn at a time, everything visible, demo queue with enqueue/dequeue |
| Academic Sandbox | `src/ui/SandboxWindow.*` | Done: own copies of all 5 structures (never the live match). Forms + buttons for every operation: SLL insert begin/end/position, delete, search id/colour/type, update, display, count, clear; DLL append, insert at beginning, delete, search id/action, update note, forward/backward display, replay first/prev/next; CLL add, remove, search, update, next, skip, reverse, disconnect toggle, display; stack push/pop/peek/size/shuffle/display; queue enqueue/dequeue/front/rear/remove/display. Clear success/error messages for empty lists, missing records, duplicates and invalid cards |
| Match history + replay | `src/utils/MatchHistoryStore.*`, `src/ui/MatchHistoryPage.*`, `src/ui/ReplayDialog.*` | Done: finished matches and matches left early ("Abandoned", also when the window is closed mid-match) saved as JSON in AppData/CardClash/matches. Match History screen lists them with players, scores, stats; Delete. Replay copies the moves into its own doubly linked list and moves only the cursor (first/prev/next/last/auto play), shows the table state after each move and the list nodes around the cursor; "show every player's cards" is opt-in. Replay also from the results screen |
| Animations | `src/ui/GameTablePage.cpp` | Done: played cards fly from the hand (or the opponent's panel) to the discard pile; drawn cards fly face down from the draw pile to the hand or opponent panel. Shorter with reduced motion, off when animations are disabled. Hover lift and selection on cards |
| LAN multiplayer (Phase 5) | `src/network/*`, `src/engine/TableView.h`, `src/ui/LanPage.*`, `src/ui/LobbyPage.*`, `GameController` (Host/Client modes) | Done: host-authoritative TCP room (`QTcpServer`/`QTcpSocket`, one line of JSON per message). Create Room (name, port, room code, IP addresses shown), Join Room by room code (UDP broadcast search) or IP. Lobby: ready flags, add/remove computer, kick, max 4 seats, full room / running match -> waiting queue (our `PlayerQueue`, FIFO, moves in when a seat frees). Host engine checks every move; each client gets only its own hand (other hands = card counts, draw pile = size, replay snapshots show "?"), clients run a mirror `GameEngine` rebuilt with real list operations. Message ids drop duplicates; secret token reconnects to the same seat (5 tries, 2 s apart); disconnected players are skipped; "host closed" / kicked / rejected messages; invalid data limits. Only the host can pause / rematch; host saves the match history |
| Computer players (Phase 6) | `src/engine/ComputerPlayer.*`, Settings > Computer players | Done: Easy = first valid card from the head of the hand (forgets CLASH every third time). Normal = scores every playable card: attacks the next player with Skip/Reverse/Draw Two/Wild Draw Four when they are close to winning or clearly leading, otherwise keeps the current colour, keeps Wild cards, dumps high-point cards; always calls CLASH. Wild colour = colour it holds most |
| Bluetooth (Phase 6, optional) | `src/network/BluetoothManager.*`, `src/ui/BluetoothPage.*` | Done: real adapter check (missing / turned off / ready), device scan, RFCOMM server + client with a hello exchange as a connection test, clear errors, "Play over LAN instead". Matches themselves run over LAN; nothing is faked |
| Sound effects (Phase 7) | `src/ui/SoundPlayer.*`, `resources/sounds/*.wav` | Done: card played, card drawn, CLASH, win, and a ping when it becomes your turn. Chosen by walking the new history moves backwards from the tail. Settings on/off + volume. Sounds are generated tones (no copyrighted audio) built into the program |
| Screenshot tour | `src/main.cpp` | `CardClash --screenshots <folder>` opens every screen, plays a match and saves PNGs |

## Verified tests (26 Nov 2026, latest run after Phase 4 fixes; Linux, GCC 13.3, CMake 3.28, Qt 6.4.2)

| Test | Checks | Result |
|---|---|---|
| `test_singly_linked_list` | 61 | Pass |
| `test_doubly_linked_list` | 60 | Pass |
| `test_circular_linked_list` | 75 | Pass |
| `test_stack_queue` | 50 | Pass |
| `test_game_engine` (incl. 200 full random matches) | 334 | Pass |
| `test_computer_player` (Easy first card, Normal keeps wild / attacks leader / saves actions / Wild Draw Four on a near-winner / picks colour, draw then play, CLASH; 300 full 4-bot matches always finish, Normal won 201 vs Easy 99) | 22 | Pass |
| `test_network` (views hide other hands, mirror engine, JSON framing/validation, lobby join/duplicate name/ready/duplicate message/full room/waiting queue/kick/leave/bad address, full LAN match host + 2 clients with privacy check on every update, illegal move rejected, rematch, disconnect + token reconnect, host closes room) | 106 | Pass |
| `test_game_controller` (setup validation, handover privacy, paused/out-of-turn rejection, full match vs computers, rematch, match history save/load/delete, damaged JSON skipped) | 35 | Pass |
| All 6 again with AddressSanitizer + UBSan (leak detection on) | 615 | Pass, no leaks or memory errors |
| Full GUI screenshot tour under AddressSanitizer (all screens, match inspector, replay, match history, demo inspector, sandbox) | | Pass, no memory errors |
| Build warnings (`-Wall -Wextra -Wpedantic`) | | 0 warnings |
| GUI screenshots | | `screenshots/01_main_menu.png` ... `19_lan_table_guest.png` (31 images) |

## Pending

- Phase 7 testing and bug fixing done. Report and viva preparation are left to Sarim.

## Known limitations

- LAN was tested with several windows on one computer (real TCP/UDP on localhost). Two separate PCs have not been tried yet; Windows Firewall must allow CardClash on the host PC.
- Sound effects need Qt Multimedia at build time (installed on Sarim's PC). Without it the game builds and runs silently and Settings says so. On 27 Nov 2026 Sarim confirmed the sounds play on their Windows PC.
- Replays show the full table state, including all hands if the viewer ticks the box; this is meant for after a match.

- Windows (Qt 6.8.3 MinGW 64-bit, Ninja, Release): Phase 4 builds, 6/6 tests pass and the 24-screenshot tour runs. Visual problems found there were fixed afterwards: player-circle labels cut off, 4-player circle too tall, new sandbox node off-screen (canvas now scrolls to the highlighted node), missing spin box arrows, hatched scrollbar track.
- Fixed a rare test failure: two matches saved in the same millisecond overwrote each other's file; names now get a _1, _2 suffix.
- Bluetooth: scan and connection test could not be tried with real hardware (the build machine has no adapter; it correctly shows "No Bluetooth adapter"). Full matches over Bluetooth are not supported; LAN is used.
- Windows (27 Nov 2026, Qt 6.8.3 MinGW with Qt Multimedia): Phases 5-7 build with 0 warnings, 8/8 tests pass and the 31-screenshot tour runs. Fixed on that laptop (1920x1080 at 150% scaling, so only about 1280x720 usable): the app now uses the Fusion style everywhere (the Windows 11 style drew the Settings drop-downs empty), Settings scrolls instead of squeezing rows, the main menu uses two columns, the game table needs less height and the window never opens bigger than the screen.
