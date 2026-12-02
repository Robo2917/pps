/*
 * THUMBS - single player terminal version (narrow & tall field)
 *
 * Move the paddle left/right (A / D or arrow keys).
 * Catch  (+)  = thumbs up   -> +1 point
 * Catch  (-)  = thumbs down -> GAME OVER
 * Missing a thumbs up is fine. The game gets faster as your score grows.
 * Press Q to quit.
 *
 * Build:  gcc thumbs_game.c -o thumbs_game -lncurses
 * Run:    ./thumbs_game
 *
 * The play field is a fixed size, centered in the terminal.
 * Change FIELD_W / FIELD_H below to resize it. If the terminal is
 * smaller than that, the field shrinks to fit.
 */
#include <ncurses.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_ITEMS 32
#define PADDLE_W  7
#define FIELD_W   30   /* narrow */
#define FIELD_H   40   /* tall   */

typedef struct {
    float y;
    int x, good, on;
} Item;

static int fw, fh;   /* actual field size  */
static int ox, oy;   /* field offset on screen */

static void setup_field(void) {
    int rows, cols;
    getmaxyx(stdscr, rows, cols);
    fw = FIELD_W < cols ? FIELD_W : cols;
    fh = (FIELD_H < rows - 1) ? FIELD_H : rows - 1;   /* keep 1 row for help */
    if (fw < PADDLE_W + 4) fw = PADDLE_W + 4;
    if (fh < 8) fh = 8;
    ox = (cols - fw) / 2; if (ox < 0) ox = 0;
    oy = (rows - 1 - fh) / 2; if (oy < 0) oy = 0;
}

static void draw_border(void) {
    mvhline(oy, ox, ACS_HLINE, fw);
    mvhline(oy + fh - 1, ox, ACS_HLINE, fw);
    mvvline(oy, ox, ACS_VLINE, fh);
    mvvline(oy, ox + fw - 1, ACS_VLINE, fh);
    mvaddch(oy, ox, ACS_ULCORNER);
    mvaddch(oy, ox + fw - 1, ACS_URCORNER);
    mvaddch(oy + fh - 1, ox, ACS_LLCORNER);
    mvaddch(oy + fh - 1, ox + fw - 1, ACS_LRCORNER);
    mvprintw(oy + fh, ox, "A/D or arrows, Q quits");
}

/* Returns the final score, or -1 if the player quit. */
static int play(int best) {
    setup_field();

    Item items[MAX_ITEMS];
    memset(items, 0, sizeof items);

    int score = 0;
    int px = fw / 2;           /* paddle center, relative to field */
    int prow = fh - 2;         /* paddle row, relative to field    */
    int minx = 1 + PADDLE_W / 2;
    int maxx = fw - 2 - PADDLE_W / 2;

    timeout(40);
    for (;;) {
        int ch = getch();
        if (ch == 'q' || ch == 'Q') return -1;
        if (ch == 'a' || ch == 'A' || ch == KEY_LEFT)  px -= 2;
        if (ch == 'd' || ch == 'D' || ch == KEY_RIGHT) px += 2;
        if (px < minx) px = minx;
        if (px > maxx) px = maxx;

        /* spawn a new falling thumb */
        if (rand() % 100 < 6 + score / 5) {
            for (int i = 0; i < MAX_ITEMS; i++) {
                if (!items[i].on) {
                    items[i].on = 1;
                    items[i].y = 2;
                    items[i].x = 2 + rand() % (fw - 4);   /* 2 .. fw-3 */
                    items[i].good = (rand() % 100) < 70;   /* 70% thumbs up */
                    break;
                }
            }
        }

        float speed = 0.25f + score * 0.015f;
        if (speed > 0.8f) speed = 0.8f;

        erase();
        draw_border();
        mvprintw(oy + 1, ox + 2, "Score:%03d  Best:%03d", score, best);

        for (int i = 0; i < MAX_ITEMS; i++) {
            if (!items[i].on) continue;
            items[i].y += speed;
            int row = (int)items[i].y;

            if (row == prow && abs(items[i].x - px) <= PADDLE_W / 2) {
                if (items[i].good) {
                    score++;
                    items[i].on = 0;
                    continue;
                }
                return score;               /* caught a thumbs down */
            }
            if (row > prow) { items[i].on = 0; continue; }
            if (row < 3) continue;          /* keep clear of the score line */

            mvaddstr(oy + row, ox + items[i].x - 1, items[i].good ? "(+)" : "(-)");
        }

        attron(A_REVERSE);
        mvhline(oy + prow, ox + px - PADDLE_W / 2, ' ', PADDLE_W);
        attroff(A_REVERSE);
        refresh();
    }
}

int main(void) {
    srand((unsigned)time(NULL));
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);

    int best = 0;
    for (;;) {
        int score = play(best);
        if (score < 0) break;
        if (score > best) best = score;

        erase();
        draw_border();
        int cy = oy + fh / 2;
        mvprintw(cy - 1, ox + fw / 2 - 4,  "Game over");
        mvprintw(cy,     ox + fw / 2 - 11, "Score:%03d   Best:%03d", score, best);
        mvprintw(cy + 2, ox + fw / 2 - 11, "R = play again, Q = quit");
        refresh();

        flushinp();
        timeout(-1);
        int ch;
        do { ch = getch(); } while (ch != 'r' && ch != 'R' && ch != 'q' && ch != 'Q');
        if (ch == 'q' || ch == 'Q') break;
    }

    endwin();
    return 0;
}
