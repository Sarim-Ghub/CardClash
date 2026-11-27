# CardClash: Development Workflow

Data Structures Assignment 2 · Deadline **10 Dec 2026** · C++17 + Qt 6 + CMake

Rule for every phase: build it, run the tests, update `PROJECT_STATUS.md`, and only then
move to the next phase. Nothing is marked done until it compiles and its tests pass.

## How the assignment marks map to the work

| Marks | Component | Where it is earned |
|---|---|---|
| 20 | Data structure use | Phase 1 (5 custom structures) + Phase 2 (engine uses them) |
| 20 | GUI ↔ data structure integration | Phase 3 (game screens) + Phase 4 (Inspector + Sandbox CRUD) |
| 15 | GUI design and usability | Phase 3, polished in Phase 7 |
| 15 | Viva | Phase 7 viva Q&A sheet |
| 10 | Problem analysis and design | Phase 7 report (UML, flowchart) |
| 10 | Testing and error handling | every phase (tests) + Phase 7 |
| 10 | Documentation and demo | Phase 7 (report, screenshots, demo script) |

The assignment asks for add / delete / search / update / display **through the GUI** for
each list. The **Academic Sandbox** (Phase 4) is where this is shown directly, and the game
itself shows the same operations happening during play.

## Which structure does what

| Structure | Used for | Key operations |
|---|---|---|
| Singly linked list (`SinglyLinkedList`, `CardNode`) | each player's hand | draw = insert node, play = delete node, search by id/colour/type |
| Doubly linked list (`DoublyLinkedList`, `HistoryNode`) | match history + replay | append move, step back/forward with prev/next |
| Circular linked list (`CircularLinkedList`, `PlayerNode`) | turn rotation | next, skip, reverse via predecessor, disconnect handling |
| Stack (`CardStack`, `StackNode`) | draw pile, discard pile | push, pop, peek, shuffle, recycle |
| Queue (`PlayerQueue`, `QueueNode`) | players waiting to join a room | enqueue, dequeue, front, rear |

---

## Phase 1: Project setup + custom data structures ✅

1. Folder structure as in the brief, CMake project with a Qt-free core library.
2. `Card` and `Player` models.
3. The five structures above, with ownership rules (copying disabled, destructors free all nodes).
4. Every structure records its last operation + complexity (`OperationInfo`) for the Inspector.
5. Unit tests for each structure, including empty and single-node cases.
6. Memory check: tests built with AddressSanitizer + UBSan.
7. Minimal Qt window that runs the structures live (confirms the Qt build works).

## Phase 2: Game engine (plain C++, no Qt) ✅

1. `DeckManager`: 108-card deck (per colour: one 0, two each of 1–9, Skip, Reverse, Draw Two; plus 4 Wild, 4 Wild Draw Four), seeded shuffle, deal 7, flip first card.
2. `RuleValidator`: matching by colour, number or symbol; Wild always playable; Wild Draw Four rule.
3. `GameEngine`: turn handling through the circular list, special-card effects, draw/pass, CLASH, winner, scoring.
4. Draw pile recycling when empty (keep top discard, shuffle the rest).
5. Every action writes a `MoveRecord` (with state snapshot) into the history list.
6. Deterministic sample match (fixed seed + scripted moves) for the demo.
7. Tests for every rule below.

**House rules (fixed, so tests and viva answers are clear):**

- First discard: a Wild or Wild Draw Four is put back and the deck is reshuffled. Skip skips the first player, Draw Two makes the first player draw 2 and lose the turn, Reverse flips direction (first player still starts; with 2 players it acts as Skip).
- On your turn: play one valid card, or draw one card. If the drawn card is playable you may play it (only that card) or pass; otherwise your turn passes automatically. If no cards are left anywhere to draw, the turn passes.
- **Wild Draw Four** may only be played when you have no card matching the current colour (number/symbol matches of other colours are allowed). No challenge system.
- **Stacking** (+2 on +2, +4 on +4) is **OFF by default**. The punished player draws and loses the turn. A setting can turn stacking on later.
- **Two players**: Reverse acts as Skip (the same player plays again).
- **CLASH**: press CLASH on your turn while holding 2 cards, or right after playing down to 1 card. If another player acts (play/draw/pass) before you press it, you draw **2 penalty cards**.
- The match ends the moment a hand is empty (a final Draw Two / Wild Draw Four has no effect).
- If fewer than 2 connected players remain, the last connected player wins.
- Out-of-turn, duplicate and invalid moves are rejected by the engine (the GUI also disables them).
- Round ends when a hand is empty. Winner scores the points of all cards left in opponents' hands (number = face value, action = 20, wild = 50).

## Phase 3: Local multiplayer GUI (Qt Widgets + QSS) ✅

1. `GameController` (QObject) between engine and GUI using signals/slots; GUI never touches nodes.
2. Main menu, local player setup (2–4 names, validation), how to play, settings (saved as JSON).
3. Game table: custom-painted cards, hand at bottom, opponents around the table by player count, draw/discard piles, active colour, direction, current player, turn timer, CLASH button, notifications, pause menu, history panel.
4. Private handover screen between local turns.
5. Wild colour picker, results screen (winner, scoreboard, stats), rematch / back to menu.
6. Screenshots after each screen works.

## Phase 4: Data Structure Inspector, animations, match history ✅

1. Inspector window drawing the real nodes (head/tail/current/prev/next pointers, stacks, queue, counts, last operation + complexity, highlighting).
2. Respects private hands in multiplayer; offline demo mode shows everything.
3. Academic Sandbox: add / delete / search / update / display sample records on separate lists (never the live match).
4. Replay viewer using prev/next pointers; saved match history (JSON).
5. Card animations (draw/play, hover, selection) with reduced-motion option.

## Phase 5: LAN multiplayer ✅

1. Host-authoritative TCP server (`QTcpServer`) and clients (`QTcpSocket`), JSON messages.
2. Room create/join by IP or room code (UDP broadcast discovery), session token, ready state, host controls, kick, full room handling, waiting queue.
3. Host validates every move and sends each client only its own hand.
4. Message ids to ignore duplicates; disconnect / reconnect / host closed handling.
5. Tested with 2+ instances on one machine (localhost), then on two PCs if possible.

## Phase 6: Bluetooth (optional) + computer opponents ✅

1. `BluetoothManager` with Qt Bluetooth: availability check, discovery, RFCOMM connect. Clear error and LAN fallback when unsupported. Never fakes a connection.
2. Rule-based bots: Easy (first valid card) and Normal (prefers matching colour, keeps wilds, uses action cards on the leader).

## Phase 7: Testing, polish, documentation

1. Full test run + AddressSanitizer run, manual GUI test checklist, bug fixes.
2. Visual refinement, Windows build check (MinGW or MSVC Qt kit) and `windeployqt` packaging.
3. Design report (all required sections, UML class, use case, flowchart, complexity table, screenshots, test results).
4. Viva questions and answers; demo script for the video / presentation.

---

## Where the code lives

The code is kept in the project files (`CardClash/`) and copied to Sarim's Windows PC at
`Documents\CardClash` after every phase, for building with Qt Creator.

## Build and test commands

```bash
cmake -S . -B build
cmake --build build
cd build && ctest --output-on-failure
```

Memory check (Linux/macOS): add `-DCARDCLASH_SANITIZE=ON -DCARDCLASH_BUILD_GUI=OFF`.
