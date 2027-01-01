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

const char *bj_evaluate_result(Blackjack *bj)
{
    /* Return NULL if dealer should continue drawing */
    int new_val = bj_hand_value(&bj->dealer);
    if (new_val < 17) {
        return NULL;
    }

    /* Dealer is done — evaluate and apply balance adjustments */
    const char *result = bj_evaluate(bj);
    int already_adjusted = 0;

    if (bj->player.is_busted) {
        snprintf(bj->message, sizeof(bj->message), "You BUST! You lose $%d.", bj->bet);
        already_adjusted = 1;
    } else if (bj->dealer.value > 21) {
        result = "Dealer BUSTS! You win!";
        snprintf(bj->message, sizeof(bj->message), "%s  Balance: $%d", result, bj->balance + bj->bet);
        already_adjusted = 1;
    } else if (bj->player.is_blackjack && !bj->dealer.is_blackjack) {
        result = "BLACKJACK! You win!";
        int new_bal = bj->balance + (int)(bj->bet * 1.5);
        snprintf(bj->message, sizeof(bj->message), "%s  Balance: $%d", result, new_bal);
        already_adjusted = 1;
    } else if (bj->player.value > bj->dealer.value) {
        result = "You win!";
        snprintf(bj->message, sizeof(bj->message), "%s  Balance: $%d", result, bj->balance + bj->bet);
        already_adjusted = 1;
    } else if (bj->player.value < bj->dealer.value) {
        result = "Dealer wins.";
        snprintf(bj->message, sizeof(bj->message), "%s  Balance: $%d", result, bj->balance - bj->bet);
        already_adjusted = 1;
    } else {
        /* Push */
        snprintf(bj->message, sizeof(bj->message), "Push (tie).  Balance: $%d", bj->balance);
        already_adjusted = 1;
    }

    return already_adjusted ? result : NULL;
}

/** Reset hands and deck for a new round (keep balance & bet). */
void bj_new_round(Blackjack *bj)
{
    /* Keep balance and bet, reset hands */
    bj->dealer.count   = 0;
    bj->player.count   = 0;
    bj->deck.top       = 0;       /* reuse current deck order */
    deck_shuffle(&bj->deck);      /* reshuffles deck */
    bj->state          = STATE_BETTING;
    bj->action         = ACTION_NONE;
    snprintf(bj->message, sizeof(bj->message), "Place your bet.");
}

/* ───────────── Persistence (Save / Load) ───────────── */

/** Compute a simple digit-sum checksum for anti-cheat validation. */
static unsigned short compute_checksum(int value)
{
    if (value < 0) value = -value;
    unsigned short sum = 0;
    while (value > 0) {
        sum += (unsigned short)(value % 10);
        value /= 10;
    }
    return sum & 0xFFFF;           /* keep in range of unsigned short   */
}

int save_balance(const char *path, int value)
{
    FILE *f = fopen(path, "w");
    if (!f) {
        fprintf(stderr, "CASINO ERROR: Cannot open save file '%s' for writing.\n", path);
        return -1;
    }

    unsigned short checksum = compute_checksum(value);
    /* Write as two lines so it's human-readable AND tamper-resistant:
     * Line 1 : balance value (decimal integer)
     * Line 2 : digit-sum checksum (4-digit zero-padded hex-ish number) */
    fprintf(f, "%d\n%hu\n", value, checksum);
    fclose(f);
    return 0;                    /* success                          */
}

int load_balance(const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) {
        return -1;               /* no save file yet                 */
    }

    int   val_in       = INITIAL_BALANCE;
    unsigned short chksum_in     = 0;

    if (fscanf(f, "%d\n%hu\n", &val_in, &chksum_in) != 2) {
        fprintf(stderr, "CASINO WARNING: Malformed save data. Using default balance.%s.", path);
        fclose(f);            		return -1;
    }
    fclose(f);

    /* Verify checksum — tamper detection:
     * If the digit sum of `val` doesn't match stored checksum,
     * someone might have manually edited the file. */
    unsigned short expected = compute_checksum(val_in);
    if (expected != chksum_in) {
        fprintf(stderr, "CASINO ALERT: Save file may be tampered!\n"
                        "  Stored value : %d  (checksum=%hu)\n"
                        "  Expected     : %d  (checksum=%hu)\n",
                val_in,      chksum_in,
                val_in,       expected); /* log both for debugging   */
        return -1;                   /* reject bad save              */
    }

    /* Sanity check — balance shouldn't exceed 3x starting amount */
    if (val_in < 0 || val_in > INITIAL_BALANCE * 3)
        return -1;

    return val_in;
}

void bj_fresh_game(Blackjack *bj)
{
    bj_init(bj, INITIAL_BALANCE);
    snprintf(bj->message, sizeof(bj->message), "New game! Place your bet.");
}

/* ───────────── Synchronous Dealer Play ───────────── */

void bj_dealer_play_sync(Blackjack *bj)
{
    /* Reveal hidden card */
    bj->hidden_card = -1;
    bj->dealer.value = bj_hand_value(&bj->dealer);

    snprintf(bj->message, sizeof(bj->message), "Dealer draws...");

    /* Dealer hits on 16 or less, stands on 17+ — all in one pass */
    while (bj->dealer.value < 17) {
        bj->dealer.cards[bj->dealer.count++] = deck_draw(&bj->deck);
        bj->dealer.value = bj_hand_value(&bj->dealer);
        snprintf(bj->message, sizeof(bj->message), "Dealer has %d.", bj->dealer.value);
    }

    if (bj->dealer.value > 21) {
        bj->dealer.is_busted = 1;
    }

    /* Evaluate result (message & balance already updated) */
    bj_evaluate_result(bj);
}

/* ───────────── Display Helpers ───────────── */

void bj_render_dealer(const Blackjack *bj, char out[][20], int *count)
{
    for (int i = 0; i < bj->dealer.count; i++) {
        Card c = bj->dealer.cards[i];
        if (i == 1 && !bj->dealer.is_busted && bj->state != STATE_RESULT) {
            /* Hidden card */
            snprintf(out[*count], 20, "[?]");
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
