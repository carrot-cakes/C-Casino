#include "blackjack.h"
#include "tui.h"

#ifndef _SOUND_CARD_H
#define _SOUND_CARD_H 1
#endif

#ifndef __USE_UNIX98
#define __USE_UNIX98
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>

/* ───────────── Constants ───────────── */

#define SCREEN_W     64
#define SCREEN_H     23
#define BOX_ROW      1
#define BOX_COL      2



/* ───────────── Rendering Helpers ───────────── */

/** Draw a simple inline card box like "[A♠]" or "[# ]".
 * Compact single-line cards — easy to scan quickly in TUI.      */
static void draw_inline_card(int row, int col, const Card *card, int face_down)
{
    if (face_down) {
        /* Simple hidden card: just [# ] — clean and readable */
        tui_goto(row, col);
        printf("[#  ]");
    } else {
        const char *rank_str = rank_label(card->rank);
        const char *suit_sym = suit_symbol(card->suit);

        tui_goto(row, col);
        printf("[%s%s]", rank_str, suit_sym);          /* "[A♠]" or "[10♦]"     */
    }
}

/** Render a row of cards horizontally starting at (row, col).
 * Cards spaced every 6 columns — enough for "[AK]\u25a0" and "[10\u2666]".   */
static void render_card_row(const char *label, int label_row,
                            const Card *cards, int count,
                            int hidden_idx, int start_col)
{
    /* Print the section label */
    tui_goto(label_row, start_col - 2);
    printf("%s:", label);

    /* Draw each card in sequence with compact spacing between them */
    for (int i = 0; i < count; i++) {
        draw_inline_card(label_row + 1, start_col + i * 6,
                         &cards[i],
                         (i == hidden_idx && hidden_idx >= 0));
    }
}

/* ───────────── Rendering ───────────── */

/** Main screen renderer - draws everything on one pass. */
static void render_header(Blackjack *bj)
{
    tui_box(BOX_ROW, BOX_COL, SCREEN_W, SCREEN_H);

    /* ── Title bar (row 2) ── */
    tui_printf(BOX_ROW + 1, BOX_COL + 20,
               "\u2663 \u2666 BLACKJACK \u2665 \u2663");

    int cur_y = BOX_ROW + 4;                          /* current drawing row       */

    /* ── Dealer section ── */
    render_card_row("DEALER", cur_y,
                    bj->dealer.cards, bj->dealer.count,
                    bj->hidden_card, BOX_COL + 3);

    /* Show dealer value below the cards.
     * While dealing or while a card is still hidden: show first-card value only.
     * After reveal / result: show full hand value.                           */
    if ((bj->dealer.is_busted || bj->hidden_card < 0) &&
        !(bj->state != STATE_RESULT)) {
        tui_goto(cur_y + 4, BOX_COL + 15);
        printf("Value: %d", bj->dealer.value);
    } else {
        int first_val = rank_value(bj->dealer.cards[0].rank);
        tui_goto(cur_y + 4, BOX_COL + 15);
        printf("Value: %d+? (hidden card)", first_val);
    }

    cur_y += 6;                                       /* move down past dealer cards */

    /* ── Player section ── */
    render_card_row("PLAYER", cur_y,
                    bj->player.cards, bj->player.count,
                    -1, BOX_COL + 3);                   /* player cards always visible   */

    if (bj->player.is_busted) {
        tui_goto(cur_y + 4, BOX_COL + 15);
        printf("Value: %d X BUST!", bj->player.value);
    } else {
        tui_goto(cur_y + 4, BOX_COL + 15);
        printf("Value: %d", bj->player.value);
    }

    cur_y += 6;                                       /* move down past player cards   */

    /* ── Balance / Bet info line ── */
    tui_printf(cur_y, BOX_COL + 3,
               "Balance: $%d   |   Current bet: $%d",
               bj->balance, bj->bet);             

    if (bj->action == ACTION_DOUBLE) {
        printf(" [DOUBLED]");                        
    } else if (bj->state == STATE_BETTING) {
        printf("\tPlace your bet.");                  /* betting hint                   */
    }

    cur_y += 2;                                       /* move down for message          */

    /* ── Message area ── */
    tui_goto(cur_y + 1, BOX_COL + 5);
    printf("%s", bj->message);                      /* result / status text           */

    /* ── Action buttons at bottom ── */
    int btn_row = SCREEN_H - 4;
    tui_goto(btn_row, BOX_COL + 6);
    switch (bj->state) {
        case STATE_BETTING:
            printf("[D]EAL   [R]EBET ($%d)", bj->bet);
            break;
        case STATE_PLAYER_TURN:
            if (!bj->player.is_busted)              
                printf("[H]IT   [S]TAND   [D]OUBLE");
            else
                printf("BUST! Dealer wins.");          /* player already busted           */
            break;
        case STATE_DEALER_TURN:
            printf("Dealer is playing...");
            break;
        case STATE_RESULT:
            if (bj->balance < MIN_BET)
                printf("[N]EW GAME  [Q]UIT");         
            else
                printf("[N]EW HAND  [Q]UIT");          
            break;
        default:
            printf("... waiting ...");                  
            break;
    }

    /* ── Bottom status bar ── */
    tui_goto(SCREEN_H - 1, BOX_COL + 3);
    printf("\u2502 Press ESC to quit at any time. \u2502 ");
}

