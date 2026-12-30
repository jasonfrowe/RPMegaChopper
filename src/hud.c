#include <rp6502.h>
#include "xram.h"
#include <string.h>
#include "constants.h"
#include "hud.h"
#include "enemybase.h"
#include "homebase.h"
#include "hostages.h"
#include "player.h"

#define RGB(r, g, b) ((b) << 11 | (g) << 6 | 0x20 | (r))

static const uint16_t text_palette[16] = {
    0,              // COL_NONE
    RGB(2, 4, 10),  // COL_PANEL
    RGB(5, 9, 20),  // COL_BAR
    RGB(23, 3, 6),  // COL_CHOSEN
    RGB(9, 13, 21), // COL_DIM
    RGB(18, 21, 26),
    RGB(31, 31, 31),
    RGB(31, 10, 9),
    RGB(10, 28, 11),
    RGB(31, 27, 8),
    RGB(11, 26, 31),
};

#define MESSAGE_Y 4

// The radar: 16 pixels of the world are one of it, from RADAR_X
#define RADAR_X   32
#define RADAR_ROW 1
#define RADAR_COL(world_sub) ((uint8_t)((RADAR_X + (uint16_t)((world_sub) >> 8)) / 8))
// The third of the small choppers never shows a life, so it's the one on the radar
#define RADAR_CONFIG (MINICHOPPER_CONFIG + (LIVES_STARTING - 1) * sizeof(mode4_sprite_t))

// What's on the screen
static struct {
    uint8_t on_board, rescued, lost, lives, radar_x, base[NUM_ENEMY_BASES];
} shown;

void init_hud(void) {
    RIA.addr0 = TEXT_PALETTE;
    RIA.step0 = 1;
    for (uint8_t i = 0; i < 16; i++) {
        RIA.rw0 = text_palette[i] & 0xFF;
        RIA.rw0 = text_palette[i] >> 8;
    }
}

static void text_at(uint8_t x, uint8_t y) {
    RIA.addr0 = text_message_addr + (y * TEXT_COLS + x) * 2;
    RIA.step0 = 1;
}

static void draw_char(uint8_t x, uint8_t y, uint8_t c, uint8_t color, uint8_t back) {
    text_at(x, y);
    RIA.rw0 = c;
    RIA.rw0 = back << 4 | color;
}

void text_fill(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t back) {
    back <<= 4;
    for (; h; h--, y++) {
        text_at(x, y);
        for (uint8_t i = w; i; i--) {
            RIA.rw0 = ' ';
            RIA.rw0 = back;
        }
    }
}

void clear_text_screen(void) {
    text_fill(0, 0, TEXT_COLS, TEXT_ROWS, COL_NONE);
}

void draw_text(uint8_t x, uint8_t y, const char *str, uint8_t color, uint8_t back) {
    text_at(x, y);
    color |= back << 4;
    while (*str) {
        RIA.rw0 = *str++;
        RIA.rw0 = color;
    }
}

void draw_two_digits(uint8_t x, uint8_t y, uint8_t value, uint8_t color, uint8_t back) {
    char digits[3] = {'0' + value / 10 % 10, '0' + value % 10, 0};
    draw_text(x, y, digits, color, back);
}

void draw_panel(uint8_t x, uint8_t y, uint8_t w, uint8_t h, const char *heading, uint8_t color) {
    text_fill(x, y, w, 1, COL_BAR);
    text_fill(x, y + 1, w, h - 1, COL_PANEL);
    draw_text(x + (w - (uint8_t)strlen(heading)) / 2, y, heading, color, COL_BAR);
}

void clear_message(void) {
    text_fill(0, MESSAGE_Y, TEXT_COLS, 3, COL_NONE);
}

void show_message(const char *str, uint8_t color) {
    uint8_t len = strlen(str);
    uint8_t x = (TEXT_COLS - len) / 2;
    clear_message();
    text_fill(x - 2, MESSAGE_Y, len + 4, 3, COL_PANEL);
    draw_text(x, MESSAGE_Y + 1, str, color, COL_PANEL);
}

