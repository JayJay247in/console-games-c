# Console Games in C — Tic-Tac-Toe & Snake

> **C Projects Series — Project #7 (Intermediate-Advanced)**  
> Two fully playable console games built in C. Tic-Tac-Toe introduces 2D arrays, game loops, win detection, and an unbeatable minimax AI with alpha-beta pruning. Snake introduces real-time terminal input, frame-based game loops, collision detection, and speed progression.

---

## Projects in This Folder

| File | Game | Key Concepts |
|---|---|---|
| `tictactoe.c` | Tic-Tac-Toe vs AI | 2D arrays, minimax, alpha-beta pruning, recursion |
| `snake.c` | Snake | termios raw input, frame loop, collision detection, ANSI rendering |

---

## How to Compile and Run

```bash
# Tic-Tac-Toe
gcc tictactoe.c -o tictactoe -Wall
./tictactoe

# Snake (Linux / macOS only — uses POSIX termios)
gcc snake.c -o snake -Wall
./snake
```

> **Windows note for Snake:** Replace `termios.h` with `conio.h` and use `kbhit()` + `getch()` for input. The rest of the logic is identical.

---

## Project Structure

```
console-games-c/
├── tictactoe.c       # Tic-Tac-Toe with minimax AI
├── snake.c           # Snake with real-time input
└── README.md         # This file
```

---

# Part 1 — Tic-Tac-Toe

## Features
- **3 game modes** — Player vs AI (you first), Player vs AI (AI first), Player vs Player
- **Unbeatable AI** using minimax with alpha-beta pruning
- **Position numbers** shown on empty cells so the player always knows valid moves
- **Score tracking** across multiple rounds — wins, losses, draws persist until exit
- **Replay loop** — play again without restarting the program

## How to Play
- The board shows numbers 1–9 for empty cells
- Enter the number of the cell you want to claim
- First to get 3 in a row (horizontal, vertical, or diagonal) wins

## Example Board
```
  Player: X   |   AI: O
  Scores  X:1  O:2  Draws:0

   X | 2 | 3
  ---+---+---
   4 | O | 6
  ---+---+---
   7 | 8 | 9

  Your move (1-9):
```

---

## Key Concept — Minimax Algorithm

Minimax is the AI technique that makes Tic-Tac-Toe unbeatable. The AI simulates every possible game from the current board state, recursively:

```
minimax(board, depth, isMaximizing)
  if AI wins  → return +10 - depth   (faster wins score higher)
  if Player wins → return -10 + depth
  if draw     → return 0

  if maximizing (AI's turn):
      try every empty cell with 'O'
      return the move with the highest score

  if minimizing (Player's turn):
      try every empty cell with 'X'
      return the move with the lowest score
```

The `depth` parameter means the AI prefers to win quickly and delay losses — it doesn't just win, it wins in the fewest moves.

### Alpha-Beta Pruning
```c
if (beta <= alpha) goto prune_max;
```
Alpha-beta pruning cuts branches of the game tree that can't possibly affect the final decision. If the minimizer already has a move that's worse than what the maximizer can guarantee, there's no point exploring that branch further. This makes the AI significantly faster without changing the result.

### Why the AI is Unbeatable
Minimax explores the **complete** game tree for Tic-Tac-Toe (only 9 cells — manageable). It never misses a winning move and always blocks a losing one. The best a human can do against it is a draw — and only if they play perfectly.

---

## Win Detection Logic
```c
// Rows
for (int i = 0; i < 3; i++)
    if (board[i][0] == mark && board[i][1] == mark && board[i][2] == mark)
        return 1;

// Columns
for (int j = 0; j < 3; j++)
    if (board[0][j] == mark && board[1][j] == mark && board[2][j] == mark)
        return 1;

// Diagonals
if (board[0][0] == mark && board[1][1] == mark && board[2][2] == mark) return 1;
if (board[0][2] == mark && board[1][1] == mark && board[2][0] == mark) return 1;
```
Eight possible winning lines: 3 rows + 3 columns + 2 diagonals. Each is an explicit check — simple and fast.

---

# Part 2 — Snake

## Features
- **Real-time WASD and arrow key input** — no Enter key required
- **ANSI color rendering** — green walls, yellow head, green body, red food
- **No screen flicker** — `CLEAR_SCREEN` escape code redraws each frame cleanly
- **Speed progression** — game speeds up every 50 points (minimum 40ms per frame)
- **High score** persists across rounds within the same session
- **Collision detection** — wall collision and self-collision both end the game
- **Smart food spawning** — food never appears on the snake's body

