/*
 * ============================================================
 *  SNAKE GAME IN C  — Console Version (Linux/macOS)
 *  C Projects Series — Project #7b
 *
 *  Concepts: 2D game grid, linked-list-style snake body
 *            (array of Points), real-time input with termios,
 *            frame loop with usleep(), collision detection,
 *            food spawning with rand(), score tracking,
 *            speed progression, ANSI cursor control
 *
 *  NOTE: Uses POSIX termios — Linux and macOS only.
 *        For Windows replace termios with conio.h kbhit/getch.
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>      /* usleep()              */
#include <termios.h>     /* raw terminal input    */
#include <fcntl.h>       /* non-blocking read     */

/* ──────────────────────────────────────────
   CONSTANTS
────────────────────────────────────────── */
#define WIDTH      40
#define HEIGHT     20
#define MAX_LEN    (WIDTH * HEIGHT)
#define INIT_LEN   4
#define BASE_DELAY 120000   /* microseconds per frame (120ms) */
#define SPEED_INC  4000     /* reduce delay every 5 points   */

/* ANSI escape codes */
#define CLEAR_SCREEN "\033[2J\033[H"
#define HIDE_CURSOR  "\033[?25l"
#define SHOW_CURSOR  "\033[?25h"
#define COLOR_GREEN  "\033[32m"
#define COLOR_RED    "\033[31m"
#define COLOR_YELLOW "\033[33m"
#define COLOR_CYAN   "\033[36m"
#define COLOR_RESET  "\033[0m"

/* ──────────────────────────────────────────
   STRUCTS
────────────────────────────────────────── */
typedef struct {
    int x, y;
} Point;

typedef enum {
    UP, DOWN, LEFT, RIGHT
} Direction;

/* ──────────────────────────────────────────
   GLOBALS
────────────────────────────────────────── */
Point     snake[MAX_LEN];
int       snake_len;
Direction dir;
Point     food;
int       score;
int       high_score = 0;
int       game_over;

struct termios orig_termios;   /* saved terminal settings */

/* ──────────────────────────────────────────
   TERMINAL — switch to raw mode
   (no echo, no line buffering, non-blocking)
────────────────────────────────────────── */
void enable_raw_mode() {
    tcgetattr(STDIN_FILENO, &orig_termios);
    struct termios raw = orig_termios;

    raw.c_lflag &= ~(ECHO | ICANON);   /* no echo, char-at-a-time */
    raw.c_cc[VMIN]  = 0;               /* non-blocking read        */
    raw.c_cc[VTIME] = 0;

    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
    printf(HIDE_CURSOR);               /* hide blinking cursor     */
}

/* ──────────────────────────────────────────
   TERMINAL — restore saved settings
────────────────────────────────────────── */
void disable_raw_mode() {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
    printf(SHOW_CURSOR);
}

/* ──────────────────────────────────────────
   INPUT — non-blocking single keypress
   Returns character or 0 if no key pressed
────────────────────────────────────────── */
char get_key() {
    char c = 0;
    read(STDIN_FILENO, &c, 1);
    return c;
}

/* ──────────────────────────────────────────
   FOOD — spawn at random empty cell
────────────────────────────────────────── */
void spawn_food() {
    int valid;
    do {
        valid  = 1;
        food.x = rand() % (WIDTH  - 2) + 1;   /* stay inside walls */
        food.y = rand() % (HEIGHT - 2) + 1;

        /* Make sure food doesn't land on snake */
        for (int i = 0; i < snake_len; i++) {
            if (snake[i].x == food.x && snake[i].y == food.y) {
                valid = 0;
                break;
            }
        }
    } while (!valid);
}

/* ──────────────────────────────────────────
   GAME — initialise snake and state
────────────────────────────────────────── */
void init_game() {
    snake_len = INIT_LEN;
    dir       = RIGHT;
    score     = 0;
    game_over = 0;

    /* Start snake in the middle, pointing right */
    int start_x = WIDTH  / 2;
    int start_y = HEIGHT / 2;

    for (int i = 0; i < snake_len; i++) {
        snake[i].x = start_x - i;
        snake[i].y = start_y;
    }

    spawn_food();
}

/* ──────────────────────────────────────────
   RENDER — draw entire frame
   Uses ANSI escape to jump cursor to top-left
   instead of clearing (prevents flicker).
────────────────────────────────────────── */
void draw() {
    /* Build frame into a buffer — faster than many printf calls */
    char frame[HEIGHT + 2][WIDTH + 4];
    memset(frame, ' ', sizeof(frame));

    /* Draw border */
    for (int x = 0; x < WIDTH; x++) {
        frame[0][x]        = '#';
        frame[HEIGHT-1][x] = '#';
    }
    for (int y = 0; y < HEIGHT; y++) {
        frame[y][0]       = '#';
        frame[y][WIDTH-1] = '#';
    }

    /* Draw food */
    frame[food.y][food.x] = '*';

    /* Draw snake body */
    for (int i = snake_len - 1; i >= 1; i--)
        frame[snake[i].y][snake[i].x] = 'o';

    /* Draw snake head */
    frame[snake[0].y][snake[0].x] = 'O';

    /* Print frame */
    printf(CLEAR_SCREEN);
    printf(COLOR_CYAN);
    printf("  Score: %d   High Score: %d   Length: %d\n\n",
           score, high_score, snake_len);
    printf(COLOR_RESET);

    for (int y = 0; y < HEIGHT; y++) {
        printf("  ");
        for (int x = 0; x < WIDTH; x++) {
            char c = frame[y][x];
            if (c == '#')      printf(COLOR_GREEN  "%c" COLOR_RESET, c);
            else if (c == '*') printf(COLOR_RED    "%c" COLOR_RESET, c);
            else if (c == 'O') printf(COLOR_YELLOW "%c" COLOR_RESET, c);
            else if (c == 'o') printf(COLOR_GREEN  "%c" COLOR_RESET, c);
            else               printf("%c", c);
        }
        printf("\n");
    }

    printf("\n  WASD or arrow keys to move  |  Q to quit\n");
}

