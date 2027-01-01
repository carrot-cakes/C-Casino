#include "tui.h"
#include <fcntl.h>

/* ───────────── Audio / IBM PC Speaker Beeps ───────────── */

#ifndef KIOCSOUND
#define KIOCSOUND    _IOW('K', 0x4B, int)
#endif

/* ───────────── Audio / IBM PC Speaker Beeps ───────────── */

int beep_fd = -1;

void casino_beep(unsigned int hz, unsigned int ms)
{
	if (hz == 0 || ms == 0) return;       /* no-op for silence      */

	if (beep_fd < 0) {
		beep_fd = open("/dev/pcspkr", O_WRONLY | O_NONBLOCK);
	}
	if (beep_fd >= 0) {
		ioctl(beep_fd, KIOCSOUND, &hz);
	}

	usleep(ms * 1000);                      /* sleep for duration     */
}

void tui_play_beeps(void)
{
	/* Close the pcspkr fd so next beep starts fresh tone */
	if (beep_fd >= 0) { close(beep_fd); beep_fd = -1; }
}

static void play_note(unsigned int hz, unsigned int ms)
{
    casino_beep(hz, ms);
    tui_play_beeps();                       /* stop before returning  */
}

/* Sound Definitions (IBM PC speaker frequencies) - mimics CRT buzzer sounds from the 90s. */

static const unsigned int FREQ_DEAL     = 800;
static const unsigned int DUR_DEAL      = 150;
static const unsigned int FREQ_HIT      = 600;
static const unsigned int DUR_HIT       = 200;
static const unsigned int FREQ_STAND    = 400;
static const unsigned int DUR_STAND     = 300;
static const unsigned int FREQ_DOUBLE_1 = 700;
static const unsigned int FREQ_DOUBLE_2 = 900;
static const unsigned int DUR_DOUBLE_N  = 100;
static const unsigned int FREQ_WIN_1    = 880;
static const unsigned int FREQ_WIN_2    = 1100;
static const unsigned int FREQ_WIN_3    = 1320;
static const unsigned int DUR_WIN       = 100;
static const unsigned int DUR_WIN_LONG  = 150;
static const unsigned int FREQ_LOSE_1   = 660;
static const unsigned int FREQ_LOSE_2   = 440;
static const unsigned int DUR_LOSE      = 150;
static const unsigned int DUR_LOSE_2    = 200;
static const unsigned int FREQ_BUST_1   = 900;
static const unsigned int FREQ_BUST_2   = 700;
static const unsigned int FREQ_BUST_3   = 500;
static const unsigned int DUR_BUST_N    = 80;
static const unsigned int DUR_BUST_LAST = 200;
static const unsigned int FREQ_QUIT     = 300;
static const unsigned int DUR_QUIT      = 400;
static const unsigned int FREQ_BET_UP   = 1000;
static const unsigned int FREQ_BET_DOWN = 700;
static const unsigned int FREQ_NEW_HAND_1= 880;
static const unsigned int FREQ_NEW_HAND_2= 1200;
static const unsigned int DUR_NEW_N     = 150;
static const unsigned int FREQ_REBET    = 950;
static const unsigned int DUR_REBET     = 120;

void play_sound(casino_sound_t snd)
{
    if ((int)snd < 0 || (int)snd >= SOUND_COUNT) return;

    switch (snd) {
        case SOUND_DEAL:
            play_note(FREQ_DEAL, DUR_DEAL); break;
        case SOUND_HIT:
            play_note(FREQ_HIT, DUR_HIT); break;
        case SOUND_STAND:
            play_note(FREQ_STAND, DUR_STAND); break;
        case SOUND_DOUBLE:
            play_note(FREQ_DOUBLE_1, DUR_DOUBLE_N);
            play_note(FREQ_DOUBLE_2, DUR_DOUBLE_N); break;
        case SOUND_WIN:
            play_note(FREQ_WIN_1,   DUR_WIN);
            play_note(FREQ_WIN_2,   DUR_WIN);
            play_note(FREQ_WIN_3,   DUR_WIN_LONG); break;
        case SOUND_LOSE:
            play_note(FREQ_LOSE_1,  DUR_LOSE);
            play_note(FREQ_LOSE_2,  DUR_LOSE_2); break;
        case SOUND_BUST:
            play_note(FREQ_BUST_1,  DUR_BUST_N);
            play_note(FREQ_BUST_2,  DUR_BUST_N);
            play_note(FREQ_BUST_3,  DUR_BUST_LAST); break;
        case SOUND_QUIT:
            play_note(FREQ_QUIT,    DUR_QUIT); break;
        case SOUND_BET_UP:
            play_note(FREQ_BET_UP,  60);   break;
        case SOUND_BET_DOWN:
            play_note(FREQ_BET_DOWN, 60);  break;
        case SOUND_NEW_HAND:
            play_note(FREQ_NEW_HAND_1,DUR_NEW_N);
            play_note(FREQ_NEW_HAND_2,DUR_NEW_N); break;
        case SOUND_REBET:
            play_note(FREQ_REBET,   DUR_REBET); break;
        default: break;
    }
}

