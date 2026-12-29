#ifndef CARD_H
#define CARD_H

#include <stdlib.h>

/* ───────────── Card Representation ───────────── */

typedef enum {
    SUIT_CLUBS    = 0,
    SUIT_DIAMONDS = 1,
    SUIT_HEARTS   = 2,
    SUIT_SPADES   = 3
} Suit;

typedef enum {
    RANK_2  = 2,
    RANK_3,
    RANK_4,
    RANK_5,
    RANK_6,
    RANK_7,
    RANK_8,
    RANK_9,
    RANK_10 = 10,
    RANK_JACK = 11,
    RANK_QUEEN = 12,
    RANK_KING = 13,
    RANK_ACE = 14
} Rank;

typedef struct {
    Suit suit;
    Rank rank;
} Card;

/* ───────────── Deck ───────────── */

#define MAX_DECK_SIZE 52

typedef struct {
    Card cards[MAX_DECK_SIZE];
    int  top;          /* index of next card to draw (0 = fresh) */
    int  size;         /* total cards currently in deck */
} Deck;

/* ───────────── Public Functions ───────────── */

/** Initialise a fresh, shuffled deck. */
Deck deck_create(void);

/** Draw the top card from the deck. Returns an invalid card if empty. */
Card deck_draw(Deck *deck);

/** Shuffle the current cards (Fisher-Yates). */
void deck_shuffle(Deck *deck);

/** Reset deck to 52 cards without reshuffling order. */
void deck_reset(Deck *deck);

/* ───────────── Display Helpers ───────────── */

/** Convert a card to its short display string (e.g. "A♠", "10♦"). */
const char *card_to_string(Card card);

/** Get the suit symbol as a single character. */
const char *suit_symbol(Suit suit);

/** Get the rank label as a string. */
const char *rank_label(Rank rank);

/* ───────────── Value Helpers ───────────── */

/** Raw value of a rank (Ace = 1 or 11 handled by game logic). */
int rank_value(Rank rank);

/** Count how many aces in a hand. */
int count_aces(const Card *hand, int count);

#endif /* CARD_H */