/* ──────────────────────────────────────────
   INPUT — update direction from keypress
   Prevents 180-degree reversal.
────────────────────────────────────────── */
void handle_input() {
    char key = get_key();

    /* Handle arrow key escape sequences: ESC [ A/B/C/D */
    if (key == 27) {
        char seq[2];
        read(STDIN_FILENO, &seq[0], 1);
        read(STDIN_FILENO, &seq[1], 1);
        if (seq[0] == '[') {
            if      (seq[1] == 'A') key = 'w';
            else if (seq[1] == 'B') key = 's';
            else if (seq[1] == 'C') key = 'd';
            else if (seq[1] == 'D') key = 'a';
        }
    }

    switch (key) {
        case 'w': case 'W': if (dir != DOWN)  dir = UP;    break;
        case 's': case 'S': if (dir != UP)    dir = DOWN;  break;
        case 'a': case 'A': if (dir != RIGHT) dir = LEFT;  break;
        case 'd': case 'D': if (dir != LEFT)  dir = RIGHT; break;
        case 'q': case 'Q': game_over = 1; break;
    }
}

/* ──────────────────────────────────────────
   MOVEMENT — advance snake one step
   1. Shift body segments back
   2. Move head in current direction
   3. Check collisions
   4. Check food
────────────────────────────────────────── */
void move_snake() {
    /*
     * Shift every body segment one position back.
     * segment[n] takes position of segment[n-1].
     * This is how the snake "moves" — the tail catches up.
     */
    for (int i = snake_len - 1; i > 0; i--)
        snake[i] = snake[i - 1];

    /* Move head */
    switch (dir) {
        case UP:    snake[0].y--; break;
        case DOWN:  snake[0].y++; break;
        case LEFT:  snake[0].x--; break;
        case RIGHT: snake[0].x++; break;
    }

    /* Wall collision */
    if (snake[0].x <= 0 || snake[0].x >= WIDTH  - 1 ||
        snake[0].y <= 0 || snake[0].y >= HEIGHT - 1) {
        game_over = 1;
        return;
    }

    /* Self collision */
    for (int i = 1; i < snake_len; i++) {
        if (snake[0].x == snake[i].x && snake[0].y == snake[i].y) {
            game_over = 1;
            return;
        }
    }

    /* Food collision — grow and spawn new food */
    if (snake[0].x == food.x && snake[0].y == food.y) {
        snake_len++;
        score += 10;
        if (score > high_score) high_score = score;
        spawn_food();
    }
}

/* ──────────────────────────────────────────
   GAME OVER SCREEN
────────────────────────────────────────── */
void game_over_screen() {
    printf(CLEAR_SCREEN);
    printf("\n\n");
    printf("  =============================\n");
    printf("   GAME OVER\n");
    printf("  =============================\n\n");
    printf("  Score      : %d\n", score);
    printf("  High Score : %d\n", high_score);
    printf("  Length     : %d\n", snake_len);
    printf("\n  Press any key to continue...\n");

    /* Wait for a keypress */
    usleep(500000);
    char c = 0;
    while (c == 0) {
        read(STDIN_FILENO, &c, 1);
    }
}

/* ──────────────────────────────────────────
   MAIN GAME LOOP
────────────────────────────────────────── */
void run_game() {
    enable_raw_mode();
    srand((unsigned int)time(NULL));
    init_game();

    while (!game_over) {
        draw();
        handle_input();
        move_snake();

        /* Speed increases every 5 points — minimum 40ms */
        int speed_level = score / 50;
        int delay = BASE_DELAY - (speed_level * SPEED_INC);
        if (delay < 40000) delay = 40000;
        usleep(delay);
    }

    game_over_screen();
    disable_raw_mode();
}

/* ──────────────────────────────────────────
   MAIN MENU
────────────────────────────────────────── */
int main() {
    char choice;

    do {
        printf(CLEAR_SCREEN);
        printf("\n");
        printf("  =============================\n");
        printf("   SNAKE  (C Project #7b)\n");
        printf("  =============================\n\n");
        printf("  Controls: WASD or Arrow keys\n");
        printf("  Q to quit mid-game\n\n");
        printf("  [1]  Play\n");
        printf("  [2]  Quit\n\n");
        printf("  Choice: ");

        choice = getchar();
        while (getchar() != '\n');

        if (choice == '1') {
            run_game();
        }

    } while (choice != '2');

    return 0;
}