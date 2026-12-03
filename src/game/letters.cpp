// =========================================================================
//  LETTERS - this file is yours. Rewrite every letter in your own words.
// =========================================================================
//
// - Letter 0 is waiting in the mailbox at the start.
// - Each mission unlocks one letter on its first success (see MISSIONS in
//   data.cpp, the `letter` field).
// - The screen shows 30 characters per line; text wraps automatically and
//   scrolls, so letters can be as long as you like. Use \n for a new line.
// - The font is plain ASCII for now (no Turkish letters yet).
// - Special symbols: put G_HEART between strings, e.g. "Love you " G_HEART

#include "data.h"

namespace sky {

const char* const DEDICATION = "for my favourite engineer";

const Letter LETTERS[] = {
    {"Before your first flight",
     "Hey pilot,\n\n"
     "[Write your welcome here.]\n\n"
     "Every mission you fly brings a new letter from home. Read them all.\n\n"
     "Fly safe, and come back to me. " G_HEART},

    {"After the Channel",
     "[Letter after mission 1.]\n\n"
     "Tell her something you love about her."},

    {"Eagle Day",
     "[Letter after mission 2.]\n\n"
     "A memory of the two of you fits well here."},

    {"The longest day",
     "[Letter after mission 3.]\n\n"
     "The big one. Save your best words for this letter. " G_HEART},
};

const int LETTER_COUNT = sizeof(LETTERS) / sizeof(LETTERS[0]);

}  // namespace sky
