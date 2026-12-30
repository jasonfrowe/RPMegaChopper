#ifndef HIGHSCORE_H
#define HIGHSCORE_H

#include <stdint.h>
#include <stdbool.h>

#define MAX_HIGH_SCORES 5
#define HIGH_SCORE_NAME_LEN 3
#define HIGH_SCORE_FILE "HIGHSCMF.DAT"

typedef struct {
    char name[HIGH_SCORE_NAME_LEN + 1];
    uint8_t saved;
    uint8_t lost;
} HighScoreEntry;

extern HighScoreEntry high_scores[MAX_HIGH_SCORES];
extern HighScoreEntry todays_best; // Track session best separately

extern void load_high_scores(void);

// Is it one for the hall of fame, or today's best?
extern bool is_score_worthy(uint8_t saved, uint8_t lost);
// Puts it in either or both, and saves the hall of fame
extern void add_score(uint8_t saved, uint8_t lost, const char *name);

#endif
