#include "global.h"
// ponytail: Smeared Joker groups Hearts(0)+Diamonds(2) and Clubs(1)+Spades(3).
// Suit enums are ordered so even/odd parity maps to these pairs.
bool smeared_suits_match(int s1, int s2)
{
    return (s1 & 1) == (s2 & 1);
}

bool game_util_is_card_suit(struct Card *card, int suit)
{
    if (card_is_stone(card)) return false;
    if (card_is_wild(card)) return true;
    if (game_util_has_joker_type(JOKER_TYPE_SMEARED_JOKER))
    {
        return smeared_suits_match(card->suit, suit);
    }
    return card->suit == suit;
}

int game_util_sort_by_rank_func(const void *a, const void *b)
{
    struct Card *card_a = *((struct Card **)a);
    struct Card *card_b = *((struct Card **)b);

    if (card_a == NULL) return 1;
    if (card_b == NULL) return -1;

    int rank_a = card_is_stone(card_a) ? -1 : card_a->rank;
    int rank_b = card_is_stone(card_b) ? -1 : card_b->rank;

    return rank_a - rank_b;
}

bool game_util_are_2_cards_same_rank(struct Card *card1, struct Card *card2)
{
    if (card_is_stone(card1) || card_is_stone(card2)) return false;

    return card1->rank == card2->rank;
}

bool game_util_is_ace_low_straight(struct Card *cards[], int card_count)
{
    if (card_count < 5) return false;
    bool has_ace = false, has_2 = false, has_3 = false, has_4 = false, has_5 = false;
    for (int i = 0; i < card_count; i++)
    {
        int r = cards[i]->rank;
        if (r == CARD_RANK_ACE) has_ace = true;
        else if (r == CARD_RANK_2) has_2 = true;
        else if (r == CARD_RANK_3) has_3 = true;
        else if (r == CARD_RANK_4) has_4 = true;
        else if (r == CARD_RANK_5) has_5 = true;
    }
    return has_ace && has_2 && has_3 && has_4 && has_5;
}

// Four Fingers' four-card ace-low straight: A-2-3-4, where the ace plays low
// (#2697). A separate predicate because game_util_is_ace_low_straight is the
// five-card hand and must stay false for four cards.
bool game_util_is_ace_low_straight_four(struct Card *cards[]) {
    bool has_ace = false, has_2 = false, has_3 = false, has_4 = false;
    for (int i = 0; i < 4; i++) {
        int r = cards[i]->rank;
        if (r == CARD_RANK_ACE)
            has_ace = true;
        else if (r == CARD_RANK_2)
            has_2 = true;
        else if (r == CARD_RANK_3)
            has_3 = true;
        else if (r == CARD_RANK_4)
            has_4 = true;
    }
    return has_ace && has_2 && has_3 && has_4;
}

bool game_util_are_cards_rank_consecutive(struct Card *card1, struct Card *card2)
{
    if (card_is_stone(card1) || card_is_stone(card2)) return false;

    if (card1->rank == card2->rank - 1) return true;
    if (card1->rank - 1 == card2->rank) return true;

    return false;
}

bool game_util_are_2_cards_same_suit(struct Card *card1, struct Card *card2)
{
    if (card_is_stone(card1) || card_is_stone(card2)) return false;
    // #2934: is_suit(..., flush_calc=true) (card.lua:4066-4077): a Wild card
    // matches every suit only while NOT debuffed; a debuffed Wild falls back
    // to its base suit (and Smeared's grouping).
    if ((card_is_wild(card1) && !card1->debuffed) || (card_is_wild(card2) && !card2->debuffed))
        return true;

    if (game_util_has_joker_type(JOKER_TYPE_SMEARED_JOKER))
    {
        return smeared_suits_match(card1->suit, card2->suit);
    }

    return card1->suit == card2->suit;
}

bool game_util_are_cards_same_suit(struct Card *cards[], int card_count)
{
    for(int i = 1; i < card_count; i++)
    {
        for(int j = 0; j < i; j++)
        {
            if (!game_util_are_2_cards_same_suit(cards[i], cards[j])) return false;
        }
    }

    return true;
}

// ponytail: shared init for pair/3-kind/4-kind/2-pair detection.
// Writes a rank-sorted array of up to 5 card pointers (NULL-padded)
// to out[]. Caller does its own threshold check.
void game_util_played_hand_get_sorted(struct Card *out[5])
{
    for (int i = 0; i < 5; i++)
        out[i] = (i < g_game_state.played_hand.card_count) ? g_game_state.played_hand.cards[i] : NULL;
    qsort((void*)out, 5, sizeof(struct Card *), game_util_sort_by_rank_func);
}

