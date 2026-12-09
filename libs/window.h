#ifndef window
#define window

#include <ncurses.h>

extern WINDOW *win;

void draw_menu(WINDOW *win, const char *const *items, int count, int top, int highlight);
void draw_note_menu(WINDOW *win, float freq, const float* nfreqs, const char* const* notes);

#endif