void draw_sortie_message(int lives_left) {
    show_message(lives_left == 3 ? "FIRST SORTIE" : lives_left == 2 ? "SECOND SORTIE" : "LAST SORTIE", COL_YELLOW);
}

static void draw_lives(void) {
    shown.lives = lives;
    for (uint8_t i = 0; i < LIVES_STARTING - 1; i++) {
        unsigned cfg = MINICHOPPER_CONFIG + i * sizeof(mode4_sprite_t);
        xram0_struct_set(cfg, mode4_sprite_t, x_pos_px, (8 + i * 10));
        xram0_struct_set(cfg, mode4_sprite_t, y_pos_px, (i < lives - 1 ? 0 : -32));
    }
}

static void draw_on_board(void) {
    shown.on_board = hostages_on_board;
    draw_two_digits(12, 0, shown.on_board, shown.on_board == NUM_HOSTAGES ? COL_GREEN : COL_YELLOW, COL_PANEL);
}

static void draw_rescued(void) {
    shown.rescued = hostages_rescued_count;
    draw_two_digits(26, 0, shown.rescued, COL_GREEN, COL_PANEL);
}

static void draw_lost(void) {
    shown.lost = hostages_lost_count;
    draw_two_digits(36, 0, shown.lost, COL_RED, COL_PANEL);
}

// Red: locked. Yellow: open, with people inside. Dim: empty.
static uint8_t base_color(uint8_t i) {
    return !base_state[i].destroyed ? COL_RED : base_state[i].hostages_remaining ? COL_YELLOW : COL_DIM;
}

static void draw_base(uint8_t i) {
    shown.base[i] = base_color(i);
    draw_char(RADAR_COL(ENEMY_BASE_LOCATIONS[i] + (32 << SUBPIXEL_BITS)), RADAR_ROW, GLYPH_HOUSE, shown.base[i], COL_PANEL);
}

static void draw_radar_chopper(void) {
    shown.radar_x = chopper_world_x >> 8;
    xram0_struct_set(RADAR_CONFIG, mode4_sprite_t, x_pos_px, (RADAR_X - 3 + shown.radar_x));
}

void show_hud(void) {
    text_fill(0, 0, TEXT_COLS, 2, COL_PANEL);
    draw_text(5, 0, "ABOARD   /16", COL_GREY, COL_PANEL);
    draw_text(20, 0, "SAVED", COL_GREY, COL_PANEL);
    draw_text(31, 0, "LOST", COL_GREY, COL_PANEL);
    draw_lives();
    draw_on_board();
    draw_rescued();
    draw_lost();

    for (uint8_t x = RADAR_X / 8; x < RADAR_X / 8 + 32; x++)
        draw_char(x, RADAR_ROW, GLYPH_LINE, COL_DIM, COL_PANEL);
    for (uint8_t i = 0; i < NUM_ENEMY_BASES; i++) draw_base(i);
    draw_char(RADAR_COL(HOMEBASE_WORLD_X), RADAR_ROW, GLYPH_HOUSE, COL_GREEN, COL_PANEL);
    draw_radar_chopper();
    xram0_struct_set(RADAR_CONFIG, mode4_sprite_t, y_pos_px, (RADAR_ROW * 8));
}

void update_hud(void) {
    if (shown.lives != lives) draw_lives();
    if (shown.on_board != hostages_on_board) draw_on_board();
    if (shown.rescued != hostages_rescued_count) draw_rescued();
    if (shown.lost != hostages_lost_count) draw_lost();
    for (uint8_t i = 0; i < NUM_ENEMY_BASES; i++)
        if (shown.base[i] != base_color(i)) draw_base(i);
    if (shown.radar_x != (uint8_t)(chopper_world_x >> 8)) draw_radar_chopper();
}

void hide_hud(void) {
    text_fill(0, 0, TEXT_COLS, 2, COL_NONE);
    for (uint8_t i = 0; i < LIVES_STARTING; i++)
        xram0_struct_set(MINICHOPPER_CONFIG + i * sizeof(mode4_sprite_t), mode4_sprite_t, y_pos_px, -32);
}
