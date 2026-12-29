#include "blackjack.h"
#include <stdio.h>
#include <string.h>

/* ───────────── Core Game Logic ───────────── */

void bj_init(Blackjack *bj, int starting_balance)
{
    memset(bj, 0, sizeof(*bj));
    bj->deck     = deck_create();
    bj->balance  = (starting_balance > 0) ? starting_balance : INITIAL_BALANCE;
    bj->bet      = MIN_BET;
    bj->state    = STATE_BETTING;
    bj->action   = ACTION_NONE;
    bj->message[0] = '\0';
}

int bj_hand_value(const Hand *hand)
{
    int value = 0;
    int aces  = 0;

    for (int i = 0; i < hand->count; i++) {
        if (hand->cards[i].rank == RANK_ACE) {
            aces++;
            value += 11;
        } else {
            value += rank_value(hand->cards[i].rank);
        }
    }

    /* Reduce Aces from 11 to 1 while over 21 */
    while (value > 21 && aces > 0) {
        value -= 10;
        aces--;
    }

    return value;
}

void bj_deal(Blackjack *bj)
{
    /* Clear previous hands */
    bj->dealer.count = 0;
    bj->player.count = 0;
    bj->dealer.is_blackjack   = 0;
    bj->player.is_blackjack   = 0;
    bj->dealer.is_busted      = 0;
    bj->player.is_busted      = 0;
    bj->hidden_card           = 1; /* second card is hidden */

    /* Deal: player, dealer(hidden), player, dealer(visible) */
    bj->player.cards[bj->player.count++] = deck_draw(&bj->deck);
    bj->dealer.cards[bj->dealer.count++] = deck_draw(&bj->deck);
    bj->player.cards[bj->player.count++] = deck_draw(&bj->deck);
    bj->dealer.cards[bj->dealer.count++] = deck_draw(&bj->deck);

    /* Calculate values */
    bj->dealer.value  = bj_hand_value(&bj->dealer);
    bj->player.value  = bj_hand_value(&bj->player);

    /* Check for natural blackjack */
    if (bj->player.count == 2 && bj->player.value == 21) {
        bj->player.is_blackjack = 1;
    }
    if (bj->dealer.count == 2 && bj->dealer.value == 21) {
        bj->dealer.is_blackjack = 1;
    }

    /* Move to player turn */
    bj->state = STATE_PLAYER_TURN;
    snprintf(bj->message, sizeof(bj->message), "What's your move?");
}

int bj_hit(Blackjack *bj)
{
    if (bj->state != STATE_PLAYER_TURN)
        return 0;

    /* Show the hidden card before drawing */
    bj->hidden_card = -1;

    bj->player.cards[bj->player.count++] = deck_draw(&bj->deck);
    bj->player.value = bj_hand_value(&bj->player);

    if (bj->player.value > 21) {
        bj->player.is_busted = 1;
        bj->state = STATE_RESULT;
        snprintf(bj->message, sizeof(bj->message), "BUST! You went over 21.");
    } else {
        snprintf(bj->message, sizeof(bj->message), "You drew %s.", rank_label(bj->player.cards[bj->player.count - 1].rank));
    }

    return bj->player.is_busted;
}

void bj_stand(Blackjack *bj)
{
    if (bj->state != STATE_PLAYER_TURN)
        return;

    /* Show hidden card */
    bj->hidden_card = -1;
    bj->state = STATE_DEALER_TURN;
    snprintf(bj->message, sizeof(bj->message), "Dealer's turn...");
}

int bj_double(Blackjack *bj)
{
    if (bj->state != STATE_PLAYER_TURN)
        return 0;

    /* Double the bet */
    bj->bet *= 2;
    bj->hidden_card = -1;

    /* Draw exactly one card */
    bj->player.cards[bj->player.count++] = deck_draw(&bj->deck);
    bj->player.value = bj_hand_value(&bj->player);

    if (bj->player.value > 21) {
        bj->player.is_busted = 1;
    }

    /* Move straight to dealer + result */
    bj->state = STATE_DEALER_TURN;
    snprintf(bj->message, sizeof(bj->message), "Doubled down! Dealer's turn...");

    return 1;
}

void bj_dealer_play(Blackjack *bj)
{
    /* Reveal hidden card */
    bj->hidden_card = -1;
    bj->dealer.value = bj_hand_value(&bj->dealer);

    snprintf(bj->message, sizeof(bj->message), "Dealer draws...");

    /* Dealer hits on 16 or less, stands on 17+ */
    while (bj->dealer.value < 17) {
        bj->dealer.cards[bj->dealer.count++] = deck_draw(&bj->deck);
        bj->dealer.value = bj_hand_value(&bj->dealer);
        snprintf(bj->message, sizeof(bj->message), "Dealer has %d.", bj->dealer.value);
    }

    if (bj->dealer.value > 21) {
        bj->dealer.is_busted = 1;
    }

    /* Evaluate result */
    const char *result = bj_evaluate(bj);
    snprintf(bj->message, sizeof(bj->message), "%s", result);
    bj->state = STATE_RESULT;
}

const char *bj_evaluate(const Blackjack *bj)
{
    if (bj->player.is_busted) {
        return "You BUST! Dealer wins.";
    }
    if (bj->dealer.is_busted) {
        return "Dealer BUSTS! You win!";
    }
    if (bj->player.is_blackjack && !bj->dealer.is_blackjack) {
        return "BLACKJACK! You win!";
    }
    if (bj->player.value > bj->dealer.value) {
        return "You win!";
    }
    if (bj->player.value < bj->dealer.value) {
        return "Dealer wins.";
    }
    return "Push (tie).";
}

void bj_new_round(Blackjack *bj)
{
    /* Keep balance and bet, reset hands */
    bj->dealer.count   = 0;
    bj->player.count   = 0;
    bj->deck.top       = 0;       /* reuse current deck order */
    bj->state          = STATE_BETTING;
    bj->action         = ACTION_NONE;
    snprintf(bj->message, sizeof(bj->message), "Place your bet.");
}

void bj_fresh_game(Blackjack *bj)
{
    bj_init(bj, INITIAL_BALANCE);
    snprintf(bj->message, sizeof(bj->message), "New game! Place your bet.");
}

/* ───────────── Display Helpers ───────────── */

void bj_render_dealer(const Blackjack *bj, char out[][20], int *count)
{
    for (int i = 0; i < bj->dealer.count; i++) {
        Card c = bj->dealer.cards[i];
        if (i == 1 && !bj->dealer.is_busted && bj->state != STATE_RESULT) {
            /* Hidden card */
            snprintf(out[*count], 20, "??");
        } else {
            char label[4];
            snprintf(label, sizeof(label), "%s", rank_label(c.rank));
            snprintf(out[*count], 20, "%s%s", label, suit_symbol(c.suit));
        }
        (*count)++;
    }
}

void bj_render_player(const Blackjack *bj, char out[][20], int *count)
{
    for (int i = 0; i < bj->player.count; i++) {
        Card c = bj->player.cards[i];
        char label[4];
        snprintf(label, sizeof(label), "%s", rank_label(c.rank));
        snprintf(out[*count], 20, "%s%s", label, suit_symbol(c.suit));
        (*count)++;
    }
}
