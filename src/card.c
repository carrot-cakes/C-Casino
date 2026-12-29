#include "card.h"
#include <stdio.h>
#include <string.h>

/* ───────────── Static Helpers ───────────── */

static const char *suit_symbols[] = { "\u2663", "\u2666", "\u2665", "\u2660" }; /* ♣ ♦ ♥ ♠ */
static const char *rank_labels[] = {
    "", "", "2",  "3",  "4",  "5",  "6",  "7",  "8",  "9",  "10",
    "J",  "Q",  "K",  "A"
};

static const char suit_symbols_single[] = { 'C', 'D', 'H', 'S' };

/* ───────────── Deck Functions ───────────── */

Deck deck_create(void)
{
    Deck deck;
    deck.top = 0;
    deck.size = MAX_DECK_SIZE;

    int i = 0;
    for (Suit s = SUIT_CLUBS; s <= SUIT_SPADES; s++) {
        for (Rank r = RANK_2; r <= RANK_ACE; r++) {
            deck.cards[i].suit = s;
            deck.cards[i].rank = r;
            i++;
        }
    }

    deck_shuffle(&deck);
    return deck;
}

Card deck_draw(Deck *deck)
{
    Card invalid = { SUIT_CLUBS, RANK_2 }; /* sentinel */

    if (deck->top >= deck->size)
        return invalid;

    return deck->cards[deck->top++];
}

void deck_shuffle(Deck *deck)
{
    /* Reset to full deck first */
    deck->top = 0;
    deck->size = MAX_DECK_SIZE;

    int i, j;
    Card temp;

    for (i = MAX_DECK_SIZE - 1; i > 0; i--) {
        j = rand() % (i + 1);
        temp = deck->cards[i];
        deck->cards[i] = deck->cards[j];
        deck->cards[j] = temp;
    }
}

void deck_reset(Deck *deck)
{
    deck->top = 0;
    /* Keep the shuffled order, just reset to top */
}

/* ───────────── Display Helpers ───────────── */

const char *card_to_string(Card card)
{
    /* Reusable buffer — fine for single-use calls */
    static char buf[8];
    snprintf(buf, sizeof(buf), "%s%s", rank_label(card.rank), suit_symbol(card.suit));
    return buf;
}

const char *suit_symbol(Suit suit)
{
    if (suit >= SUIT_CLUBS && suit <= SUIT_SPADES)
        return suit_symbols[suit];
    return "?";
}

const char *rank_label(Rank rank)
{
    if (rank >= RANK_2 && rank <= RANK_ACE)
        return rank_labels[rank];
    return "?";
}

int rank_value(Rank rank)
{
    if (rank >= RANK_2 && rank <= RANK_10)
        return rank;
    if (rank == RANK_JACK || rank == RANK_QUEEN || rank == RANK_KING)
        return 10;
    if (rank == RANK_ACE)
        return 11;
    return 0;
}

int count_aces(const Card *hand, int count)
{
    int aces = 0;
    for (int i = 0; i < count; i++) {
        if (hand[i].rank == RANK_ACE)
            aces++;
    }
    return aces;
}
