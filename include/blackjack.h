#ifndef BLACKJACK_H
#define BLACKJACK_H

#include "card.h"

/* ───────────── Constants ───────────── */

#define MAX_HAND_SIZE   8
#define INITIAL_BALANCE 1000
#define MIN_BET         5
#define MAX_BET         500

/* ───────────── Game States ───────────── */

typedef enum {
    STATE_BETTING,     /* Player places / adjusts bet               */
    STATE_DEALING,     /* Cards being dealt (animation phase)       */
    STATE_PLAYER_TURN, /* Player chooses Hit / Stand / Double Down  */
    STATE_DEALER_TURN, /* Dealer draws automatically                  */
    STATE_RESULT,      /* Result shown; player presses Enter        */
    STATE_INSURANCE    /* Insurance offer after Ace is dealt          */
} GameState;

/* ───────────── Actions ───────────── */

typedef enum {
    ACTION_NONE   = 0,
    ACTION_HIT    = 1,
    ACTION_STAND  = 2,
    ACTION_DOUBLE = 4,
    ACTION_DEAL   = 8,
    ACTION_REBET  = 16,
    ACTION_NEWGAME = 32
} Action;

/* ───────────── Hand ───────────── */

typedef struct {
    Card cards[MAX_HAND_SIZE];
    int  count;
    int  value;       /* cached total (Ace = 1 or 11)             */
    int  is_blackjack;/* natural 21 on deal?                      */
    int  is_busted;   /* value > 21?                              */
} Hand;

/* ───────────── Blackjack Game State ───────────── */

typedef struct {
    Deck     deck;
    Hand     dealer;
    Hand     player;
    GameState state;
    Action   action;

    int      balance;
    int      bet;
    int      hidden_card; /* index of dealer card hidden from player */

    char     message[128];  /* result / status message                  */
} Blackjack;

/* ───────────── Public Functions ───────────── */

/** Initialise a new game with default values. */
void bj_init(Blackjack *bj, int starting_balance);

/** Calculate the total value of a hand (Ace = 1 or 11). */
int bj_hand_value(const Hand *hand);

/** Deal two cards each; set initial state. */
void bj_deal(Blackjack *bj);

/** Player hits — draw one card. Returns 1 if busted. */
int bj_hit(Blackjack *bj);

/** Player stands — hand is finalised. */
void bj_stand(Blackjack *bj);

/** Double down — double the bet and draw exactly one more card. */
int bj_double(Blackjack *bj);

/** Dealer plays according to standard rules (hit on < 17). */
void bj_dealer_play(Blackjack *bj);

/** Evaluate the result after both hands are final. */
const char *bj_evaluate(const Blackjack *bj);

/** Reset hands and deck for a new round (keep balance & bet). */
void bj_new_round(Blackjack *bj);

/** Start a completely fresh game. */
void bj_fresh_game(Blackjack *bj);

/* ───────────── Display Helpers ───────────── */

/** Render the dealer's hand as TUI card strings. */
void bj_render_dealer(const Blackjack *bj, char out[][20], int *count);

/** Render the player's hand as TUI card strings. */
void bj_render_player(const Blackjack *bj, char out[][20], int *count);

#endif /* BLACKJACK_H */
