// Mailbox and letter reading.
#include <stdio.h>

#include "game.h"

namespace sky {

static constexpr int LETTER_COLS = 30;
static constexpr int LETTER_ROWS = 6;  // visible lines
static constexpr int MAX_LETTER_LINES = 80;
static constexpr int MAIL_ROWS = 5;

static const Note MELODY_LETTER[] = {{1047, 4}, {1319, 4}, {1568, 4}, {2093, 10}, {0, 0}};

int Game::mailList(int* ids) const {
  int n = 0;
  for (int i = 0; i < LETTER_COUNT && i < LETTER_SLOTS; i++)
    if (save_.lettersUnlocked >> i & 1) ids[n++] = i;
  return n;
}

void Game::tickMail(const Input& in) {
  int ids[LETTER_SLOTS];
  int n = mailList(ids);
  if (in.bPressed) {
    go(Scene::Hangar);
    return;
  }
  if (in.up && menu_ > 0) {
    menu_--;
    sfxMove();
  }
  if (in.down && menu_ < n - 1) {
    menu_++;
    sfxMove();
  }
  if (menu_ < scroll_) scroll_ = menu_;
  if (menu_ >= scroll_ + MAIL_ROWS) scroll_ = menu_ - MAIL_ROWS + 1;
  mailSel_ = menu_;
  if (in.aPressed && n > 0) {
    sfxSelect();
    letterId_ = ids[menu_];
    letterOpen_ = true;
    letterBack_ = Scene::Mail;
    go(Scene::Letter);
  }
}

void Game::drawMail(Canvas& c) {
  int ids[LETTER_SLOTS];
  int n = mailList(ids);
  char buf[24];
  snprintf(buf, sizeof buf, "%d/%d", n, LETTER_COUNT);
  drawHeader(c, "MAIL FROM HOME", buf);
  if (n == 0) {
    c.textCenter(30, "No letters yet");
    return;
  }
  for (int r = 0; r < MAIL_ROWS && scroll_ + r < n; r++) {
    int i = scroll_ + r;
    int id = ids[i];
    int y = 12 + r * 10;
    bool unread = !(save_.lettersRead >> id & 1);
    c.text(2, y, i == menu_ ? G_CURSOR : " ");
    c.text(10, y, unread ? G_MAIL : " ");
    c.text(20, y, LETTERS[id].title);
  }
  if (scroll_ > 0) c.text(184, 12, G_UP);
  if (scroll_ + MAIL_ROWS < n) c.text(184, 52, G_DOWN);
}

int Game::letterLines(TextLine* out, int max) const {
  return wrapText(LETTERS[letterId_].body, LETTER_COLS, out, max);
}

void Game::tickLetter(const Input& in) {
  if (!letterOpen_) {
    if (frame_ == 1) sound_.melody(MELODY_LETTER);
    if (in.aPressed && frame_ > 10) {
      sfxSelect();
      letterOpen_ = true;
      frame_ = 0;
      scroll_ = 0;
    }
    return;
  }
  // First time this letter is read: morale boost.
  if (!(save_.lettersRead >> letterId_ & 1)) {
    save_.lettersRead |= 1u << letterId_;
    addMorale(15);
    persist();
    letterBoost_ = true;
  }
  TextLine lines[MAX_LETTER_LINES];
  int n = letterLines(lines, MAX_LETTER_LINES);
  int maxScroll = n > LETTER_ROWS ? n - LETTER_ROWS : 0;
  if (in.up && scroll_ > 0) scroll_--;
  if (in.down && scroll_ < maxScroll) scroll_++;
  if (in.bPressed || (in.aPressed && scroll_ >= maxScroll)) {
    Scene back = letterBack_;
    go(back);
  }
}

void Game::drawLetter(Canvas& c) {
  if (!letterOpen_) {
    c.textCenter(6, "A letter from home!");
    int bob = (frame_ / 10) % 2;
    c.sprite(SPR_ENVELOPE, (SCREEN_W - 32) / 2, 20 + bob, false, 2);
    c.text(SCREEN_W / 2 - 2, 34 + bob, G_HEART);
    if ((frame_ / 15) % 2 == 0) c.textCenter(56, "A: open");
    return;
  }
  // The morale boost shows in the header so it never covers the text.
  drawHeader(c, LETTERS[letterId_].title, letterBoost_ ? "+15" G_HEART : nullptr);
  TextLine lines[MAX_LETTER_LINES];
  int n = letterLines(lines, MAX_LETTER_LINES);
  for (int r = 0; r < LETTER_ROWS && scroll_ + r < n; r++) {
    const TextLine& l = lines[scroll_ + r];
    c.textN(4, 12 + r * 8, l.start, l.len);
  }
  if (scroll_ > 0) c.text(186, 12, G_UP);
  if (scroll_ + LETTER_ROWS < n) c.text(186, 52, G_DOWN);
}

}  // namespace sky