## Controls
| Key | Action |
|---|---|
| W / Up arrow | Move up |
| S / Down arrow | Move down |
| A / Left arrow | Move left |
| D / Right arrow | Move right |
| Q | Quit current game |

---

## Key Concept — Raw Terminal Mode (termios)
```c
struct termios raw = orig_termios;
raw.c_lflag &= ~(ECHO | ICANON);  // disable echo + line buffering
raw.c_cc[VMIN]  = 0;              // non-blocking: return immediately
raw.c_cc[VTIME] = 0;
tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
```
Normally the terminal buffers input and waits for Enter before sending it to the program. `ICANON` disables line buffering — characters arrive instantly. `ECHO` disables the character being printed to screen. `VMIN=0` makes `read()` return immediately even if no key was pressed (returns 0 bytes). This is how every terminal game works.

## Key Concept — Snake Body Movement
```c
// Shift every segment back one position
for (int i = snake_len - 1; i > 0; i--)
    snake[i] = snake[i - 1];

// Move head in current direction
switch (dir) {
    case UP:    snake[0].y--; break;
    case DOWN:  snake[0].y++; break;
    case LEFT:  snake[0].x--; break;
    case RIGHT: snake[0].x++; break;
}
```
The snake is an array of `Point` structs. Each frame, every segment copies the position of the segment in front of it — working backwards from the tail. The head then moves one step in the current direction. This makes the tail follow the head through every turn automatically.

## Key Concept — Collision Detection
```c
// Wall collision
if (snake[0].x <= 0 || snake[0].x >= WIDTH - 1 ||
    snake[0].y <= 0 || snake[0].y >= HEIGHT - 1)
    game_over = 1;

// Self collision
for (int i = 1; i < snake_len; i++)
    if (snake[0].x == snake[i].x && snake[0].y == snake[i].y)
        game_over = 1;
```
Only the **head** (`snake[0]`) needs to be checked. If the head lands on a wall cell or on any body segment, the game ends.

## Key Concept — Frame Rate Control
```c
int speed_level = score / 50;
int delay = BASE_DELAY - (speed_level * SPEED_INC);
if (delay < 40000) delay = 40000;
usleep(delay);
```
`usleep()` pauses execution for the given number of microseconds. Base delay is 120ms. Every 50 points shaves off 4ms. The floor of 40ms prevents the game from becoming unplayable. This is manual frame rate control — the same concept used in game engines before `vsync`.

---

## Concepts Practiced (Roadmap Reference)

### Tic-Tac-Toe
1. ✅ 2D array — `char board[3][3]` as game state
2. ✅ Game loop — `while(!game_over)` state machine
3. ✅ Win detection — 8 explicit line checks
4. ✅ Draw detection — scan for empty cells
5. ✅ Recursion — minimax tree traversal
6. ✅ Alpha-beta pruning — skip unpromising branches
7. ✅ State machines — turn switching, mode selection
8. ✅ Score tracking — persistent across replays

### Snake
1. ✅ `termios` raw mode — non-blocking real-time input
2. ✅ Arrow key escape sequences — `ESC [ A/B/C/D` parsing
3. ✅ Array-based snake body — shift segments each frame
4. ✅ `usleep()` frame rate control with speed progression
5. ✅ ANSI escape codes — color output, cursor positioning
6. ✅ Wall + self collision detection
7. ✅ Smart food spawning — avoids overlapping snake
8. ✅ `rand()` with `srand(time(NULL))` seeding

---

## What's New Compared to Project #6

| Feature | Project #6 (Library) | Project #7 (Games) |
|---|---|---|
| Data flow | Persistent file records | Live game state updated every frame |
| Time use | `time.h` for dates and fines | `usleep()` for frame rate control |
| Input | Buffered `scanf` with Enter | Real-time char-by-char (termios) |
| Algorithms | Linear search, qsort | Minimax with alpha-beta pruning |
| Rendering | Static printf tables | Frame-by-frame ANSI terminal rendering |
| Recursion | Not used | Minimax tree (Tic-Tac-Toe) |

---

## Next Project in the Series

**Project #8 — Bus / Airline Reservation System**  
Introduces: seat map arrays (2D grid representing cabin layout), booking conflict detection, passenger-to-seat struct relationships, and multi-file save/load for routes and bookings.

---

## Author

Built as part of a hands-on C programming learning series.  
Focus: system-level thinking, memory awareness, and real-world problem solving.