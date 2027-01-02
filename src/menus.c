#include <rp6502.h>
#include "xram.h"
#include "constants.h"
#include "highscore.h"
#include "hostages.h"
#include "hud.h"
#include "input.h"
#include "logo_palette.h"
#include "menus.h"
#include "sound.h"

// ============================================================================
// THE LOGO
// ============================================================================

// XRAM has no room left for it, so it takes the place of the hostages: there are none on the title screen. They change places,
// and the hostages wait here meanwhile.
static uint8_t logo[LOGO_SIZE] = {
#embed "../images/Logo.bin"
};
static bool logo_shown = false;

static void swap_logo(void) {
    RIA.addr0 = RIA.addr1 = LOGO_DATA;
    RIA.step0 = RIA.step1 = 1;
    for (uint16_t i = 0; i < LOGO_SIZE; i++) {
        uint8_t other = RIA.rw0;
        RIA.rw1 = logo[i];
        logo[i] = other;
    }
    logo_shown = !logo_shown;
}

static void show_logo(void) {
    if (logo_shown) return;
    swap_logo();

    RIA.addr0 = LOGO_PALETTE;
    for (uint8_t i = 0; i < 16; i++) {
        RIA.rw0 = logo_palette[i] & 0xFF;
        RIA.rw0 = logo_palette[i] >> 8;
    }
    xram0_struct_set(LOGO_CONFIG, mode3_config_t, x_wrap, false);
    xram0_struct_set(LOGO_CONFIG, mode3_config_t, y_wrap, false);
    xram0_struct_set(LOGO_CONFIG, mode3_config_t, x_pos_px, (SCREEN_WIDTH - LOGO_WIDTH) / 2);
    xram0_struct_set(LOGO_CONFIG, mode3_config_t, y_pos_px, LOGO_Y);
    xram0_struct_set(LOGO_CONFIG, mode3_config_t, width_px, LOGO_WIDTH);
    xram0_struct_set(LOGO_CONFIG, mode3_config_t, height_px, LOGO_HEIGHT);
    xram0_struct_set(LOGO_CONFIG, mode3_config_t, xram_data_ptr, LOGO_DATA);
    xram0_struct_set(LOGO_CONFIG, mode3_config_t, xram_palette_ptr, LOGO_PALETTE);
    // Plane 2, where the text is: only on these lines
    xregn(1, 0, 1, 6, 3, 2, LOGO_CONFIG, 2, LOGO_Y, LOGO_Y + LOGO_HEIGHT);
}

static void hide_logo(void) {
    if (!logo_shown) return;
    xregn(1, 0, 1, 6, 1, 2, TEXT_CONFIG, 2, 0, TEXT_ROWS * 8);
    swap_logo();
}

// ============================================================================
// LISTS TO CHOOSE FROM
// ============================================================================

typedef struct {
    uint8_t x, y, w, count; // a line every two rows
    const char *const *lines;
} Menu;

static uint8_t chosen;
static uint8_t blink;

static void draw_line(const Menu *m, uint8_t i) {
    uint8_t y = m->y + i * 2;
    uint8_t back = i == chosen ? COL_CHOSEN : COL_PANEL;
    text_fill(m->x, y, m->w, 1, back);
    draw_text(m->x + 3, y, m->lines[i], i == chosen ? COL_WHITE : COL_GREY, back);
}

static void draw_menu(const Menu *m) {
    chosen = 0;
    blink = 0;
    for (uint8_t i = 0; i < m->count; i++) draw_line(m, i);
}

static void choose(const Menu *m, uint8_t i) {
    uint8_t before = chosen;
    chosen = i;
    blink = 0;
    draw_line(m, before);
    draw_line(m, chosen);
    sfx_menu_move();
}

// True when the chosen line is wanted
static bool run_menu(const Menu *m) {
    if (pressed & PRESS_UP) choose(m, chosen ? chosen - 1 : m->count - 1);
    if (pressed & PRESS_DOWN) choose(m, chosen + 1 < m->count ? chosen + 1 : 0);
    if (!(blink & 15)) draw_text(m->x + 1, m->y + chosen * 2, blink & 16 ? " " : GLYPH_ARROW_R, COL_YELLOW, COL_CHOSEN);
    blink++;
    if (!(pressed & (PRESS_FIRE | PRESS_PAUSE))) return false;
    sfx_menu_choose();
    return true;
}

