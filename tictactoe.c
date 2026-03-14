/*
 * ============================================================
 *  TIC-TAC-TOE IN C  — with Minimax AI
 *  C Projects Series — Project #7a
 *
 *  Concepts: 2D arrays, game loops, win detection,
 *            recursion, minimax algorithm, alpha-beta
 *            pruning, game state machines, score tracking
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ──────────────────────────────────────────
   CONSTANTS
────────────────────────────────────────── */
#define EMPTY  ' '
#define PLAYER 'X'
#define AI     'O'
#define LINE   "================================\n"

/* ──────────────────────────────────────────
   GLOBALS
────────────────────────────────────────── */
char board[3][3];

int  score_player = 0;
int  score_ai     = 0;
int  score_draws  = 0;

/* ──────────────────────────────────────────
   UTILITY — clear screen
────────────────────────────────────────── */
void clear_screen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

/* ──────────────────────────────────────────
   BOARD — initialise with spaces
────────────────────────────────────────── */
void init_board() {
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            board[i][j] = EMPTY;
}

/* ──────────────────────────────────────────
   BOARD — draw to console
   Shows position numbers on empty cells
   so the player knows where to move.
────────────────────────────────────────── */
void draw_board() {
    printf("\n");
    printf("  Player: X   |   AI: O\n");
    printf("  Scores  X:%d  O:%d  Draws:%d\n\n",
           score_player, score_ai, score_draws);

    for (int i = 0; i < 3; i++) {
        printf("  ");
        for (int j = 0; j < 3; j++) {
            if (board[i][j] == EMPTY)
                printf(" %d ", i * 3 + j + 1);  /* show position number */
            else
                printf(" %c ", board[i][j]);

            if (j < 2) printf("|");
        }
        printf("\n");
        if (i < 2) printf("  ---+---+---\n");
    }
    printf("\n");
}

/* ──────────────────────────────────────────
   GAME LOGIC — check if a player has won
   Returns 1 if 'mark' wins, 0 otherwise
────────────────────────────────────────── */
int check_win(char mark) {
    /* Check rows */
    for (int i = 0; i < 3; i++)
        if (board[i][0] == mark && board[i][1] == mark && board[i][2] == mark)
            return 1;

    /* Check columns */
    for (int j = 0; j < 3; j++)
        if (board[0][j] == mark && board[1][j] == mark && board[2][j] == mark)
            return 1;

    /* Check diagonals */
    if (board[0][0] == mark && board[1][1] == mark && board[2][2] == mark)
        return 1;
    if (board[0][2] == mark && board[1][1] == mark && board[2][0] == mark)
        return 1;

    return 0;
}

/* ──────────────────────────────────────────
   GAME LOGIC — check if board is full (draw)
────────────────────────────────────────── */
int is_draw() {
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            if (board[i][j] == EMPTY) return 0;
    return 1;
}

/* ──────────────────────────────────────────
   GAME LOGIC — is the game over?
────────────────────────────────────────── */
int is_game_over() {
    return check_win(PLAYER) || check_win(AI) || is_draw();
}

/* ──────────────────────────────────────────
   MINIMAX ALGORITHM  (with alpha-beta pruning)
   ─────────────────────────────────────────
   How it works:
   - Recursively simulates every possible move
   - Maximizer (AI) tries to get the highest score
   - Minimizer (Player) tries to get the lowest score
   - Returns +10 if AI wins, -10 if Player wins, 0 if draw
   - Depth subtracted so AI prefers faster wins
   - Alpha-beta pruning cuts branches that won't affect result,
     making it significantly faster
────────────────────────────────────────── */
int minimax(int depth, int is_maximizing, int alpha, int beta) {

    /* Terminal states — return score */
    if (check_win(AI))     return  10 - depth;
    if (check_win(PLAYER)) return -10 + depth;
    if (is_draw())          return  0;

    if (is_maximizing) {
        int best = -1000;
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                if (board[i][j] == EMPTY) {
                    board[i][j] = AI;                        /* try move  */
                    int score = minimax(depth + 1, 0, alpha, beta);
                    board[i][j] = EMPTY;                     /* undo move */

                    if (score > best)  best  = score;
                    if (best > alpha)  alpha = best;
                    if (beta <= alpha) goto prune_max;       /* prune     */
                }
            }
        }
        prune_max:
        return best;

    } else {
        int best = 1000;
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                if (board[i][j] == EMPTY) {
                    board[i][j] = PLAYER;
                    int score = minimax(depth + 1, 1, alpha, beta);
                    board[i][j] = EMPTY;

                    if (score < best)  best = score;
                    if (best < beta)   beta = best;
                    if (beta <= alpha) goto prune_min;
                }
            }
        }
        prune_min:
        return best;
    }
}

