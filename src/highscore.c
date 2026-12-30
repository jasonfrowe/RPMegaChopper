#include "highscore.h"
#include <fcntl.h>
#include <string.h>
#include <unistd.h>

HighScoreEntry high_scores[MAX_HIGH_SCORES];
HighScoreEntry todays_best = {"---", 0, 0};

void load_high_scores(void) {
    int fd = open(HIGH_SCORE_FILE, O_RDONLY);
    if (fd >= 0) {
        int got = read(fd, high_scores, sizeof(high_scores));
        close(fd);
        if (got == sizeof(high_scores)) {
            for (uint8_t i = 0; i < MAX_HIGH_SCORES; i++) high_scores[i].name[HIGH_SCORE_NAME_LEN] = 0;
            return;
        }
    }
    for (uint8_t i = 0; i < MAX_HIGH_SCORES; i++) {
        memcpy(high_scores[i].name, "RP6", HIGH_SCORE_NAME_LEN + 1);
        high_scores[i].saved = (5 - i) * 5; // 25, 20, 15...
        high_scores[i].lost = 0;
    }
}

static void save_high_scores(void) {
    int fd = open(HIGH_SCORE_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0) return;
    write(fd, high_scores, sizeof(high_scores));
    close(fd);
}

static bool is_better(uint8_t saved, uint8_t lost, const HighScoreEntry *than) {
    return saved > than->saved || (saved == than->saved && lost < than->lost);
}

bool is_score_worthy(uint8_t saved, uint8_t lost) {
    return is_better(saved, lost, &high_scores[MAX_HIGH_SCORES - 1]) || is_better(saved, lost, &todays_best);
}

void add_score(uint8_t saved, uint8_t lost, const char *name) {
    HighScoreEntry entry = {"", saved, lost};
    memcpy(entry.name, name, HIGH_SCORE_NAME_LEN);

    if (is_better(saved, lost, &todays_best)) todays_best = entry;

    if (!is_better(saved, lost, &high_scores[MAX_HIGH_SCORES - 1])) return;
    uint8_t i = MAX_HIGH_SCORES - 1;
    for (; i && is_better(saved, lost, &high_scores[i - 1]); i--) high_scores[i] = high_scores[i - 1];
    high_scores[i] = entry;
    save_high_scores();
}
