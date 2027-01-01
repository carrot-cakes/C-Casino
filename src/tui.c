#include "tui.h"

/* ───────────── Audio / IBM PC Speaker Beeps ───────────── */

static int beep_fd = -1;

void casino_beep(unsigned int hz, unsigned int ms)
{
	if (hz == 0 || ms == 0) return;       /* no-op for silence      */

	if (beep_fd < 0) {
		beep_fd = open("/dev/pcspkr", O_WRONLY | O_NONBLOCK);
	}
	if (beep_fd >= 0) {
		ioctl(beep_fd, SNDCTL_TIMER_RATE, hz);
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

typedef struct { const Note notes[3]; int count; } SoundSeq;
#define N(f,d) {(f),(d)}

static const SoundSeq SOUNDS[] = {{
    [SOUND_DEAL]     = { {{N(800,150)}} },   // card deal thunk          
    [SOUND_HIT]      = { {{N(600,200)}} },   // draw a card              
    [SOUND_STAND]    = { {{N(400,300)}} },   // low thud                 
    [SOUND_DOUBLE]   = { {{N(700,100), N(900,100)}}, 2 }, // ascending ding-ding
    [SOUND_WIN]      = { {{N(880,100), N(1100,100), N(1320,150)}}, 3 }, // rising triad
    [SOUND_LOSE]     = { {{N(660,150), N(440,200)}}, 2 },
    [SOUND_BUST]     = { {{N(900,80), N(700,80), N(500,200)}}, 3 }, // harsh falling buzz
    [SOUND_QUIT]     = { {{N(300,400)}} },   // long low fade            
    [SOUND_BET_UP]   = { {{N(1000,60)}} },   // sharp high click         
    [SOUND_BET_DOWN] = { {{N(700,60)}} },    // slightly lower click     
    [SOUND_NEW_HAND] = { {{N(880,150), N(1200,150)}}, 2 },
    [SOUND_REBET]    = { {{N(950,120)}} },
}};

void play_sound(casino_sound_t snd)
{
    if ((int)snd < 0 || (int)snd >= SOUND_COUNT) return;
    const SoundSeq *seq = &SOUNDS[snd];
    for (int i = 0; i < seq->count; i++) {
        play_note(seq->notes[i].freq, seq->notes[i].dur);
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