// ============================================================================
// THE TITLE
// ============================================================================

static const char *const title_lines[] = {"START MISSION", "CONTROLS", "QUIT"};
enum { TITLE_START, TITLE_CONTROLS, TITLE_QUIT };
// QUIT is there only if a launcher started us: without one, exit() stops a MiSTer, a Pocket, RetroArch or a web page for good
static Menu title = {1, 8, 18, 3, title_lines};

#define SIDE_X 20

static void draw_hall_of_fame(void) {
    draw_panel(SIDE_X, 6, 19, 12, "HALL OF FAME", COL_YELLOW);
    draw_text(SIDE_X + 2, 8, "PILOT SAVED LOST", COL_DIM, COL_PANEL);
    for (uint8_t i = 0; i < MAX_HIGH_SCORES; i++) {
        const HighScoreEntry *e = &high_scores[i];
        uint8_t y = 10 + i;
        char rank[2] = {'1' + i, 0};
        draw_text(SIDE_X + 1, y, rank, COL_CYAN, COL_PANEL);
        draw_text(SIDE_X + 3, y, e->name, COL_WHITE, COL_PANEL);
        // A diamond: the whole mission was flown
        if (e->saved + e->lost >= TOTAL_HOSTAGES) draw_text(SIDE_X + 7, y, GLYPH_DIAMOND, COL_YELLOW, COL_PANEL);
        draw_two_digits(SIDE_X + 9, y, e->saved, COL_GREEN, COL_PANEL);
        draw_two_digits(SIDE_X + 15, y, e->lost, COL_RED, COL_PANEL);
    }
}

static void draw_controls(void) {
    static const char *const what[] = {"FLY", "FIRE", "TURN", "PAUSE"};
    static const char *const how[] = {"STICK/ARROWS", "A / SPACE", "X / C", "START/ENTER"};
    draw_panel(SIDE_X, 6, 19, 12, "CONTROLS", COL_YELLOW);
    for (uint8_t i = 0; i < 4; i++) {
        draw_text(SIDE_X + 1, 8 + i, what[i], COL_GREY, COL_PANEL);
        draw_text(SIDE_X + 7, 8 + i, how[i], COL_WHITE, COL_PANEL);
    }
    draw_text(SIDE_X + 1, 13, "FACE THE SCREEN TO", COL_CYAN, COL_PANEL);
    draw_text(SIDE_X + 1, 14, "DROP BOMBS. SHOOT", COL_CYAN, COL_PANEL);
    draw_text(SIDE_X + 1, 15, "THE RED DOORS, AND", COL_CYAN, COL_PANEL);
    draw_text(SIDE_X + 1, 16, "BRING THEM HOME.", COL_CYAN, COL_PANEL);
}

void show_title(void) {
    title.count = ria_attr_get(RIA_ATTR_LAUNCHER) > 0 ? 3 : TITLE_QUIT;
    clear_text_screen();
    show_logo();
    draw_panel(1, 6, 18, 12, "BE A HERO", COL_YELLOW);
    draw_text(2, 14, "TODAY'S BEST", COL_DIM, COL_PANEL);
    draw_text(2, 16, todays_best.name, COL_WHITE, COL_PANEL);
    draw_two_digits(7, 16, todays_best.saved, COL_GREEN, COL_PANEL);
    draw_text(10, 16, "SAVED", COL_GREY, COL_PANEL);
    draw_hall_of_fame();
    draw_menu(&title);
}

MenuAnswer title_menu(void) {
    uint8_t before = chosen;
    if ((pressed & (PRESS_ESC | PRESS_BACK)) && title.count > TITLE_QUIT && chosen != TITLE_QUIT) choose(&title, TITLE_QUIT);
    bool wanted = run_menu(&title);
    if (chosen != before) {
        if (chosen == TITLE_CONTROLS) draw_controls();
        else if (before == TITLE_CONTROLS) draw_hall_of_fame();
    }
    if (!wanted || chosen == TITLE_CONTROLS) return MENU_NOTHING;
    return chosen == TITLE_START ? MENU_START : MENU_QUIT;
}

void hide_title(void) {
    clear_text_screen();
    hide_logo();
}

// ============================================================================
// PAUSE
// ============================================================================

