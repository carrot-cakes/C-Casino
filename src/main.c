#include "blackjack.h"
#include "tui.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/* ───────────── Constants ───────────── */

#define SCREEN_W     64
#define SCREEN_H     23
#define BOX_ROW      1
#define BOX_COL      2

#define CARD_DRAW_Y  7    /* row where dealer cards start rendering       */
#define PLAYER_CARD_Y 15  /* row where player cards start rendering     */
#define CARD_X        8   /* column offset for card grid                */
#define CARD_SPACING  9   /* columns between each card                    */

/* Card visual dimensions (in terminal cells) */
#define CV_WIDTH   7
#define CV_HEIGHT  5
#define CV_GAP     10

/* ───────────── Rendering Helpers ───────────── */

static void render_card(int row, int col, const Card *card, int face_down)
{
    printf("\033[%d;%df\u250C", row, col);          /* top-left corner      */
    for (int i = 1; i < CV_WIDTH; i++)               /* top border           */
        printf("\u2500");
    printf("\u2510\n");                               /* top-right corner + newline   */

    if (face_down) {
        /* Face-down card: cross-hatch pattern */
        for (int r = 1; r < CV_HEIGHT - 1; r++) {
            printf("\033[%d;%df\u2502", row + r, col); /* left border     */
            for (int c = 1; c < CV_WIDTH; c++) {
                if ((r + c) % 4 == 0)
                    printf("\033[%d;%df\u2592", row + r, col + c); /* medium shade */
                else
                    printf(" ");
            }
            printf("\u2502\n");                       /* right border       */
        }
    } else {
        const char *rank_str = rank_label(card->rank);
        int len = strlen(rank_str);

        tui_goto(row + 1, col + (CV_WIDTH - len) / 2);
        printf("%s", rank_str);                      /* rank in center-top   */

        const char *sym = suit_symbol(card->suit);
        tui_goto(row + 2, col + (CV_WIDTH - 1) / 2);
        printf("%s", sym);                            /* suit symbol          */

        for (int r = CV_HEIGHT - 3; r < CV_HEIGHT - 1; r++) {
            printf("\033[%d;%df\u2591", row + r, col);
            for (int c = 1; c < CV_WIDTH; c++)
                printf(" ");
            printf("\n");
        }
    }

    /* Bottom border */
    printf("\033[%d;%df\u2514", row + CV_HEIGHT - 1, col);
    for (int i = 1; i < CV_WIDTH; i++)
        printf("\u2500");
    printf("\u2518\n");                              /* bottom-right corner  */
}

static void render_cards_row(const char *label, int label_row, const Card *cards,
                             int count, int hidden_idx, int start_y)
{
    tui_goto(label_row, CARD_X);
    printf("%s:", label);

    for (int i = 0; i < count; i++) {
        int face_down = (i == hidden_idx && hidden_idx >= 0);
        render_card(start_y + i * CV_HEIGHT, CARD_X, &cards[i], face_down);
    }
}

/* ───────────── Rendering ───────────── */