bool game_util_played_hand_contains_pair(void) {
    if (g_game_state.played_hand.card_count < 2) return false;

    struct Card *selected_cards[5];
    game_util_played_hand_get_sorted(selected_cards);

    for (int i = 1; i < g_game_state.played_hand.card_count; i++)
    {
        if (game_util_are_2_cards_same_rank(selected_cards[i], selected_cards[i-1]))
            return true;
    }

    return false;
}

bool game_util_played_hand_contains_three_of_a_kind(void) {
    if (g_game_state.played_hand.card_count < 3) return false;

    struct Card *selected_cards[5];
    game_util_played_hand_get_sorted(selected_cards);

    int same_rank_count = 0;
    for (int i = 1; i < g_game_state.played_hand.card_count; i++)
    {
        if (game_util_are_2_cards_same_rank(selected_cards[i], selected_cards[i-1]))
        {
            if (same_rank_count == 0) same_rank_count = 2; else same_rank_count++;
            if (same_rank_count == 3) return true;
        }
        else
        {
            same_rank_count = 0;
        }
    }

    return false;
}

bool game_util_played_hand_contains_four_of_a_kind(void) {
    if (g_game_state.played_hand.card_count < 4) return false;

    struct Card *selected_cards[5];
    game_util_played_hand_get_sorted(selected_cards);

    int same_rank_count = 0;
    for (int i = 1; i < g_game_state.played_hand.card_count; i++)
    {
        if (game_util_are_2_cards_same_rank(selected_cards[i], selected_cards[i-1]))
        {
            if (same_rank_count == 0) same_rank_count = 2; else same_rank_count++;
            if (same_rank_count == 4) return true;
        }
        else
        {
            same_rank_count = 0;
        }
    }

    return false;
}

bool game_util_played_hand_contains_two_pair(void) {
    if (g_game_state.played_hand.card_count < 4) return false;

    struct Card *selected_cards[5];
    game_util_played_hand_get_sorted(selected_cards);

    // #2927: reference evaluate_poker_hand populates results["Two Pair"]
    // for BOTH a two-pair shape (#parts._2 == 2) AND a full house
    // (#parts._3 == 1 and #parts._2 == 1) — misc_functions.lua:504-519.
    // Four of a kind / five of a kind are pure higher hands and do not.
    // Count exact runs in the rank-sorted played hand.
    int run_len = 1; /* cards in the current same-rank run */
    int pair_count = 0;
    int triple_count = 0;
    for (int i = 1; i < g_game_state.played_hand.card_count; i++)
    {
        if (game_util_are_2_cards_same_rank(selected_cards[i], selected_cards[i-1]))
        {
            run_len++;
        }
        else
        {
            if (run_len == 2)
                pair_count++;
            else if (run_len == 3)
                triple_count++;
            run_len = 1;
        }
    }
    if (run_len == 2)
        pair_count++;
    else if (run_len == 3)
        triple_count++;

    return pair_count == 2 || (pair_count == 1 && triple_count == 1);
}

bool game_util_are_cards_rank_consecutive_shortcut(struct Card *card1, struct Card *card2)
{
    if (card_is_stone(card1) || card_is_stone(card2)) return false;
    // Shortcut allows gaps of 1 rank (diff of 2 in rank value)
    int diff = abs(card1->rank - card2->rank);
    return diff == 1 || diff == 2;
}

// Sorted ranks walk. With ace_low, Ace sorts last but is re-read below 2 as a
// virtual rank -1. Reference get_straight (functions/misc_functions.lua:573):
// Shortcut allows any number of one-rank gaps, never two missing ranks in a
// row. Example: 2-4-6-8-10 is a straight with Shortcut; 2-4-7-8-10 is not.
static bool straight_ranks_walk(struct Card *cards[], int card_count, bool shortcut, bool ace_low) {
    bool seen_ace = false;
    bool have_prev = false;
    int prev = 0;
    for (int i = 0; i < card_count; i++) {
        struct Card *card = cards[i];
        if (card == NULL || card_is_stone(card))
            return false;
        if (card->rank == CARD_RANK_ACE) {
            if (!ace_low)
                return false;
            if (seen_ace)
                return false; // duplicate Ace
            seen_ace = true;
            continue;
        }
        int diff;
        if (ace_low && !have_prev)
            diff = card->rank - (-1); // virtual Ace-low
        else if (have_prev)
            diff = card->rank - prev;
        else {
            prev = card->rank;
            have_prev = true;
            continue;
        }
        if (diff < 1)
            return false;
        if (shortcut ? diff > 2 : diff != 1)
            return false;
        prev = card->rank;
        have_prev = true;
    }
    return ace_low ? seen_ace : true;
}