/* ───────────── Bet Adjustment ───────────── */

static void adjust_bet(Blackjack *bj, char input)
{
    if (input == 'd' || input == 'D') {
        if (bj->bet * 2 <= bj->balance)
            bj->bet *= 2;
    } else if (input == 's' || input == 'S') {
        if (bj->bet > MIN_BET)
            bj->bet /= 2;
        if (bj->bet < MIN_BET) bj->bet = MIN_BET;
    } else if (input == 'a' || input == 'A') {
        bj->bet += 10;
        if (bj->bet > MAX_BET || bj->bet > bj->balance)
            bj->bet = bj->balance;
    } else if (input == 'z' || input == 'Z') {
        bj->bet -= 10;
        if (bj->bet < MIN_BET) bj->bet = MIN_BET;
    }

    snprintf(bj->message, sizeof(bj->message), "Bet adjusted to $%d", bj->bet);
}

/* ───────────── Main Game Loop ───────────── */

int main(void)
{
    Blackjack bj;

    /* Ensure the save directory exists */
    mkdir("~/.config/casino", 0755);

    /* Try loading saved balance first */
    int starting_balance = INITIAL_BALANCE;
    const char *save_path = getenv("CASINO_SAVE_PATH");
    if (!save_path) save_path = CASINO_DEFAULT_SAVE;
    FILE *sf = fopen(save_path, "r");
    if (sf) {
        unsigned short checksum_in, value_in;
        if (fscanf(sf, "%hu\n%hu\n", &value_in, &checksum_in) == 2) {
            /* Verify anti-cheat: sum of digits check */
            unsigned short expected = 0;
            for (unsigned short tmp = value_in; tmp > 0; tmp /= 10)
                expected += tmp % 10;
            expected &= 0xFFFF;                          /* keep in range       */
            if (expected == checksum_in && value_in <= INITIAL_BALANCE * 3) {
                starting_balance = (int)value_in;          /* valid saved balance */
            } else {
                fprintf(stderr, "CASINO WARNING: Invalid save data (%hu/%hu), using default.\n",
                        value_in, checksum_in);
            }
        }
        fclose(sf);
    }

    bj_init(&bj, starting_balance);

    tui_setup();
    tui_clear_screen();

    // Open pcspkr device for beeps (mimics IBM PC speaker)
    extern int beep_fd;
    if (beep_fd < 0) {
        beep_fd = open("/dev/pcspkr", O_WRONLY | O_NONBLOCK);
    }

    int running     = 1;
    char prev_input = 0;

    /* Dealer turn timing */
    int dealer_draw_pending   = 0;                   /* prevents double-draws      */
    int result_applied        = 0;                   /* ensures one balance adj/eval cycle*/
    int round_ended           = 0;                   /* flag: this iteration ended a round */

    while (running) {
        /* ── Input processing phase ── */
        while (prev_input || (prev_input = tui_getch())) {
            int ch = prev_input;
            prev_input = 0;

            if (ch == '\x1b') {                       /* ESC — quit             */
                play_sound(SOUND_QUIT);
                running = 0;
                break;
            }

            switch (bj.state) {
                case STATE_BETTING:
                    if (ch == 'd' || ch == 'D') {
                        bj_deal(&bj);
                        play_sound(SOUND_DEAL);
                        result_applied   = 0;
                        round_ended      = 0;
                    } else if (ch == 'r' || ch == 'R') {
                        snprintf(bj.message, sizeof(bj.message), "Rebetting $%d.", bj.bet);
                        bj_deal(&bj);                   /* same bet             */
                        play_sound(SOUND_REBET);
                        result_applied   = 0;
                        round_ended      = 0;
                    } else if (ch == 'a' || ch == 'A' ||
                               ch == 'z' || ch == 'Z') {
                        adjust_bet(&bj, ch);
                        play_sound(ch == 'a' || ch == 'A' ? SOUND_BET_UP : SOUND_BET_DOWN);
                    }
                    break;

                case STATE_PLAYER_TURN:
                    if (ch == 'h' || ch == 'H') {
                        int busted = bj_hit(&bj);
                        play_sound(busted ? SOUND_BUST : SOUND_HIT);
                        if (busted) {
                            /* Player busted — dealer turn auto-triggers after anim. delay */
                            prev_input     = 0;          /* let render cycle handle transition   */
                            result_applied = 0;
                            round_ended    = 0;
                        } else {
                            result_applied   = 1;        /* no state change → skip re-eval      */
                            round_ended      = 0;
                        }
                    } else if ((ch == 's' || ch == 'S') && !result_applied) {
                        bj_stand(&bj);
                        play_sound(SOUND_STAND);
                        result_applied   = 1;            /* mark so next input doesn't double-stand*/
                        round_ended      = 0;
                    } else if (ch == 'd' || ch == 'D') {
                        int doubled = bj_double(&bj);
                        play_sound(SOUND_DOUBLE);
                        if (doubled) {
                            prev_input     = 0;          /* let dealer animation take over       */
                            result_applied = 0;
                            round_ended    = 0;
                        } else {
                            result_applied = 1;
                            round_ended    = 0;
                        }
                    }
                    break;

                case STATE_DEALER_TURN:
                    /* Only handle actual input keys, not auto-cycles.
                     * Auto-draws happen in the render phase below via usleep loop.*/
                    if (!prev_input || ch == 'h' || ch == 'H') {
                        prev_input = 0;                  /* consumed              */
                    }
                    /* Don't act on other keys during dealer turn — let animation play out   */
                    break;

                case STATE_RESULT:
                    result_applied   = 1;               /* prevent re-adjustments     */
                    round_ended      = 1;               /* flag this is a fresh state    */

                    if (ch == 'n' || ch == 'N') {
                        play_sound(SOUND_NEW_HAND);
                        if (bj.balance < MIN_BET) {
                            snprintf(bj.message, sizeof(bj.message), "Game Over! No more money.");
                            bj_fresh_game(&bj);
                            save_balance(CASINO_DEFAULT_SAVE, bj.balance);
                        } else {
                            bj_new_round(&bj);
                        }
                    } else if ((ch == 'q' || ch == 'Q')) {
                        play_sound(SOUND_QUIT);
                        running   = 0;
                        result_applied = 1;               /* prevent extra saves      */
                    }
                    break;

                default:
                    break;
            }
        }                                                /* end input processing    */

        /* ── Render phase ── */
        tui_clear_screen();
        render_header(&bj);
        fflush(stdout);

    /* Dealer turn animation cycle.
     * Each iteration draws ONE card (if needed), then evaluates,
     * with a brief delay between each draw for readability.          */
    if (bj.state == STATE_DEALER_TURN) {
        int new_card_drawn = 0;

        /* Step A — draw one card only when we haven't already drawn this cycle
         * AND the dealer still needs to hit (< 17).                         */
        if (!dealer_draw_pending && bj.dealer.value < 17) {
            Card drawn = deck_draw(&bj.deck);
            if (drawn.rank != RANK_2 || drawn.suit != SUIT_CLUBS) {   /* not sentinel */
                bj.dealer.cards[bj.dealer.count++] = drawn;
                bj.dealer.value                    = bj_hand_value(&bj.dealer);
                snprintf(bj.message, sizeof(bj.message), "Dealer draws %s (%d).",
                         rank_label(drawn.rank), bj.dealer.value);
                new_card_drawn                     = 1;
                dealer_draw_pending                = 1;
            }
        } else {
            /* Value is already >= 17 or we just drew — check if done.     */
            if (!new_card_drawn && !round_ended) {
                const char *eval_result = NULL;

                eval_result    = bj_evaluate_result(&bj);
                if (eval_result != NULL) {
                    /* Apply balance adjustments (once per round)              */
                    if      (bj.player.is_busted)          { bj.balance -= bj.bet;
                        snprintf(bj.message, sizeof(bj.message), "You BUST! Dealer wins.");
                        play_sound(SOUND_BUST); }
                    else if (bj.dealer.value > 21)         {
                        int win = bj.bet; bj.balance += win;
                        snprintf(bj.message, sizeof(bj.message), "Dealer busts ($%d won).", win);
                        play_sound(SOUND_WIN); }
                    else if (bj.player.is_blackjack        ) {
                        int w = (int)(bj.bet * 1.5); bj.balance += w;
                        snprintf(bj.message, sizeof(bj.message), "BLACKJACK! (+$%d)", w);
                        play_sound(SOUND_WIN); }
                    else if (bj.player.value  > bj.dealer.value) { bj.balance += bj.bet;
                        snprintf(bj.message, sizeof(bj.message), "You win! (+$%d)", bj.bet);
                        play_sound(SOUND_WIN); }
                    else if (bj.player.value  < bj.dealer.value) { bj.balance -= bj.bet;
                        snprintf(bj.message, sizeof(bj.message), "Dealer wins. (-$%d)", bj.bet);
                        play_sound(SOUND_LOSE); }
                    else {
                        /* Push — no balance change */
                        snprintf(bj.message, sizeof(bj.message), "%s", eval_result);
                        play_sound(SOUND_STAND);   // push = neutral sound
                    }
                    bj.state                   = STATE_RESULT;
                    result_applied           = 1;
                    round_ended              = 1;
                }
            } else {
                round_ended    = 0;   /* reset so we don't get stuck          */
            }
        }

        usleep(250000);                             /* ~250ms per card cycle     */
        dealer_draw_pending    = 0;                 /* reset for next draw         */
        } else {
            usleep(10000);                              /* short idle sleep             */
        }
    }                                                /* end main loop               */

    /* Save final balance to disk with checksum (anti-cheat) */
    const char *save_path_final = getenv("CASINO_SAVE_PATH");
    if (!save_path_final) save_path_final = CASINO_DEFAULT_SAVE;
    save_balance(save_path_final, bj.balance);

    tui_cleanup();
    printf("\nThanks for playing! Final balance: $%d\n", bj.balance);

    return 0;
}