static void render_header(Blackjack *bj)
{
    tui_box(BOX_ROW, BOX_COL, SCREEN_W, SCREEN_H);

    /* Title bar */
    tui_printf(BOX_ROW + 1, BOX_COL + 22, "\u2663 \u2666 BLACKJACK \u2665 \u2663");

    /* Dealer section label and value */
    int dr = BOX_ROW + 4;
    tui_goto(dr, BOX_COL + 3);
    printf("DEALER:");

    if (bj->dealer.is_busted) {
        tui_goto(dr + 1, BOX_COL + 3);
        printf("\u2500\u2500 %d", bj->dealer.value);
    } else if (bj->state == STATE_RESULT || bj->hidden_card < 0) {
        tui_goto(dr + 1, BOX_COL + 3);
        printf("\u2500\u2500 %d", bj->dealer.value);
    } else {
        int first_val = rank_value(bj->dealer.cards[0].rank);
        tui_goto(dr + 1, BOX_COL + 3);
        printf("\u2500\u2500 %d+?", first_val);
    }

    /* Player section label and value */
    int pr = dr + (bj->dealer.count > 4 ? 6 : 4) * CV_HEIGHT / 2;
    if (pr < CARD_X + 8) pr = CARD_X + 8;           /* ensure below dealer   */
    tui_goto(pr, BOX_COL + 3);
    printf("PLAYER:");
    tui_goto(pr + 1, BOX_COL + 3);
    printf("\u2500\u2500 %d", bj->player.value);

    /* Balance & Bet info line */
    tui_printf(dr + 4, BOX_COL + 3, "Balance: $%d   |   Current bet: $%d%s",
               bj->balance, bj->bet,
               (bj->action == ACTION_DOUBLE) ? " [DOUBLED]" : "");

    /* Message display area */
    int msg_row = pr + CV_HEIGHT;
    if (msg_row > SCREEN_H - 6) msg_row = SCREEN_H - 6;
    tui_goto(msg_row, BOX_COL + 10);
    printf("%s", bj->message);

    /* Render dealer cards row */
    render_cards_row("DEALER", dr + 2, bj->dealer.cards,
                     bj->dealer.count, bj->hidden_card, CARD_DRAW_Y);

    /* Render player cards row below */
    int pcard_y = CARD_DRAW_Y + (bj->dealer.count * CV_HEIGHT / 2) + 4;
    if (pcard_y < CARD_X + 8) pcard_y += 3;
    render_cards_row("PLAYER", pcard_y - 6, bj->player.cards,
                     bj->player.count, -1, pcard_y);

    /* Action buttons at bottom of box */
    tui_goto(SCREEN_H - 3, BOX_COL + 5);
    switch (bj->state) {
        case STATE_BETTING:
            printf("[D]EAL  [R]EBET ($%d)", bj->bet);
            break;
        case STATE_PLAYER_TURN:
            printf("[H]IT   [S]TAND   [D]OUBLE");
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
            printf("[?] ...");
            break;
    }

    /* Status indicator */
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

            if (ch == '\x1b') {                       /* ESC → quit             */
                running = 0;
                break;
            }

            switch (bj.state) {
                case STATE_BETTING:
                    if (ch == 'd' || ch == 'D') {
                        bj_deal(&bj);
                        result_applied   = 0;
                        round_ended      = 0;
                    } else if (ch == 'r' || ch == 'R') {
                        snprintf(bj.message, sizeof(bj.message), "Rebetting $%d.", bj.bet);
                        bj_deal(&bj);                   /* same bet             */
                        result_applied   = 0;
                        round_ended      = 0;
                    } else if (ch == 'a' || ch == 'A' ||
                               ch == 'z' || ch == 'Z') {
                        adjust_bet(&bj, ch);
                    }
                    break;

                case STATE_PLAYER_TURN:
                    if (ch == 'h' || ch == 'H') {
                        int busted = bj_hit(&bj);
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
                        result_applied   = 1;            /* mark so next input doesn't double-stand*/
                        round_ended      = 0;
                    } else if (ch == 'd' || ch == 'D') {
                        int doubled = bj_double(&bj);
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
                        if (bj.balance < MIN_BET) {
                            snprintf(bj.message, sizeof(bj.message), "Game Over! No more money.");
                            bj_fresh_game(&bj);
                            save_balance(CASINO_DEFAULT_SAVE, bj.balance);
                        } else {
                            bj_new_round(&bj);
                        }
                    } else if ((ch == 'q' || ch == 'Q')) {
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

        /* Dealer turn animation cycle */
        if (bj.state == STATE_DEALER_TURN) {
            int new_card_drawn     = 0;
            const char *eval_result = NULL;

            /* Step A: draw one card if needed */
            if (!dealer_draw_pending && bj.dealer.value < 17) {
                Card drawn = deck_draw(&bj.deck);
                if (drawn.rank != RANK_2 || drawn.suit != SUIT_CLUBS) {   /* not sentinel    */
                    bj.dealer.cards[bj.dealer.count++] = drawn;
                    bj.dealer.value                  = bj_hand_value(&bj.dealer);
                    snprintf(bj.message, sizeof(bj.message), "Dealer draws %s (%d).",
                             rank_label(drawn.rank), bj.dealer.value);
                    new_card_drawn                 = 1;
                    dealer_draw_pending            = 1;
                }
            }

            /* Step B: evaluate result — only if no card was just drawn this cycle*/
            if (!new_card_drawn && !round_ended) {
                eval_result    = bj_evaluate_result(&bj);
                if (eval_result != NULL) {
                    /* Apply balance adjustments */
                    if      (bj.player.is_busted)          { bj.balance -= bj.bet;
                        snprintf(bj.message, sizeof(bj.message), "You BUST! Dealer wins."); }
                    else if (bj.dealer.value > 21)         {
                        int win = bj.bet; bj.balance += win;
                        snprintf(bj.message, sizeof(bj.message), "Dealer busts ($%d won).", win); }
                    else if (bj.player.is_blackjack        ) {
                        int w = (int)(bj.bet * 1.5); bj.balance += w;
                        snprintf(bj.message, sizeof(bj.message), "BLACKJACK! (+$%d)", w); }
                    else if (bj.player.value  > bj.dealer.value) { bj.balance += bj.bet;
                        snprintf(bj.message, sizeof(bj.message), "You win! (+$%d)", bj.bet); }
                    else if (bj.player.value  < bj.dealer.value) { bj.balance -= bj.bet;
                        snprintf(bj.message, sizeof(bj.message), "Dealer wins. (-$%d)", bj.bet); }
                    else {
                        /* Push — no balance change */
                        snprintf(bj.message, sizeof(bj.message), "%s", eval_result);
                    }
                    bj.state                   = STATE_RESULT;
                    result_applied           = 1;
                    round_ended              = 1;
                }
            }

            usleep(200000);                             /* ~250ms per card cycle     */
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