static struct termios orig_termios;

void tui_setup(void)
{
    struct termios term;
    tcgetattr(STDIN_FILENO, &orig_termios);
    term = orig_termios;
    term.c_lflag &= ~(ICANON | ECHO);   /* raw mode */
    term.c_cc[VMIN]  = 0;                /* non-blocking */
    term.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &term);
}

void tui_cleanup(void)
{
	tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);

	/* Close pcspkr device */
	if (beep_fd > 0) { close(beep_fd); beep_fd = -1; }

	printf("\n"); /* ensure final newline */
}

void tui_clear_screen(void)
{
    printf("\033[2J\033[H");
}

void tui_goto(int row, int col)
{
    printf("\033[%d;%df", row, col);
}

/* ───────────── Drawing Primitives ───────────── */

void tui_print(int row, int col, const char *text)
{
    tui_goto(row, col);
    printf("%s", text);
}

void tui_printf(int row, int col, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    tui_goto(row, col);
    vprintf(fmt, args);
    va_end(args);
}

void tui_hline(int row, int col, int length)
{
    for (int i = 0; i < length; i++)
        printf("\033[%d;%df\u2500", row, col + i);
}

void tui_box(int row, int col, int width, int height)
{
    /* Draw all four borders in one pass */
    static char line[256];
    memset(line, '\0', sizeof(line));

    /* Top-left corner */
    printf("\033[%d;%df\u250C", row, col);

    /* Top border */
    for (int i = 1; i < width; i++)
        printf("\033[%d;%df\u2500", row, col + i);
    /* Top-right corner */
    printf("\033[%d;%df\u2510", row, col + width);

    /* Side borders and fill rows */
    for (int r = 1; r < height; r++) {
        /* Left border */
        printf("\033[%d;%df\u2502", row + r, col);
        /* Fill across */
        for (int c = 1; c < width; c++)
            printf("\033[%d;%df ", row + r, col + c);
        /* Right border */
        printf("\033[%d;%df\u2502", row + r, col + width);
    }

    /* Bottom-left corner */
    printf("\033[%d;%df\u2514", row + height, col);

    /* Bottom border */
    for (int i = 1; i < width; i++)
        printf("\033[%d;%df\u2500", row + height, col + i);
    /* Bottom-right corner */
    printf("\033[%d;%df\u2518\n", row + height, col + width);
}

/* ───────────── Input ───────────── */

int tui_getch(void)
{
    char c;
    fd_set set;
    struct timeval tv;

    FD_ZERO(&set);
    FD_SET(STDIN_FILENO, &set);
    tv.tv_sec  = 0;
    tv.tv_usec = 50000; /* 50 ms timeout */

    if (select(STDIN_FILENO + 1, &set, NULL, NULL, &tv) > 0) {
        if (read(STDIN_FILENO, &c, 1) == 1)
            return (unsigned char)c;
    }
    return 0;
}

int tui_readch(void)
{
    char c;
    read(STDIN_FILENO, &c, 1);
    return (unsigned char)c;
}

/* ───────────── Blackjack-Specific Drawing ───────────── */

void tui_draw_card(int row, int col, const char *label, const char *symbol, int face_down)
{
    /* Card frame: 6 wide x 4 tall (ASCII approximation) */
    int w = 6, h = 4;

    /* Top border */
    printf("\033[%d;%df\u250C", row, col);
    for (int i = 1; i < w; i++)
        printf("\033[%d;%df\u2500", row, col + i);
    printf("\033[%d;%df\u2510\n", row, col + w);

    /* Middle rows */
    if (face_down) {
        /* Draw face-down card pattern */
        for (int r = 1; r < h; r++) {
            printf("\033[%d;%df\u2502", row + r, col);
            for (int c = 1; c < w; c++) {
                /* Diagonal cross-hatch pattern */
                if ((r + c) % 3 == 0)
                    printf("\033[%d;%df\u2591", row + r, col + c);
                else
                    printf("\033[%d;%df ", row + r, col + c);
            }
            printf("\033[%d;%df\u2502\n", row + r, col + w);
        }
    } else {
        /* Rank on top */
        tui_goto(row + 1, col + 1);
        printf("%s", label);

        /* Suit in middle */
        tui_goto(row + 2, col + 1);
        printf("%s", symbol);

        /* Bottom row filled */
        tui_goto(row + 3, col);
        for (int i = 0; i < w + 2; i++)
            printf("\033[%d;%df\u2500", row + 3, col + i);
    }
}

void tui_draw_hand(int row, int col, const Card *hand, int count, int hidden_index)
{
    for (int i = 0; i < count; i++) {
        int face_down = (i == hidden_index);
        char label[4];
        snprintf(label, sizeof(label), "%s", rank_label(hand[i].rank));

        const char *sym = suit_symbol(hand[i].suit);
        if (face_down)
            sym = ""; /* symbol hidden */

        tui_draw_card(row, col, label, sym, face_down);
        col += 7; /* card width + gap */
    }
}
