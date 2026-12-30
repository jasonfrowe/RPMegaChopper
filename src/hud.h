#ifndef HUD_H
#define HUD_H

#include <stdbool.h>
#include <stdint.h>

// The text: 40x20 of 8x8, over the top two thirds of the screen
#define TEXT_COLS 40
#define TEXT_ROWS 20
#define TEXT_SIZE (TEXT_COLS * TEXT_ROWS * 2)

// Its colours (hud.c has the palette)
enum {
    COL_NONE,    // see-through
    COL_PANEL,   // back of the panels
    COL_BAR,     // back of a panel's heading
    COL_CHOSEN,  // back of the chosen line in a menu
    COL_DIM,
    COL_GREY,
    COL_WHITE,
    COL_RED,
    COL_GREEN,
    COL_YELLOW,
    COL_CYAN,
};

// CP437
#define GLYPH_ARROW_R "\x10"
#define GLYPH_DIAMOND "\x04"
#define GLYPH_HOUSE   0x7F
#define GLYPH_LINE    0xC4

extern void init_hud(void);

extern void clear_text_screen(void);
extern void text_fill(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t back);
extern void draw_text(uint8_t x, uint8_t y, const char *str, uint8_t color, uint8_t back);
extern void draw_two_digits(uint8_t x, uint8_t y, uint8_t value, uint8_t color, uint8_t back);
extern void draw_panel(uint8_t x, uint8_t y, uint8_t w, uint8_t h, const char *heading, uint8_t color);

// One line in a box of its own, in the middle
extern void show_message(const char *str, uint8_t color);
extern void clear_message(void);
extern void draw_sortie_message(int lives_left);

extern void show_hud(void); // draws all of it
extern void update_hud(void); // draws what's changed
extern void hide_hud(void);

#endif // HUD_H
