#ifndef MENUS_H
#define MENUS_H

#include <stdbool.h>
#include <stdint.h>

// What a menu answers
typedef enum {
    MENU_NOTHING,
    MENU_START,
    MENU_RESUME,
    MENU_END_MISSION,
    MENU_QUIT,
    MENU_DONE
} MenuAnswer;

// Each has one function that draws it, and one for every frame that it's there.
extern void show_title(void);
extern MenuAnswer title_menu(void);
extern void hide_title(void);

extern void show_pause(void);
extern MenuAnswer pause_menu(void);
extern void hide_pause(void);

// The end of a mission: how it went, and the initials if it was a good one
extern void show_results(const char *heading, uint8_t color);
extern MenuAnswer results_menu(void);

#endif // MENUS_H