// True when the cards (in any order) form a straight: n=5 normally, n=4 with
// Four Fingers. Shortcut permits a one-rank gap between any adjacent cards;
// each gap is independent (the old code capped the total at one gap).
bool game_util_ranks_form_straight(struct Card *cards[], int card_count, bool shortcut) {
    if (card_count < 4 || card_count > 5)
        return false;
    struct Card *sorted[5];
    for (int i = 0; i < card_count; i++) {
        if (cards[i] == NULL || card_is_stone(cards[i]))
            return false;
        sorted[i] = cards[i];
    }
    qsort(sorted, (size_t)card_count, sizeof(struct Card *), game_util_sort_by_rank_func);
    if (!shortcut) {
        // Preserve the strict path (and its ace-low wrapper) exactly.
        bool ok = true;
        for (int i = 1; i < card_count; i++)
            if (!game_util_are_cards_rank_consecutive(sorted[i - 1], sorted[i]))
                ok = false;
        if (ok)
            return true;
        return card_count == 5 ? game_util_is_ace_low_straight(sorted, 5)
                               : game_util_is_ace_low_straight_four(sorted);
    }
    if (straight_ranks_walk(sorted, card_count, true, false))
        return true;
    return straight_ranks_walk(sorted, card_count, true, true);
}

bool game_util_played_hand_contains_straight(void) {
    struct Card *selected_cards[5];
    int card_count = g_game_state.played_hand.card_count;
    bool four_fingers = game_util_has_joker_type(JOKER_TYPE_FOUR_FINGERS);
    bool shortcut = game_util_has_joker_type(JOKER_TYPE_SHORTCUT);

    if (card_count < 2)
    {
        return false;
    }

    // Four Fingers allows 4-card straights
    if (four_fingers && card_count == 4)
    {
        for(int i = 0; i < 4; i++)
        {
            selected_cards[i] = g_game_state.played_hand.cards[i];
        }
        qsort((void*)selected_cards, 4, sizeof(struct Card *), game_util_sort_by_rank_func);
        return game_util_ranks_form_straight(selected_cards, 4, shortcut);
    }

    if (card_count != 5)
    {
        return false;
    }

    for(int i = 0; i < 5; i++)
    {
        selected_cards[i] = g_game_state.played_hand.cards[i];
    }

    qsort((void*)selected_cards, 5, sizeof(struct Card *), game_util_sort_by_rank_func);

    // The scorer and predicate share one rule (#2697).
    if (game_util_ranks_form_straight(selected_cards, 5, shortcut))
        return true;

    // Four Fingers: four of the five make the straight (#2712).
    if (four_fingers) {
        for (int drop = 0; drop < 5; drop++) {
            struct Card *c[4];
            int n = 0;
            for (int i = 0; i < 5; i++)
                if (i != drop)
                    c[n++] = selected_cards[i];
            if (game_util_ranks_form_straight(c, 4, shortcut))
                return true;
        }
    }
    return false;
}

bool game_util_played_hand_contains_flush(void) {
    int card_count = g_game_state.played_hand.card_count;
    bool four_fingers = game_util_has_joker_type(JOKER_TYPE_FOUR_FINGERS);

    // Every played card shares the suit (or the Wild/Smeared predicate says so).
    int min_cards = four_fingers ? 4 : 5;
    if (card_count >= min_cards)
    {
        bool all = true;
        for (int i = 1; i < card_count && all; i++) {
            for (int j = 0; j < i; j++) {
                if (!game_util_are_2_cards_same_suit(g_game_state.played_hand.cards[i],
                                                     g_game_state.played_hand.cards[j])) {
                    all = false;
                    break;
                }
            }
        }
        if (all)
            return true;
    }

    // Four Fingers: four of the five make the flush (#2712).
    if (four_fingers && card_count == 5) {
        for (int drop = 0; drop < 5; drop++) {
            struct Card *c[4];
            int n = 0;
            for (int i = 0; i < 5; i++)
                if (i != drop)
                    c[n++] = g_game_state.played_hand.cards[i];
            if (game_util_are_cards_same_suit(c, 4))
                return true;
        }
    }

    return false;
}

bool game_util_played_hand_contains_scoring_face(void) {
    for(int i = 0; i < g_game_state.played_hand.card_count; i++)
    {
        if (g_game_state.played_hand.cards[i]->selected && game_util_is_card_face(g_game_state.played_hand.cards[i]))
        {
            return true;
        }
    }

    return false;
}