/* ──────────────────────────────────────────
   AI — finds and plays the best move
────────────────────────────────────────── */
void ai_move() {
    int best_score = -1000;
    int best_row   = -1;
    int best_col   = -1;

    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (board[i][j] == EMPTY) {
                board[i][j] = AI;
                int score = minimax(0, 0, -1000, 1000);
                board[i][j] = EMPTY;

                if (score > best_score) {
                    best_score = score;
                    best_row   = i;
                    best_col   = j;
                }
            }
        }
    }

    board[best_row][best_col] = AI;
    printf("  AI plays position %d.\n", best_row * 3 + best_col + 1);
}

/* ──────────────────────────────────────────
   PLAYER — gets a valid move (1-9)
────────────────────────────────────────── */
void player_move() {
    int pos;

    while (1) {
        printf("  Your move (1-9): ");
        if (scanf("%d", &pos) != 1) {
            int c; while ((c = getchar()) != '\n' && c != EOF);
            printf("  [!] Enter a number 1-9.\n");
            continue;
        }
        int c; while ((c = getchar()) != '\n' && c != EOF);

        if (pos < 1 || pos > 9) {
            printf("  [!] Enter a number 1-9.\n");
            continue;
        }

        int row = (pos - 1) / 3;
        int col = (pos - 1) % 3;

        if (board[row][col] != EMPTY) {
            printf("  [!] That cell is taken. Choose another.\n");
            continue;
        }

        board[row][col] = PLAYER;
        break;
    }
}

/* ──────────────────────────────────────────
   MODE SELECTION
────────────────────────────────────────── */
int select_mode() {
    printf("\n  Select game mode:\n");
    printf("  [1] Player vs AI  (you go first)\n");
    printf("  [2] Player vs AI  (AI goes first)\n");
    printf("  [3] Player vs Player  (local 2-player)\n");
    printf("\n  Choice: ");

    int c;
    scanf("%d", &c);
    int ch; while ((ch = getchar()) != '\n' && ch != EOF);
    return (c >= 1 && c <= 3) ? c : 1;
}

/* ──────────────────────────────────────────
   2-PLAYER MODE
────────────────────────────────────────── */
void play_two_player() {
    char current = 'X';
    init_board();

    while (1) {
        clear_screen();
        draw_board();

        /* Get move */
        int pos;
        printf("  Player %c — enter position (1-9): ", current);
        if (scanf("%d", &pos) != 1) {
            int c; while ((c = getchar()) != '\n' && c != EOF);
            continue;
        }
        int c; while ((c = getchar()) != '\n' && c != EOF);

        if (pos < 1 || pos > 9) continue;
        int row = (pos - 1) / 3;
        int col = (pos - 1) % 3;
        if (board[row][col] != EMPTY) {
            printf("  [!] Cell taken!\n");
            continue;
        }

        board[row][col] = current;

        if (check_win(current)) {
            clear_screen(); draw_board();
            printf("  Player %c WINS!\n\n", current);
            if (current == 'X') score_player++; else score_ai++;
            break;
        }
        if (is_draw()) {
            clear_screen(); draw_board();
            printf("  It's a DRAW!\n\n");
            score_draws++;
            break;
        }

        current = (current == 'X') ? 'O' : 'X';
    }
}

/* ──────────────────────────────────────────
   VS AI MODE
────────────────────────────────────────── */
void play_vs_ai(int player_first) {
    init_board();

    /* Determine who starts */
    int player_turn = player_first;

    while (1) {
        clear_screen();
        draw_board();

        if (player_turn) {
            /* ── Human turn ── */
            player_move();
            if (check_win(PLAYER)) {
                clear_screen(); draw_board();
                printf("  YOU WIN! Nicely played.\n\n");
                score_player++;
                break;
            }
        } else {
            /* ── AI turn ── */
            printf("  AI is thinking...\n");
            ai_move();
            if (check_win(AI)) {
                clear_screen(); draw_board();
                printf("  AI WINS. Better luck next time!\n\n");
                score_ai++;
                break;
            }
        }

        if (is_draw()) {
            clear_screen(); draw_board();
            printf("  It's a DRAW!\n\n");
            score_draws++;
            break;
        }

        player_turn = !player_turn;
    }
}

/* ──────────────────────────────────────────
   MAIN
────────────────────────────────────────── */
int main() {
    char replay;

    printf("\n");
    printf(LINE);
    printf("   TIC-TAC-TOE  (C Project #7a)\n");
    printf(LINE);

    do {
        int mode = select_mode();

        if      (mode == 1) play_vs_ai(1);   /* player first */
        else if (mode == 2) play_vs_ai(0);   /* AI first     */
        else                play_two_player();

        printf("  Play again? (y/n): ");
        scanf(" %c", &replay);
        int c; while ((c = getchar()) != '\n' && c != EOF);

    } while (replay == 'y' || replay == 'Y');

    printf("\n  Final Scores:\n");
    printf("  Player X: %d  |  Player O / AI: %d  |  Draws: %d\n\n",
           score_player, score_ai, score_draws);

    return 0;
}