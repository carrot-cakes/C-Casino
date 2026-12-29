#ifndef TUI_H
#define TUI_H

#include "card.h"

#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 199309L
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include <time.h>
#include <termios.h>
#include <sys/select.h>

/* ───────────── Terminal Mode Helpers ───────────── */

/** Enter raw / non-canonical terminal mode. */
void tui_setup(void);

/** Restore normal terminal settings. */
void tui_cleanup(void);

/** Clear the screen and move cursor home. */
void tui_clear_screen(void);

/** Move cursor to (row, col). 1-based indexing. */
void tui_goto(int row, int col);

/* ───────────── Drawing Primitives ───────────── */

/** Print a string at (row, col). */
void tui_print(int row, int col, const char *text);

/** Print formatted text at (row, col). */
void tui_printf(int row, int col, const char *fmt, ...);

/** Draw a horizontal line of given length starting at (row, col). */
void tui_hline(int row, int col, int length);

/** Draw a box with given width/height at (row, col). */
void tui_box(int row, int col, int width, int height);

/* ───────────── Input ───────────── */

/** Non-blocking: returns character if one is ready, 0 otherwise. */
int tui_getch(void);

/** Blocking read of a single character (no echo). */
int tui_readch(void);

/* ───────────── Blackjack-Specific Drawing ───────────── */

/** Render a single card at the given position. */
void tui_draw_card(int row, int col, const char *label, const char *symbol, int face_down);

/** Render a hand (array of cards) starting at (row, col). */
void tui_draw_hand(int row, int col, const Card *hand, int count, int hidden_index);

#endif /* TUI_H */
