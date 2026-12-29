#define _POSIX_C_SOURCE 199309L
#include "blackjack.h"
#include "tui.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/* ───────────── Constants ───────────── */

#define SCREEN_W 60
#define SCREEN_H 22
#define BOX_ROW  1
#define BOX_COL  2

/* ───────────── Rendering ───────────── */

static void render_header(Blackjack *bj)
{
    tui_box(BOX_ROW, BOX_COL, SCREEN_W, SCREEN_H);

    /* Title */
    tui_printf(BOX_ROW + 1, BOX_COL + 20, "\u2663 \u2666 BLACKJACK \u2665 \u2663");

    /* Dealer section */
    int dr = BOX_ROW + 4;
    tui_goto(dr, BOX_COL + 3);
    printf("DEALER:");
    if (bj->dealer.is_busted) {
        tui_goto(dr + 1, BOX_COL + 3);
        printf("\u2500\u2500 %d", bj->dealer.value);
    } else {
        /* Show value only when hidden card is revealed */
        if (bj->state == STATE_RESULT || bj->hidden_card == -1) {
            tui_goto(dr + 1, BOX_COL + 3);
            printf("\u2500\u2500 %d", bj->dealer.value);
        } else {
            /* Show first card value + hidden */
            int first_val = rank_value(bj->dealer.cards[0].rank);
            tui_goto(dr + 1, BOX_COL + 3);
            printf("\u2500\u2500 %d+?", first_val);
        }
    }

    /* Player section */
    int pr = dr + bj->dealer.count + 2;
    tui_goto(pr, BOX_COL + 3);
    printf("PLAYER:");
    if (bj->player.is_busted) {
        tui_goto(pr + 1, BOX_COL + 3);
        printf("\u2500\u2500 %d", bj->player.value);
    } else {
        tui_goto(pr + 1, BOX_COL + 3);
        printf("\u2500\u2500 %d", bj->player.value);
    }

    /* Balance & Bet */
    tui_printf(dr + 4, BOX_COL + 3, "Balance: $%d   Bet: $%d", bj->balance, bj->bet);

    /* Message */
    tui_printf(pr + 4, BOX_COL + 3, "%s", bj->message);

    /* Action buttons */
    tui_goto(pr + 6, BOX_COL + 3);
    switch (bj->state) {
        case STATE_BETTING:
            printf("[D]EAL  [R]EBET ($%d)", bj->bet);
            break;
        case STATE_PLAYER_TURN:
            printf("[H]IT   [S]TAND   [D]OUBLE");
            break;
        case STATE_RESULT:
            printf("[N]EW HAND  [Q]UIT");
            break;
        default:
            printf("...");
            break;
    }

    /* Status indicator */
    tui_goto(BOX_ROW + SCREEN_H - 1, BOX_COL + 3);
    printf("Press ESC to quit at any time.");
}

/* ───────────── Bet Adjustment ───────────── */

static void adjust_bet(Blackjack *bj, char input)
{
    if (input == 'd' || input == 'D') {
        if (bj->bet * 2 <= bj->balance) {
            bj->bet *= 2;
        }
    } else if (input == 's' || input == 'S') {
        if (bj->bet > MIN_BET) {
            bj->bet /= 2;
            /* Round to nearest nice number */
            if (bj->bet < MIN_BET) bj->bet = MIN_BET;
        }
    } else if (input == 'a' || input == 'A') {
        bj->bet += 10;
        if (bj->bet > MAX_BET || bj->bet > bj->balance)
            bj->bet = bj->balance;
    } else if (input == 'z' || input == 'Z') {
        bj->bet -= 10;
        if (bj->bet < MIN_BET) bj->bet = MIN_BET;
    }

    snprintf(bj->message, sizeof(bj->message), "Bet: $%d", bj->bet);
}

/* ───────────── Main Game Loop ───────────── */

int main(void)
{
    Blackjack bj;
    bj_init(&bj, INITIAL_BALANCE);

    tui_setup();
    tui_clear_screen();

    int running = 1;
    char prev_input = 0;

    while (running) {
        /* Process all queued input */
        while (prev_input || (prev_input = tui_getch())) {
            int ch = prev_input;
            prev_input = 0;

            if (ch == '\x1b') { /* ESC */
                running = 0;
                break;
            }

            switch (bj.state) {
                case STATE_BETTING:
                    if (ch == 'd' || ch == 'D') {
                        bj_deal(&bj);
                    } else if (ch == 'r' || ch == 'R') {
                        bj.state = STATE_PLAYER_TURN;
                        snprintf(bj.message, sizeof(bj.message), "Rebetting $%d. Dealer's turn...", bj.bet);
                        /* Simulate deal with same bet */
                        bj_deal(&bj);
                    } else if (ch == 'a' || ch == 'A' || ch == 'z' || ch == 'Z') {
                        adjust_bet(&bj, ch);
                    }
                    break;

                case STATE_PLAYER_TURN:
                    if (ch == 'h' || ch == 'H') {
                        bj_hit(&bj);
                    } else if (ch == 's' || ch == 'S') {
                        bj_stand(&bj);
                    } else if (ch == 'd' || ch == 'D') {
                        /* Double down */
                        int doubled = bj_double(&bj);
                        if (doubled) {
                            /* Dealer plays, then result */
                            bj_dealer_play(&bj);
                        }
                    }
                    break;

                case STATE_DEALER_TURN:
                    /* Auto-play dealer — just wait for animation to finish */
                    usleep(200000); /* 200ms between dealer draws */
                    if (bj.state == STATE_DEALER_TURN) {
                        /* Check if we should continue dealing */
                        if (bj.dealer.value < 17 && bj.dealer.count > 0) {
                            bj.dealer.cards[bj.dealer.count++] = deck_draw(&bj.deck);
                            bj.dealer.value = bj_hand_value(&bj.dealer);
                            snprintf(bj.message, sizeof(bj.message), "Dealer draws... (%d)", bj.dealer.value);
                        } else {
                            /* Dealer done */
                            const char *result = bj_evaluate(&bj);
                            /* Apply winnings/losses */
                            if (bj.player.is_busted) {
                                bj.balance -= bj.bet;
                            } else if (bj.dealer.is_busted) {
                                bj.balance += bj.bet;
                            } else if (bj.player.is_blackjack && !bj.dealer.is_blackjack) {
                                bj.balance += (int)(bj.bet * 1.5);
                            } else if (bj.player.value > bj.dealer.value) {
                                bj.balance += bj.bet;
                            } else if (bj.player.value < bj.dealer.value) {
                                bj.balance -= bj.bet;
                            }
                            /* Push = no change */

                            snprintf(bj.message, sizeof(bj.message), "%s  Balance: $%d", result, bj.balance);
                            bj.state = STATE_RESULT;
                        }
                    }
                    break;

                case STATE_RESULT:
                    if (ch == 'n' || ch == 'N') {
                        if (bj.balance < MIN_BET) {
                            snprintf(bj.message, sizeof(bj.message), "Game Over! No more money.");
                            /* Fresh start */
                            bj_fresh_game(&bj);
                        } else {
                            bj_new_round(&bj);
                        }
                    } else if (ch == 'q' || ch == 'Q') {
                        running = 0;
                    }
                    break;

                default:
                    break;
            }
        }

        /* Clear and re-render */
        tui_clear_screen();
        render_header(&bj);
        fflush(stdout);

        /* Small delay for dealer animation */
        if (bj.state == STATE_DEALER_TURN) {
            usleep(50000); /* 50ms between renders */
        }
    }

    tui_cleanup();
    printf("\nThanks for playing! Final balance: $%d\n", bj.balance);

    return 0;
}