static const char *const pause_lines[] = {"RESUME", "TITLE SCREEN"};
static const Menu pause = {11, 11, 18, 2, pause_lines};

void show_pause(void) {
    draw_panel(11, 8, 18, 8, "PAUSED", COL_YELLOW);
    draw_menu(&pause);
}

MenuAnswer pause_menu(void) {
    static const MenuAnswer answers[] = {MENU_RESUME, MENU_TITLE};
    // Start goes on, whatever is chosen. (Enter is Start too, but here it chooses)
    if ((pressed & (PRESS_ESC | PRESS_BACK | PRESS_PAUSE)) && !(pressed & PRESS_FIRE)) return MENU_RESUME;
    return run_menu(&pause) ? answers[chosen] : MENU_NOTHING;
}

void hide_pause(void) {
    text_fill(11, 8, 18, 8, COL_NONE);
}

// ============================================================================
// THE END OF A MISSION
// ============================================================================

#define RESULTS_X 9
#define RESULTS_W 22
#define NAME_X    18
#define NAME_Y    13
#define NOT_ENTERING 0xFF

static char name[HIGH_SCORE_NAME_LEN + 1] = "AAA"; // stays for the next time
static uint8_t letter;
static uint16_t results_timer;

static void draw_ending(void) {
    letter = NOT_ENTERING;
    results_timer = 0;
    text_fill(RESULTS_X, 10, RESULTS_W, 7, COL_PANEL);
    draw_text(15, 13, "PRESS FIRE", COL_WHITE, COL_PANEL);
}

static void draw_name(void) {
    for (uint8_t i = 0; i < HIGH_SCORE_NAME_LEN; i++) {
        char c[2] = {name[i], 0};
        bool lit = i == letter && !(blink & 16);
        draw_text(NAME_X + i * 2, NAME_Y, c, i == letter ? COL_WHITE : COL_GREY, lit ? COL_CHOSEN : COL_PANEL);
    }
}

void show_results(const char *heading, uint8_t color) {
    clear_message();
    draw_panel(RESULTS_X, 5, RESULTS_W, 12, heading, color);
    draw_text(12, 7, "SAVED", COL_GREY, COL_PANEL);
    draw_two_digits(18, 7, hostages_rescued_count, COL_GREEN, COL_PANEL);
    draw_text(22, 7, "LOST", COL_GREY, COL_PANEL);
    draw_two_digits(27, 7, hostages_lost_count, COL_RED, COL_PANEL);

    if (!is_score_worthy(hostages_rescued_count, hostages_lost_count)) {
        draw_ending();
        return;
    }
    letter = 0;
    blink = 0;
    draw_text(14, 9, "GREAT FLYING!", COL_GREEN, COL_PANEL);
    draw_text(13, 11, "YOUR INITIALS:", COL_GREY, COL_PANEL);
    draw_text(11, 15, "UP/DOWN, THEN FIRE", COL_DIM, COL_PANEL);
}

static void enter_name(void) {
    char *c = &name[letter];
    if (pressed & PRESS_UP) *c = *c == 'Z' ? 'A' : *c + 1;
    if (pressed & PRESS_DOWN) *c = *c == 'A' ? 'Z' : *c - 1;
    if (pressed & (PRESS_UP | PRESS_DOWN)) blink = 0;

    if ((pressed & (PRESS_LEFT | PRESS_BACK)) && letter) {
        letter--;
        blink = 0;
    } else if ((pressed & PRESS_RIGHT) && letter < HIGH_SCORE_NAME_LEN - 1) {
        letter++;
        blink = 0;
    } else if (pressed & (PRESS_FIRE | PRESS_PAUSE)) {
        sfx_menu_choose();
        blink = 0;
        if (++letter == HIGH_SCORE_NAME_LEN) {
            add_score(hostages_rescued_count, hostages_lost_count, name);
            draw_ending();
            return;
        }
    }
    draw_name();
    blink++;
}

MenuAnswer results_menu(void) {
    if (letter != NOT_ENTERING) {
        enter_name();
        return MENU_NOTHING;
    }
    // Back to the title by itself after 10 seconds
    if (++results_timer > 600 || (pressed & (PRESS_FIRE | PRESS_PAUSE | PRESS_ESC))) return MENU_DONE;
    return MENU_NOTHING;
}
